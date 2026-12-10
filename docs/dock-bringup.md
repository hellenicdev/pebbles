# Dock day-one bring-up

The boards arrive bare. This is the order to solder, check, flash and test one stand with a Mastech meter. Flashing details, including the Pico W wiring, live in [dock-flashing.md](dock-flashing.md). Do that document's wiring once, at step 6.

The dock is a 5 V Qi charger and a night-light. It has no radio. The phone app will not see it, and it never sends a touch. Touches come from the pebble.

You need the bare PCB and its parts, a soldering iron, a USB-C cable, a 5 V USB supply (a charger or the computer), the Pico W with `picorvd-pico_w.uf2` already copied on (or a WCH-LinkE), a 1 kΩ resistor for SWIO, the Hellas Digital HS6404 module, and the Mastech meter. A phone, or a pebble, is the charge target.

Black meter lead in COM, red lead in the V/Ω jack. Continuity is the diode/buzzer position. Voltage is DC volts on the 20 V range. Black always stays on a GND pad: J4 pin 2 or J2 pin 2.

## 1. Solder

Solder the power path and the MCU before the first power-up. Suggested order: small passives, then SOT-23 transistors, then U2 and U1, then J1, J2 and J4. Add D2, R4 and the two buttons before the behaviour tests. The ring circuit (Q4, R8, R9, R10, C8, J3) can wait; the board is supposed to run with J3 empty.

Match each part to its reference designator. Q1 and Q2 are both AO3401A and they are not the same circuit.

U2 is the AMS1117-3.3 in SOT-223. The metal tab is pin 2, and pin 2 is the **3.3 V output**. The tab does not go to ground. With the marking readable and the leads pointing down, the left lead is GND, the right lead is the 5 V input, and the tab is 3.3 V.

D2 is the green 0805 LED. Its cathode (the marked end) goes to GND. The other end goes to R4, and R4 goes to PC1. Lit means PC1 is high.

J2 pin 1 is switched 5 V (`QI_5V`). J2 pin 2 is GND. J4 is 1 = 3.3 V, 2 = GND, 3 = SWIO, 4 = NRST.

## 2. Look at it

Under a lamp, check:

- No bridges between U1's TSSOP pins, especially the corner pins.
- No bridges on Q1–Q4. A SOT-23 rotated 180 degrees looks almost seated.
- U2's tab is on the 3.3 V pad, not on a ground pour.
- J1 sits flat. The USB-C shell is not touching a nearby pad.
- D2's marked end is on the GND side.
- No loose solder balls in the USB connector.

## 3. Shorts, before any power

Unplug every cable. Meter on continuity.

1. Red on U2's right lead (5 V input), black on U2's left lead (GND), or on J4 pin 2. A capacitor may chirp for a moment as it charges. A beep that keeps going is a short. Stop and look for a bridge, a backwards TVS (D1, SMAJ5.0A), or a backwards Q1.
2. Red on U2's tab (3.3 V), black on GND. Same rule: a steady beep is a short. A reading that climbs into the kilohms is fine.
3. Red on J2 pin 1, black on J2 pin 2. This must not beep. The switch is off until firmware drives PC4. A beep here means Q2 is shorted or soldered backwards.

If you are happier reading ohms than listening: a short sits at a few ohms and stays there. Hundreds of ohms, or a number that climbs, is not a short.

## 4. Power up and measure

Plug a USB-C cable into J1. The CC pins have 5.1 kΩ to GND, so a charger or a USB-A-to-C cable should put 5 V on VBUS. Leave the Pico off the header for this step.

1. Meter on DC 20 V. Black on GND.
2. Red on U2's right lead. Expect about 4.6 V to 5.3 V. That is the always-on 5 V rail, after the fuse and Q1.
3. Red on U2's tab, or on J4 pin 1. Expect 3.20 V to 3.40 V.
4. Red on J2 pin 1. Expect under 0.3 V. Nothing has driven QI_EN yet, and R7 holds the switch off.

Unplug USB-C if any of those are wrong, and use the table at the bottom. Do not flash a board whose 3.3 V is missing or whose 5 V rail is shorted.

## 5. Flash

Follow [dock-flashing.md](dock-flashing.md). Short version, dock powered from its own USB-C so the later tests are valid:

- Pico GP28 (header pin 34) to J4 pin 3.
- Pico GND to J4 pin 2.
- 1 kΩ from J4 pin 3 to J4 pin 1.
- J4 pin 4 (NRST) open.
- Pico 3V3(OUT) not connected.

From `firmware/dock` on the Pi 5, with the Pico's port in place of `ttyACM0` if needed:

```sh
gdb-multiarch dock.elf \
  -ex "set mem inaccessible-by-default off" \
  -ex "target extended-remote /dev/ttyACM0" \
  -ex "load" \
  -ex "monitor reset" \
  -ex "detach" \
  -ex "quit"
```

On Windows the program is `riscv-none-elf-gdb` and the port is `COMx`. `load` returning control is the flash. The core is left halted. Unplug the dock's USB-C and plug it back in before judging the LED.

## 6. Boot blink

Watch D2 as you plug USB-C in.

You should see two quick flashes (on, off, on, off), and then D2 stays on. Solid on means Qi is on. That is the boot default.

## 7. CHARGE button and J2

Black lead on J2 pin 2. Red lead on J2 pin 1. D2 is still solid.

1. The meter reads about the same voltage as U2's right lead, near 5 V.
2. Press CHARGE (SW2, the button on PC3) once and let go. Within a moment D2 starts a slow blink, about a second per cycle, and J2 pin 1 falls under 0.3 V.
3. Press CHARGE again. D2 goes solid and J2 pin 1 returns to about 5 V.

