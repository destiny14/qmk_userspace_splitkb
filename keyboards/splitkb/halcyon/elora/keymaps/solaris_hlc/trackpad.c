// Cirque trackpad touch filtering for the Halcyon trackpad module.
//
// The stock QMK absolute-mode driver treats every single sample with z == 0 as
// "finger lifted". On a curved overlay the signal hovers around the detection
// threshold when the finger rolls or is repositioned, so a touch flickers
// on/off for a sample or two. Each flicker:
//   - registers as a tap (touch-up shortly after a touch-down),
//   - restarts circular scroll detection mid-gesture (so scrolling never engages),
//   - starts cursor glide from the jittery last delta (cursor "moves by itself").
// QMK has no setting for this, so this file swaps in its own get_report that
// debounces lift-off, only accepts taps that barely move, and drops glide.
// Circular scroll still uses QMK's implementation, fed with the filtered data.

#include <stdlib.h>
#include QMK_KEYBOARD_H
#include "drivers/sensors/cirque_pinnacle_gestures.h"

// Finger must be absent this long (ms) before it counts as lifted.
#ifndef SOLARIS_TP_LIFT_MS
#    define SOLARIS_TP_LIFT_MS 40
#endif
// A dropout longer than GAP_MS after which the finger reappears more than
// REANCHOR_PX away is treated as lift + new touch (pad is ~1024 px across).
#ifndef SOLARIS_TP_GAP_MS
#    define SOLARIS_TP_GAP_MS 15
#endif
#ifndef SOLARIS_TP_REANCHOR_PX
#    define SOLARIS_TP_REANCHOR_PX 40
#endif
// Larger movement than this between two samples is treated as a glitch.
#ifndef SOLARIS_TP_MAX_STEP
#    define SOLARIS_TP_MAX_STEP 160
#endif
// Z (touch strength, 0-63) needed to start a touch / to keep one going.
// 0 = accept anything the sensor reports as a touch. Raise if phantom touches occur.
#ifndef SOLARIS_TP_Z_ON
#    define SOLARIS_TP_Z_ON 0
#endif
#ifndef SOLARIS_TP_Z_OFF
#    define SOLARIS_TP_Z_OFF 0
#endif
// Ignore movement for this many samples after touch-down (contact settling).
#ifndef SOLARIS_TP_SETTLE_SAMPLES
#    define SOLARIS_TP_SETTLE_SAMPLES 2
#endif
// Tap-to-click: touch shorter than TAP_TERM ms that travelled less than TAP_MOVE px.
// (Pad is ~1024 px across, so 48 px is ~1.6 mm.)
// Set to 0 to disable tap-to-click entirely (use a mouse-button key instead).
#ifndef SOLARIS_TP_TAP_ENABLE
#    define SOLARIS_TP_TAP_ENABLE 1
#endif
#ifndef SOLARIS_TP_TAP_TERM
#    define SOLARIS_TP_TAP_TERM 150
#endif
#ifndef SOLARIS_TP_TAP_MOVE
#    define SOLARIS_TP_TAP_MOVE 48
#endif
// How long the click from a tap is held (ms), so the master half surely sees it.
#ifndef SOLARIS_TP_CLICK_MS
#    define SOLARIS_TP_CLICK_MS 25
#endif

extern const pointing_device_driver_t *pointing_device_driver;

static struct {
    bool     touching;
    bool     have_last;
    bool     scrolled;
    bool     clicking;
    uint8_t  settle;
    uint16_t last_x, last_y;
    uint16_t travel;
    uint16_t touch_start;
    uint16_t last_present;
    uint16_t click_timer;
} tp;

