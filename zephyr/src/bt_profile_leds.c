/*
 * Function-layer LED indicators.
 *
 * While the configured layer is held, one LED of the underglow strip shows the
 * active Bluetooth profile:
 *   - solid        connected
 *   - pulsing      switch in progress / connecting
 *   - fast blink   unpaired (advertising, ready to pair)
 *   - slow blink   bonded but not connected
 *
 * The strip is only powered while the indicator is shown.
 *
 * The Caps Lock key LED (caps-led) is also lit in caps-color while the host
 * reports Caps Lock on via the HID LED output report. When the alternate
 * flavor layer (flavor-layer) is active, flavor-led is lit in flavor-color.
 */

#define DT_DRV_COMPAT zmk_bt_profile_leds

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include <string.h>

#include <drivers/ext_power.h>
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/rgb_underglow.h>
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
#include <zmk/hid_indicators.h>
#endif

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#define NODE DT_DRV_INST(0)
#define STRIP_NODE DT_CHOSEN(zmk_underglow)

static const uint32_t profile_leds[] = DT_PROP(NODE, profile_leds);
#define PROFILE_LED_COUNT ARRAY_SIZE(profile_leds)

#define LAYER_ID DT_PROP(NODE, layer)
#define MAX_BRIGHTNESS DT_PROP(NODE, brightness)
#define COLOR_CONNECTED DT_PROP(NODE, connected_color)
#define COLOR_CONNECTING DT_PROP(NODE, connecting_color)
#define COLOR_PAIRING DT_PROP(NODE, pairing_color)
#define COLOR_WAITING DT_PROP(NODE, waiting_color)
#define USB_LED DT_PROP(NODE, usb_led)
#define COLOR_USB DT_PROP(NODE, usb_color)
#define CAPS_LED DT_PROP(NODE, caps_led)
#define COLOR_CAPS DT_PROP(NODE, caps_color)
#define FLAVOR_LAYER_ID DT_PROP(NODE, flavor_layer)
#define FLAVOR_LED DT_PROP(NODE, flavor_led)
#define COLOR_FLAVOR DT_PROP(NODE, flavor_color)

#define STRIP_LEN DT_PROP(STRIP_NODE, chain_length)

static const struct device *const strip = DEVICE_DT_GET(STRIP_NODE);

#if DT_HAS_COMPAT_STATUS_OKAY(zmk_ext_power_generic)
static const struct device *const ext_power = DEVICE_DT_GET(DT_INST(0, zmk_ext_power_generic));
#define HAS_EXT_POWER 1
#else
#define HAS_EXT_POWER 0
#endif

static struct led_rgb pixels[STRIP_LEN];

enum phase {
    PHASE_OFF,
    PHASE_USB,
    PHASE_CONNECTED,
    PHASE_CONNECTING,
    PHASE_PAIRING,
    PHASE_WAITING,
};

static enum phase phase = PHASE_OFF;
static bool layer_active;
static bool flavor_active;
static bool power_owned;
static bool linger;
static int64_t linger_until;
static int64_t connecting_until;
static uint16_t tick;

static void frame_work_handler(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(frame_work, frame_work_handler);

static bool underglow_is_on(void) {
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW)
    bool on = false;
    if (zmk_rgb_underglow_get_state(&on) == 0) {
        return on;
    }
#endif
    return false;
}

static int active_profile_index(void) {
    int idx = zmk_ble_active_profile_index();
    if (idx < 0 || idx >= PROFILE_LED_COUNT) {
        return -1;
    }
    return idx;
}

static struct led_rgb scaled_color(uint32_t rgb, uint8_t pct) {
    if (pct > 100) {
        pct = 100;
    }
    return (struct led_rgb){
        .r = (uint8_t)(((rgb >> 16) & 0xff) * pct / 100),
        .g = (uint8_t)(((rgb >> 8) & 0xff) * pct / 100),
        .b = (uint8_t)((rgb & 0xff) * pct / 100),
    };
}

static bool usb_selected(void) {
    return zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB;
}

static bool caps_lock_on(void) {
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
    /* HID LED report bits: 0 Num Lock, 1 Caps Lock, 2 Scroll Lock. */
    return (zmk_hid_indicators_get_current_profile() & BIT(1)) != 0;
#else
    return false;
#endif
}

static void write_led(int led, uint32_t color, uint8_t pattern) {
    memset(pixels, 0, sizeof(pixels));
    if (led >= 0 && led < STRIP_LEN) {
        pixels[led] = scaled_color(color, (uint8_t)(MAX_BRIGHTNESS * pattern / 100));
    }
    if (caps_lock_on() && CAPS_LED >= 0 && CAPS_LED < STRIP_LEN) {
        pixels[CAPS_LED] = scaled_color(COLOR_CAPS, MAX_BRIGHTNESS);
    }
    if (flavor_active && FLAVOR_LED >= 0 && FLAVOR_LED < STRIP_LEN) {
        pixels[FLAVOR_LED] = scaled_color(COLOR_FLAVOR, MAX_BRIGHTNESS);
    }
    if (device_is_ready(strip)) {
        led_strip_update_rgb(strip, pixels, STRIP_LEN);
    }
}

static void write_profile_frame(uint32_t color, uint8_t pattern) {
    int idx = active_profile_index();
    write_led(idx >= 0 ? (int)profile_leds[idx] : -1, color, pattern);
}

static void stop_showing(void) {
    if (phase == PHASE_OFF) {
        return;
    }

    if (!underglow_is_on()) {
        memset(pixels, 0, sizeof(pixels));
        if (device_is_ready(strip)) {
            led_strip_update_rgb(strip, pixels, STRIP_LEN);
        }
        if (power_owned && HAS_EXT_POWER) {
            ext_power_disable(ext_power);
        }
    }
    power_owned = false;
    phase = PHASE_OFF;
    linger = false;
    k_work_cancel_delayable(&frame_work);
}

