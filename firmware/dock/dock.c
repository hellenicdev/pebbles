#include "ch32fun.h"
#include "config.h"
#include "pins.h"

/*
 * Stand v2.
 *
 * Qi power (PC4, QI_EN) is on at boot. The load switch defaults off in
 * hardware (R7 holds Q3's gate down) until this pin goes high. CHARGE (PC3)
 * toggles it. The green LED (PC1) is solid while Qi is on, blinks slowly
 * while it is off, and double-flashes once at boot.
 *
 * MODE (PC2) cycles the optional WS2812 ring: off, warm white, dim, off.
 * The mode lives in RAM and is forgotten on power loss. Holding MODE turns
 * Qi off and the ring off.
 *
 * PC5 is not the SPI MOSI pin, so the ring is sent with ch32fun's GPIO
 * bit-bang (extralibs/ws2812b_simple.h), which is timed for the 48 MHz HSI
 * PLL clock set in funconfig.h. The board runs with J3 empty.
 */

#define WS2812BSIMPLE_IMPLEMENTATION
#include "ws2812b_simple.h"

static uint8_t qi_on;
static uint8_t ring_mode;
static uint8_t ring_dirty;
static uint16_t blink_ms;

static uint8_t mode_stable;
static uint8_t mode_count;
static uint16_t mode_held;
static uint8_t mode_ate_long;
static uint8_t mode_tracking; /* set on a fresh press, so a held-at-boot button is ignored */

static uint8_t charge_stable;
static uint8_t charge_count;

static void qi_apply(void)
{
	funDigitalWrite(DOCK_QI_EN, qi_on ? FUN_HIGH : FUN_LOW);
	/* Enter the slow blink on its dark half, so "off" is obvious. */
	if (!qi_on) {
		blink_ms = DOCK_SLOW_ON_MS;
	}
}

static void all_off(void)
{
	qi_on = 0;
	ring_mode = DOCK_RING_OFF;
	ring_dirty = 1;
	qi_apply();
}

static void ring_show(void)
{
	static uint8_t px[DOCK_RING_LEDS * 3];
	uint8_t g = 0;
	uint8_t r = 0;
	uint8_t b = 0;
	int i;

	if (ring_mode == DOCK_RING_WARM) {
		g = DOCK_WARM_G;
		r = DOCK_WARM_R;
		b = DOCK_WARM_B;
	} else if (ring_mode == DOCK_RING_DIM) {
		g = DOCK_DIM_G;
		r = DOCK_DIM_R;
		b = DOCK_DIM_B;
	}

	for (i = 0; i < DOCK_RING_LEDS; i++) {
		px[i * 3] = g;
		px[i * 3 + 1] = r;
		px[i * 3 + 2] = b;
	}

	/* Bit index inside port C. DOCK_LED_DIN is ch32fun's packed pin number. */
	WS2812BSimpleSend(GPIOC, DOCK_LED_DIN & 0xf, px, (int)sizeof(px));
	ring_dirty = 0;
}

static void boot_blink(void)
{
	int i;

	for (i = 0; i < 2; i++) {
		funDigitalWrite(DOCK_LED_STATUS, FUN_HIGH);
		Delay_Ms(DOCK_BOOT_ON_MS);
		funDigitalWrite(DOCK_LED_STATUS, FUN_LOW);
		Delay_Ms(DOCK_BOOT_GAP_MS);
	}
}

static void status_led(void)
{
	if (qi_on) {
		funDigitalWrite(DOCK_LED_STATUS, FUN_HIGH);
		return;
	}
	funDigitalWrite(DOCK_LED_STATUS, blink_ms < DOCK_SLOW_ON_MS ? FUN_HIGH : FUN_LOW);
	blink_ms = (uint16_t)(blink_ms + DOCK_TICK_MS);
	if (blink_ms >= (DOCK_SLOW_ON_MS + DOCK_SLOW_OFF_MS)) {
		blink_ms = 0;
	}
}

/* Press is a debounced fall to GND. Release is the matching rise. */
static void poll_mode(void)
{
	uint8_t now = (uint8_t)funDigitalRead(DOCK_BTN_MODE);

	if (now == mode_stable) {
		mode_count = 0;
	} else if (++mode_count >= DOCK_DEBOUNCE_TICKS) {
		mode_stable = now;
		mode_count = 0;
		if (now == 0) {
			mode_held = 0;
			mode_ate_long = 0;
			mode_tracking = 1;
		} else {
			if (mode_tracking && !mode_ate_long) {
				ring_mode = (uint8_t)((ring_mode + 1) % DOCK_RING_MODES);
				ring_dirty = 1;
			}
			mode_tracking = 0;
		}
	}

	if (mode_tracking && mode_stable == 0 && !mode_ate_long) {
		mode_held = (uint16_t)(mode_held + DOCK_TICK_MS);
		if (mode_held >= DOCK_LONG_PRESS_MS) {
			all_off();
			mode_ate_long = 1;
		}
	}
}

static void poll_charge(void)
{
	uint8_t now = (uint8_t)funDigitalRead(DOCK_BTN_QI);

	if (now == charge_stable) {
		charge_count = 0;
	} else if (++charge_count >= DOCK_DEBOUNCE_TICKS) {
		charge_stable = now;
		charge_count = 0;
		if (now == 0) {
			qi_on ^= 1;
			qi_apply();
		}
	}
}

int main(void)
{
	SystemInit();
	funGpioInitAll();

	funPinMode(DOCK_LED_STATUS, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
	funPinMode(DOCK_QI_EN, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
	funPinMode(DOCK_LED_DIN, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
	funPinMode(DOCK_BTN_MODE, GPIO_CNF_IN_PUPD);
	funPinMode(DOCK_BTN_QI, GPIO_CNF_IN_PUPD);

	/* ODR = 1 selects the pull-up on a CNF_IN_PUPD pin. */
	funDigitalWrite(DOCK_BTN_MODE, FUN_HIGH);
	funDigitalWrite(DOCK_BTN_QI, FUN_HIGH);
	funDigitalWrite(DOCK_LED_DIN, FUN_LOW);

	qi_on = 1;
	ring_mode = DOCK_RING_OFF;
	qi_apply();
	ring_show();
	boot_blink();

	/*
	 * Seed from the pins after the blink. A button already held down is
	 * the resting state, so it does not toggle Qi or start a long press
	 * until it is released and pressed again.
	 */
	mode_stable = (uint8_t)funDigitalRead(DOCK_BTN_MODE);
	charge_stable = (uint8_t)funDigitalRead(DOCK_BTN_QI);

	while (1) {
		poll_mode();
		poll_charge();
		if (ring_dirty) {
			ring_show();
		}
		status_led();
		Delay_Ms(DOCK_TICK_MS);
	}
}
