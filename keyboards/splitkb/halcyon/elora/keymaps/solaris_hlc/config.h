#pragma once

#undef TAPPING_TERM
#define TAPPING_TERM 170
#define TAPPING_TERM_PER_KEY
#define QUICK_TAP_TERM 40
#define RGB_MATRIX_DISABLE_SHARED_KEYCODES

// ---- Cirque trackpad (right half, Halcyon module) ----
// 3X = less ADC gain than the 2X default for curved overlays: no phantom touches.
#define CIRQUE_PINNACLE_ATTENUATION EXTREG__TRACK_ADCCONFIG__ADC_ATTENUATE_3X

// Circular ("edge") scroll. At 3X the reported coordinates no longer reach the
// edge of the pad, so the default ring (outer 33% of the radius) can't be hit.
// Widen it; increase if scrolling is still hard to trigger, decrease if normal
// cursor moves near the edge turn into scrolls.
#define SOLARIS_SCROLL_RING_PCT 50
#define SOLARIS_SCROLL_TRIGGER_PX 12   // default 16
#define SOLARIS_SCROLL_TRIGGER_ANG 9102 // 50 degrees (default)
#define SOLARIS_SCROLL_WHEEL_CLICKS 18  // default 18

// Circular edge scroll on the pad itself. 0 = off (use the DRG_SCR key instead).
#define SOLARIS_TP_CIRCULAR_SCROLL 0

// Drag scroll (hold DRG_SCR): trackpad px per scroll step. Lower = faster scrolling.
// Define SOLARIS_DRAG_SCROLL_INVERT to flip the direction.
#define SOLARIS_DRAG_SCROLL_DIVISOR 24
// Taps are ignored while DRG_SCR is held and for this long (ms) after release.
#define SOLARIS_DRAG_SCROLL_TAP_GRACE_MS 250

// Touch filtering / tap tuning: see SOLARIS_TP_* in trackpad.c