A press shorter than the debounce (about 40 ms) can be ignored. Press and release normally, once.

## 8. MODE and the ring

Skip this step if J3 is empty. The firmware still runs.

J3 pin 1 is +5 V, pin 2 is data, pin 3 is GND. Plug the ring in only while USB-C is unplugged, then power up again. After the boot blink the ring is off.

Each press of MODE (SW1, PC2) moves one step: off, warm white, dim warm white, off. The colour is held in RAM. Unplugging USB-C forgets it and the next boot is "ring off, Qi on".

`DOCK_RING_LEDS` in `firmware/dock/config.h` is 12, because the schematic does not say how many LEDs the ring has. A shorter ring ignores the spare pixels. A longer ring leaves the extra LEDs at whatever they last latched. Change that one number to match the ring in your hand.

## 9. Long press

Hold MODE for about a second.

The ring goes dark, D2 starts the slow blink, and J2 pin 1 falls under 0.3 V. That is "everything off": Qi off and the ring off. Press CHARGE once to turn Qi back on. D2 goes solid and J2 pin 1 is near 5 V again. The ring stays off until MODE is pressed.

This also works with no ring. The LED and the J2 voltage are the evidence.

## 10. HS6404, then a phone or a pebble

Unplug USB-C. J2 pin 1 goes to the module's 5 V pad. J2 pin 2 goes to the module's GND. There is no control wire; PC4 only switches the 5 V. The schematic's J2 is those two pads, for an off-board 5 V Qi transmitter. This build uses the Hellas Digital HS6404.

This session did not have an HS6404 datasheet to confirm the module's silkscreen. Read the markings on the module. Reversing 5 V and GND can destroy it.

Plug USB-C in. After the boot blink, D2 solid means the module is powered. Set a phone, or a pebble, on the coil. The phone should show charging. The pebble charges through its own Qi receiver; the dock does not talk to it.

Press CHARGE. Charging stops and D2 slow-blinks. Press CHARGE again. Charging starts and D2 stays on.

Keep the coil a few millimetres off the PCB and use nylon screws, as the schematic asks. A coin or a loose bit of metal on the coil is a real load; take it off.

## Troubleshooting

| What you see | What to check |
| --- | --- |
| Steady continuity beep from 5 V to GND | Bridge on J1, D1 backwards, Q1 backwards or shorted. Remove power and fix it before trying again |
| Steady beep from the AMS1117 tab to GND | Short on the 3.3 V rail, or C4. U2's tab is 3.3 V; if the tab was soldered to ground, that is the short |
| Steady beep from J2 pin 1 to GND | Q2 shorted or rotated. The switch should be off until the firmware runs |
| U2 right lead stays at 0 V with USB-C plugged in | Cable is charge-only and broken, or the port never offered VBUS. Try a USB-A-to-C cable or a plain charger. Then F1 and Q1 |
| Right lead is ~5 V, tab is 0 V | U2 not soldered, or its pads are dry. Recheck the tab is the output pad |
| Tab reads ~5 V | U2 is shorted through, or it is not an AMS1117-3.3 |
| Tab reads about 1.2 V and wanders | C4 (22 µF on the output) missing or open. The AMS1117 needs that capacitor |
| J2 is already ~5 V before flashing | Q2 is on without a gate drive. Check Q2, Q3 and R5 (100 kΩ from Q2's gate up to 5 V) |
| GDB cannot open the port | Pico still in BOOTSEL (the `RPI-RP2` drive is mounted), wrong `ttyACM` / COM number, or on Linux the user is not in `dialout`. On the Pi, ModemManager sometimes grabs `ttyACM0` |
| GDB connects and every read is garbage, or `load` never starts | SWIO on the wrong Pico pin (it must be GP28 / pin 34), missing 1 kΩ pull-up to 3.3 V, or no common GND. NRST is not the missing wire |
| `load` works, LED never blinks | The core was left halted. Unplug the dock's USB-C and plug it back in. Also confirm the tab is still 3.3 V during that boot |
| No boot blink, 3.3 V is fine, and a power cycle does nothing | U1 unsoldered, SWIO was on NRST by mistake, or the image was not the dock ELF. Flash again and power-cycle |
| D2 is on when the meter says J2 is off, or the reverse | D2 is backwards, or the meter is on J2 pin 2. Solid LED means Qi on |
| CHARGE seems to do nothing | Press and release once. A held button does not repeat. SW2 has to reach PC3, and the firmware enables the pull-up itself; there is no external pull-up to fit |
| MODE short press does nothing visible | No ring on J3. Use the long press instead: D2 must start blinking and J2 must fall to ~0 V. With a ring, confirm J3 is 5 V, data, GND in that order |
| Ring lights random colours, 5 V on J3 pin 1 is correct | Data and 5 V swapped, or `DOCK_RING_LEDS` far from the real length. R9 is 10 kΩ on the 5 V side of the BSS138; that rise time is marginal for a WS2812. If the pixels are still garbage with the wiring checked, replace R9 with about 1 kΩ and flash is unchanged |
| Ring stays full white | PC5 or Q4 not actually pulling the data line low. Reseat Q4. The firmware drives PC5 low between frames |
| Phone does not charge, D2 solid, J2 pin 1 near 5 V | Module 5 V and GND reversed or on the wrong pads, coil too far from the phone, or the module is sitting on metal. The dock firmware has no Qi handshake of its own; the HS6404 does that |
| Phone charges, then you expected the app to notice the dock | The dock has no radio. Charging is the whole job |
