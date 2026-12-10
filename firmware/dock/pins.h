#pragma once

/*
 * Dock / stand v2, U1 CH32V003F4P6 (TSSOP-20).
 * Source: kicad/stand schematic. Nets below are the ones on that sheet.
 *
 * PD1 (SWIO, J4 pin 3) and PD7 (NRST, J4 pin 4) belong to the programming
 * header. This firmware does not reuse them.
 * Unconnected on the netlist: PA1, PA2, PC0, PC6, PC7, PD0, PD2, PD3, PD4,
 * PD5, PD6.
 *
 * The dock is a charger and a night-light. It has no radio. Touches are sent
 * by the pebble, never by this board.
 */

/* ch32fun pin numbers (port in the high nibble). */
#define DOCK_LED_STATUS PC1 /* D2 green, active high, through R4 1k to GND */
#define DOCK_BTN_MODE   PC2 /* SW1 MODE, shorts to GND; enable the pull-up */
#define DOCK_BTN_QI     PC3 /* SW2 CHARGE, shorts to GND; enable the pull-up */
#define DOCK_QI_EN      PC4 /* high turns Q3/Q2 on: 5 V to J2 pin 1 */
#define DOCK_LED_DIN    PC5 /* LED_DIN_3V3 into Q4 BSS138, 5 V data on J3 pin 2 */

/* J4 WCH-SDI, left to the probe: 1 = +3V3, 2 = GND, 3 = SWIO, 4 = NRST. */
