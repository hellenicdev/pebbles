#ifndef _FUNCONFIG_H
#define _FUNCONFIG_H

/*
 * Stand v2 has no crystal. ch32fun's default for the CH32V003 is the internal
 * 24 MHz HSI doubled by the PLL to 48 MHz. The WS2812 bit timing depends on
 * that clock, so it is set here rather than left as an implicit default.
 * FUNCONF_SYSTICK_USE_HCLK is required by extralibs/ws2812b_simple.h.
 */
#define FUNCONF_USE_HSI 1
#define FUNCONF_USE_HSE 0
#define FUNCONF_USE_PLL 1
#define FUNCONF_SYSTEM_CORE_CLOCK 48000000
#define FUNCONF_SYSTICK_USE_HCLK 1

/* No UART and no SWIO printf. PD1 stays free for the debug probe. */
#define FUNCONF_USE_DEBUGPRINTF 0
#define FUNCONF_USE_UARTPRINTF 0
#define FUNCONF_USE_USBPRINTF 0
#define FUNCONF_NULL_PRINTF 1
#define FUNCONF_DEBUG_HARDFAULT 0

#endif
