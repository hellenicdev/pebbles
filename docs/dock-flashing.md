# Flashing the dock

The dock MCU is a WCH CH32V003F4P6. Programming is single-wire debug on PD1 (SWIO). The day-one probe is a Raspberry Pi Pico W running [PicoRVD](https://github.com/aappleby/picorvd) (the `picorvd-pico_w.uf2` already on hand). A WCH-LinkE with `wlink` or `minichlink` is the fallback.

Facts below are from PicoRVD `master` (`src/main.cpp`, `src/PicoSWIO.cpp`, `src/GDBServer.cpp`, `example/flash.sh`, `example/gdbinit`, README) as of this writing. Upstream publishes no GitHub release, and the file name `picorvd-pico_w.uf2` is not in that tree. A Pico W build of that tree still uses the same SWIO pin: `PIN_SWIO` is hardcoded to **28**.

## What PicoRVD actually wires

| PicoRVD source | Value |
| --- | --- |
| SWIO GPIO | GP28 (`const int PIN_SWIO = 28`) |
| NRST | not used. Reset is a low pulse on SWIO, then the debug module |
| GDB | USB CDC (`tud_cdc`), not the UART |
| UART0 GP0 / GP1 | PicoRVD's own 1 Mbaud debug console. Leave both pins unconnected |
| Pull-up | README requires **1 kΩ from SWIO to 3.3 V**. `PicoSWIO::reset()` does not enable the Pico's internal pull-up. The stand schematic has no SWIO pull-up, so add this resistor |
| Flash window | `0x00000000`, length `0x4000` (16 KiB), which is the F4P6 |

`monitor reset` halts the core, pulses the debug reset, and leaves the core halted. `detach` answers OK and does not resume. Quitting GDB can send `vKill`, which resets and halts again. After a successful `load`, power-cycle the dock so the new image actually runs.

## Wiring Pico W to J4

J4 is the 1×4 header: **1 = +3V3, 2 = GND, 3 = SWIO (PD1), 4 = NRST (PD7)**. Pin 1 is the pin marked on the silkscreen, or the end the schematic calls pin 1.

Header numbers below are the Pico W's 40-pin numbering (USB connector at the top of the official pinout). GP28 is physical pin 34 on both the Pico and the Pico W. GP23, GP24, GP25 and GP29 belong to the Pico W radio; PicoRVD does not use them.

| Pico W | Header pin | J4 | Signal |
| --- | --- | --- | --- |
| GP28 | 34 | 3 | SWIO |
| GND | 33 (the GND next to GP28) or any GND | 2 | GND |
| 3V3(OUT) | 36 | 1 | MCU power, only in the "Pico powers the MCU" column below |
| (no connection) | | 4 | NRST. Leave it open. R3 already pulls it up |
| 1 kΩ resistor | from GP28 to the 3.3 V rail that is powering the MCU | 3 to that 3.3 V | required pull-up |

Two ways to power the board. Use one of them.

**Dock on its own USB-C (use this for the Qi and ring tests).** Plug USB-C into J1. Do not connect Pico 3V3(OUT) to J4 pin 1. The AMS1117 already makes 3.3 V, and tying the Pico's regulator to that output puts the two regulators in parallel. Connect GND, SWIO, and the 1 kΩ from J4 pin 3 to J4 pin 1 (the dock's own 3.3 V).

**Pico powers the MCU (flash only).** Leave the dock's USB-C unplugged. Connect Pico 3V3(OUT) pin 36 to J4 pin 1, GND to J4 pin 2, SWIO to J4 pin 3, and the 1 kΩ from GP28 to that same 3.3 V. The CH32V003, the status LED and the buttons run. The 5 V rail does not, so J2 stays near 0 V and the LED ring stays dark even when the firmware turns Qi on.

## Loading the UF2

1. Unplug the Pico W.
2. Hold the BOOTSEL button.
3. Plug it into the computer (the Windows PC or the Raspberry Pi 5) while holding BOOTSEL, then release.
4. A drive named `RPI-RP2` appears.
5. Copy `picorvd-pico_w.uf2` onto that drive.
6. The drive ejects itself and the Pico reboots into PicoRVD. Nothing else prints on the USB port until GDB connects. GP0/GP1 are a separate debug UART and are not the GDB port.

## Building the image

On the Pi 5:

```sh
sudo apt install gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf picolibc-riscv64-unknown-elf gdb-multiarch make git
git clone --depth 1 https://github.com/cnlohr/ch32v003fun.git
cd firmware/dock
make CH32FUN="$HOME/ch32v003fun/ch32fun"
```