static void refresh_phase(void) {
    if (usb_selected()) {
        /* Keep showing a Bluetooth switch even while USB is the current
         * fallback (the BLE link is not ready yet). */
        if (phase == PHASE_CONNECTING || phase == PHASE_PAIRING) {
            return;
        }
        phase = PHASE_USB;
        return;
    }
    if (phase == PHASE_USB) {
        phase = PHASE_WAITING;
    }
    if (zmk_ble_active_profile_is_open()) {
        phase = PHASE_PAIRING;
        if (!layer_active) {
            stop_showing();
        }
        return;
    }
    if (zmk_ble_active_profile_is_connected()) {
        if (phase == PHASE_CONNECTING) {
            linger = true;
            linger_until = k_uptime_get() + 1200;
        }
        phase = PHASE_CONNECTED;
        return;
    }
    if (phase == PHASE_CONNECTING) {
        if (k_uptime_get() >= connecting_until) {
            phase = PHASE_WAITING;
            if (!layer_active) {
                stop_showing();
            }
        }
        return;
    }
    phase = PHASE_WAITING;
    if (!layer_active) {
        stop_showing();
    }
}

static void start_showing(void) {
    if (phase != PHASE_OFF) {
        return;
    }
    if (!device_is_ready(strip)) {
        return;
    }

    phase = PHASE_WAITING;
    tick = 0;
    linger = false;

    /* If the underglow is running, stay dormant and let it own the strip; the
     * frame loop takes over as soon as it is turned off. */
    if (!underglow_is_on()) {
        if (HAS_EXT_POWER) {
            ext_power_enable(ext_power);
            power_owned = true;
        }
    }

    refresh_phase();
    if (phase != PHASE_OFF) {
        k_work_reschedule(&frame_work, K_MSEC(60));
    }
}

static void frame_work_handler(struct k_work *work) {
    int64_t now = k_uptime_get();

    if (!layer_active) {
        bool keep = (phase == PHASE_CONNECTING && now < connecting_until) ||
                    (linger && now < linger_until);
        if (!keep) {
            stop_showing();
            return;
        }
    }

    if (underglow_is_on()) {
        /* Yield the strip to the RGB underglow (it drives the same LEDs).
         * Poll slowly and resume when it is turned off. */
        power_owned = false;
        k_work_reschedule(&frame_work, K_MSEC(200));
        return;
    }
    if (!power_owned && HAS_EXT_POWER) {
        ext_power_enable(ext_power);
        power_owned = true;
    }

    tick++;
    if ((tick % 5) == 0 || usb_selected() != (phase == PHASE_USB)) {
        refresh_phase();
    }
    if (phase == PHASE_OFF) {
        return;
    }
    if (phase == PHASE_USB) {
        write_led(USB_LED, COLOR_USB, 100);
        k_work_reschedule(&frame_work, K_MSEC(40));
        return;
    }

    uint32_t color = COLOR_WAITING;
    uint8_t pattern = 100;

    switch (phase) {
    case PHASE_CONNECTED:
        color = COLOR_CONNECTED;
        pattern = 100;
        break;
    case PHASE_CONNECTING: {
        color = COLOR_CONNECTING;
        uint8_t w = (uint8_t)(tick % 26);
        pattern = (uint8_t)(20 + (w < 13 ? w * 6 : (25 - w) * 6));
        break;
    }
    case PHASE_PAIRING:
        color = COLOR_PAIRING;
        pattern = ((tick % 8) < 4) ? 100 : 0;
        break;
    case PHASE_WAITING:
    default:
        color = COLOR_WAITING;
        pattern = ((tick % 30) < 15) ? 70 : 0;
        break;
    }

    write_profile_frame(color, pattern);
    k_work_reschedule(&frame_work, K_MSEC(40));
}

static int layer_listener(const zmk_event_t *eh) {
    const struct zmk_layer_state_changed *ev = as_zmk_layer_state_changed(eh);

    if (ev == NULL) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (ev->layer == FLAVOR_LAYER_ID) {
        flavor_active = ev->state;
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (ev->layer != LAYER_ID) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    layer_active = ev->state;
    if (layer_active) {
        if (phase == PHASE_OFF) {
            start_showing();
        } else {
            refresh_phase();
        }
    } else if (phase == PHASE_USB) {
        stop_showing();
    } else if (phase == PHASE_CONNECTING || (linger && k_uptime_get() < linger_until)) {
        /* keep showing until the connection resolves */
    } else {
        stop_showing();
    }

    return ZMK_EV_EVENT_BUBBLE;
}

static int ble_listener(const zmk_event_t *eh) {
    const struct zmk_ble_active_profile_changed *ev =
        as_zmk_ble_active_profile_changed(eh);

    if (ev == NULL) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    connecting_until = k_uptime_get() + 10000;
    if (!layer_active) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (phase == PHASE_OFF) {
        start_showing();
        if (phase == PHASE_OFF) {
            return ZMK_EV_EVENT_BUBBLE;
        }
    }
    phase = zmk_ble_active_profile_is_open() ? PHASE_PAIRING : PHASE_CONNECTING;

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(bt_profile_leds_layer, layer_listener);
ZMK_SUBSCRIPTION(bt_profile_leds_layer, zmk_layer_state_changed);
ZMK_LISTENER(bt_profile_leds_ble, ble_listener);
ZMK_SUBSCRIPTION(bt_profile_leds_ble, zmk_ble_active_profile_changed);

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