static report_mouse_t solaris_tp_get_report(report_mouse_t mr) {
    // Tap click: hold the button for a short while, then release it.
    if (tp.clicking && timer_elapsed(tp.click_timer) >= SOLARIS_TP_CLICK_MS) {
        tp.clicking = false;
    }
    mr.buttons = pointing_device_handle_buttons(mr.buttons, tp.clicking, POINTING_DEVICE_BUTTON1);
    mr.x = mr.y = mr.h = mr.v = 0;

    pinnacle_data_t d = cirque_pinnacle_read_data();

#ifdef SOLARIS_TP_DEBUG
    if (d.valid && (d.touchDown || tp.touching)) {
        uprintf("tp x=%4u y=%4u z=%2u down=%u\n", d.xValue, d.yValue, d.zValue, d.touchDown);
    }
#endif

    bool present = d.valid && d.touchDown && d.zValue >= (tp.touching ? SOLARIS_TP_Z_OFF : SOLARIS_TP_Z_ON);

    if (present) {
        uint16_t scale = cirque_pinnacle_get_scale();
        cirque_pinnacle_scale_data(&d, scale, scale);
        if (d.zValue == 0) d.zValue = 1; // gestures treat z == 0 as lifted

        if (tp.touching && timer_elapsed(tp.last_present) > SOLARIS_TP_GAP_MS && tp.have_last &&
            (uint16_t)(abs((int16_t)(d.xValue - tp.last_x)) + abs((int16_t)(d.yValue - tp.last_y))) > SOLARIS_TP_REANCHOR_PX) {
            // The finger came back after a short dropout somewhere else: that was a
            // lift + re-place (repositioning), not a flicker. End the old touch
            // (no tap, scroll mode ends) and start a new one, so the cursor doesn't
            // jump and a scroll doesn't carry over into the next swipe.
            pinnacle_data_t up = {.valid = true};
            report_mouse_t  dummy = {0};
            cirque_pinnacle_gestures(&dummy, up);
            tp.touching = false;
        }
        if (!tp.touching) {
            tp.touching    = true;
            tp.have_last   = false;
            tp.scrolled    = false;
            tp.travel      = 0;
            tp.settle      = SOLARIS_TP_SETTLE_SAMPLES;
            tp.touch_start = timer_read();
        }
        tp.last_present = timer_read();

        bool suppress = cirque_pinnacle_gestures(&mr, d); // circular scroll
        if (mr.v || mr.h) tp.scrolled = true;

        if (tp.have_last) {
            int16_t dx = (int16_t)(d.xValue - tp.last_x);
            int16_t dy = (int16_t)(d.yValue - tp.last_y);
            if (tp.settle) {
                tp.settle--;
            } else {
                uint16_t step = abs(dx) + abs(dy);
                if (step > SOLARIS_TP_MAX_STEP) {
                    // Implausible jump in a single sample: sensor glitch, drop it.
                } else {
                    tp.travel = (tp.travel > UINT16_MAX - step) ? UINT16_MAX : tp.travel + step;
                }
                if (!suppress && step <= SOLARIS_TP_MAX_STEP) {
                    mr.x = CONSTRAIN_HID_XY(dx);
                    mr.y = CONSTRAIN_HID_XY(dy);
                }
            }
        }
        tp.last_x    = d.xValue;
        tp.last_y    = d.yValue;
        tp.have_last = true;
    } else if (tp.touching && timer_elapsed(tp.last_present) >= SOLARIS_TP_LIFT_MS) {
        // Real lift-off.
        tp.touching = false;

        pinnacle_data_t up = {.valid = true};
        cirque_pinnacle_gestures(&mr, up); // resets circular scroll state
        mr.h = mr.v = 0;

        uint16_t duration = TIMER_DIFF_16(tp.last_present, tp.touch_start);
        if (SOLARIS_TP_TAP_ENABLE && !tp.scrolled && duration < SOLARIS_TP_TAP_TERM && tp.travel < SOLARIS_TP_TAP_MOVE) {
            tp.clicking    = true;
            tp.click_timer = timer_read();
            mr.buttons     = pointing_device_handle_buttons(mr.buttons, true, POINTING_DEVICE_BUTTON1);
        }
    }

    return mr;
}

static const pointing_device_driver_t solaris_tp_driver = {
    .init       = cirque_pinnacle_init,
    .get_report = solaris_tp_get_report,
    .set_cpi    = cirque_pinnacle_set_cpi,
    .get_cpi    = cirque_pinnacle_get_cpi,
};

void solaris_trackpad_init(void) {
    // The sensor was already initialised by the stock driver (same init function);
    // from here on reports come from the filtered get_report above.
    cirque_pinnacle_enable_tap(false); // tap is handled here instead
    cirque_pinnacle_configure_circular_scroll(SOLARIS_SCROLL_RING_PCT, SOLARIS_SCROLL_TRIGGER_PX, SOLARIS_SCROLL_TRIGGER_ANG, SOLARIS_SCROLL_WHEEL_CLICKS, false);
    pointing_device_driver = &solaris_tp_driver;
}