`make` writes `dock.elf`, `dock.bin` and `dock.hex`, prints `text` / `data` / `bss`, and fails if text+data exceeds 16384 or data+bss exceeds 2048. The linker's memory map is the same limit (16 KiB flash, 2 KiB SRAM).

The Ubuntu RISC-V gcc package does not ship GDB. PicoRVD's own `example/flash.sh` calls `gdb-multiarch`. On Windows, use `riscv-none-elf-gdb` from the xPack RISC-V toolchain (that package name includes GDB). Building the firmware itself is the Pi / Linux path above; the Windows machine can flash an `dock.elf` copied from the Pi, or the `dock-firmware` artifact from the Firmware workflow.

## Flash command

Plug the Pico in after the UF2 load. Find the port:

- Linux / Pi 5: `ls /dev/ttyACM*`. It is often `/dev/ttyACM0`. PicoRVD's README uses `/dev/ttyACM0`; its example `gdbinit` uses `/dev/ttyACM1` because that machine already had another ACM device. If the open fails with "Permission denied", add your user to `dialout` (`sudo usermod -aG dialout "$USER"`) and log in again. If the port appears and then vanishes, ModemManager has claimed it: `sudo systemctl stop ModemManager`.
- Windows: Device Manager, Ports (COM & LPT), "USB Serial Device (COMx)". For COM10 and above GDB wants `\\.\COM10`.

Linux, from `firmware/dock`:

```sh
gdb-multiarch dock.elf \
  -ex "set mem inaccessible-by-default off" \
  -ex "target extended-remote /dev/ttyACM0" \
  -ex "load" \
  -ex "monitor reset" \
  -ex "detach" \
  -ex "quit"
```

Or interactively:

```text
gdb-multiarch dock.elf
(gdb) target extended-remote /dev/ttyACM0
(gdb) load
(gdb) monitor reset
(gdb) detach
(gdb) quit
```

Windows, with the xPack GDB and the COM port you found (COM5 is only an example):

```text
riscv-none-elf-gdb dock.elf
(gdb) target extended-remote COM5
(gdb) load
(gdb) monitor reset
(gdb) detach
(gdb) quit
```

`load` is the flash operation. PicoRVD advertises a GDB memory map whose only flash region is `0x00000000` / 16 KiB, and it implements `vFlashErase`, `vFlashWrite` and `vFlashDone`. GDB uses those for `load` of this ELF. The ELF's load address is `0x00000000`, which is the CH32V003 code flash.

`load` finishing with an OK is the flash. The core is still halted. Unplug the dock's USB-C (or, if the Pico was the only supply, unplug the Pico) and plug the dock's USB-C back in. The status LED then does its boot double-flash. Leaving GDB connected and typing `continue` resumes under the probe, but closing that session can halt the chip again, so the power cycle is the step that counts.

## Fallback: WCH-LinkE

Use this if the Pico path will not connect. The LinkE has to be in RISC-V mode (not DAP). `wlink` can switch a probe that enumerates as DAP with `wlink mode-switch --rv`.

| LinkE signal | J4 |
| --- | --- |
| SWDIO (also labelled DIO) | 3, SWIO / PD1 |
| GND | 2 |
| SWCLK | no connection. The CH32V003 has no SWCLK; `wlink`'s pin table lists SWDIO = PD1 and a blank SWCLK |
| 3V3 | pin 1 only when USB-C is unplugged |
| NRST | optional to pin 4. Both tools reset over SWIO. Pin 4 can stay open |

From the ch32fun checkout, minichlink's README defines `-w` and `-b` ("reboot out of halt"). The named region `flash` is the on-chip flash, not the `0x08000000` address used by other WCH families:

```sh
minichlink -w dock.bin flash -b
```

`make flash` in `firmware/dock` runs that command via the ch32fun tree (`CH32FUN` must point at it, so minichlink is `$(CH32FUN)/../minichlink`).

[`wlink`](https://github.com/ch32-rs/wlink) accepts the ELF, whose load address is already `0x00000000`:

```sh
wlink flash dock.elf
```

Do not pass `--address 0x08000000`. That example in the wlink README is for a different WCH family. This chip's code flash is at `0x00000000`.

On Linux, minichlink needs its udev rules (`make install_udev_rules` in the minichlink directory) or it only opens as root. On Windows, minichlink needs the WinUSB driver on the WCH interface (Zadig). Installing WinUSB displaces WCH's own driver, so WCH's official tools stop talking to that probe until the WCH driver is restored. Current `wlink` can use the native WCH driver on 64-bit Windows and does not need that Zadig swap.
