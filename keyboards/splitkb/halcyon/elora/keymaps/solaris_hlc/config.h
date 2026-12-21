#pragma once

#undef TAPPING_TERM
#define TAPPING_TERM 170
#define TAPPING_TERM_PER_KEY
#define QUICK_TAP_TERM 40
#define RGB_MATRIX_DISABLE_SHARED_KEYCODES

// ---- Cirque trackpad (left half, Halcyon module) ----
// 3X = less ADC gain than the 2X default for curved overlays: no phantom touches.
#define CIRQUE_PINNACLE_ATTENUATION EXTREG__TRACK_ADCCONFIG__ADC_ATTENUATE_3X

// Tap-to-click: a touch shorter than this (ms) counts as a click. Without this the
// driver reuses TAPPING_TERM (170 ms), which also catches short flicks.
#define CIRQUE_PINNACLE_TAPPING_TERM 120

// Circular ("edge") scroll. At 3X the reported coordinates no longer reach the
// edge of the pad, so the default ring (outer 33% of the radius) can't be hit.
// Widen it; increase if scrolling is still hard to trigger, decrease if normal
// cursor moves near the edge turn into scrolls.
#define SOLARIS_SCROLL_RING_PCT 50
#define SOLARIS_SCROLL_TRIGGER_PX 12   // default 16
#define SOLARIS_SCROLL_TRIGGER_ANG 9102 // 50 degrees (default)
#define SOLARIS_SCROLL_WHEEL_CLICKS 18  // default 18

// Cursor glide (inertia) only starts after this much movement. The default 10
// lets sensor noise start a glide, which looks like the cursor moving by itself.
#define SOLARIS_GLIDE_TRIGGER_PX 24
