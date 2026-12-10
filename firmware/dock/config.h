#pragma once

/*
 * Behaviour knobs. Times are milliseconds. The main loop ticks at
 * DOCK_TICK_MS, so debounce and the long press are multiples of that.
 */

#define DOCK_TICK_MS 10
#define DOCK_DEBOUNCE_TICKS 4   /* 40 ms stable before a button edge counts */
#define DOCK_LONG_PRESS_MS 1000 /* MODE held this long turns Qi and the ring off */

/* Boot: two quick flashes, then the steady Qi indication. */
#define DOCK_BOOT_ON_MS 80
#define DOCK_BOOT_GAP_MS 80

/* Qi off: a slow blink, distinct from the boot flashes. */
#define DOCK_SLOW_ON_MS 400
#define DOCK_SLOW_OFF_MS 600

/*
 * J3 does not say how many LEDs are on the ring. 12 matches a common ring
 * and is only a placeholder: set this to the ring you actually plug in.
 * A shorter ring ignores the extra pixels. A longer ring leaves the tail
 * at whatever it last latched.
 *
 * Bytes are WS2812B order, green then red then blue.
 * Warm is a night-light. Dim is the same colour, lower.
 */
#define DOCK_RING_LEDS 12

#define DOCK_WARM_G 18
#define DOCK_WARM_R 40
#define DOCK_WARM_B 6

#define DOCK_DIM_G 4
#define DOCK_DIM_R 10
#define DOCK_DIM_B 1

/* Ring modes. Short presses of MODE walk 0 -> 1 -> 2 -> 0. */
#define DOCK_RING_OFF 0
#define DOCK_RING_WARM 1
#define DOCK_RING_DIM 2
#define DOCK_RING_MODES 3
