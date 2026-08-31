# shine! keyboard — pid.codes source set

This directory is a deliberately minimal, editable source release for a
pid.codes USB PID application. It contains the electronic hardware and the
firmware needed to reproduce and modify the USB device. Product enclosure,
keycap, manufacturing and order data are intentionally out of scope.

## Device

- Product name: **shine! keyboard**
- MCU: WCH CH552T
- USB connection: USB Type-C receptacle, USB 2.0 Full Speed
- USB functions: standard HID Boot Keyboard and a separate Vendor HID
  configuration interface
- Keys: nine direct active-low GPIO inputs
- Switches: MX-compatible switches with Kailh CPG151101S11-16 hot-swap
  socket footprints

The hardware is the corrected Rev.B source used for the manufactured and
received PCBA. The firmware is the Programmable 2.4.0 source line. Its normal
keyboard input, WebHID configuration baseline, and corrected transition to the
WCH ROM updater have been exercised on Rev.B. The older fixed-function source
was not selected because the intended product firmware is now the stable
programmable line.

## Repository contents

| Path | Contents |
|---|---|
| `hardware/` | Editable KiCad Rev.B schematic, PCB, project settings, custom CH552T symbol and all project-local footprints |
| `firmware/` | MIT-licensed CH552T C source, headers, editable configuration, generator and reproducible SDCC build script |
| `docs/vendor-hid-protocol.md` | Vendor-defined HID interface needed to understand and implement a configurator |
| `docs/reproducibility-report.md` | Independent-source ERC/DRC, physical-pin, build and privacy verification |
| `docs/file-manifest.md` | Complete file inventory and inclusion rationale |
| `LICENSE` | Root licensing scope for hardware, firmware and excluded product works |

## Hardware

The project was authored and verified with KiCad 10.0.4. Install KiCad 10 with
its standard symbol and footprint libraries, then open:

```text
hardware/shine-keyboard-revb.kicad_pro
```

The editable schematic and routed layout are:

```text
hardware/shine-keyboard-revb.kicad_sch
hardware/shine-keyboard-revb.kicad_pcb
```

`sym-lib-table`, `fp-lib-table`, `shine-keyboard-revb.kicad_sym` and
`shine-keyboard.pretty/` are project-local and use only `${KIPRJMOD}` relative
paths. The schematic embeds the resolved symbols, and the PCB embeds the
resolved footprints; the local libraries additionally keep reassignment and
future editing functional. The standard KiCad libraries are a toolchain
dependency and are not vendored.

The release-relevant CH552T TSSOP-20 physical mapping is:

| Pin | Function / Rev.B net |
|---:|---|
| 14 | P3.6 / UDP — USB D+ |
| 15 | P3.7 / UDM — USB D- |
| 16 | P1.3 / XO — NC |
| 17 | P1.2 / XI — NC |
| 18 | GND / VSS — GND |
| 19 | VCC / VDD — USB VBUS |
| 20 | V33 — V33 decoupling |

See `docs/reproducibility-report.md` for the source-level pin and footprint
checks, including U2 and J1.

An optional repeatable physical-pad check is included. Run it with KiCad's
bundled Python so that `pcbnew` is available:

```text
"C:\Program Files\KiCad\10.0\bin\python.exe" tools/verify_hardware.py
```

## Firmware

Prerequisites:

- Python 3.9 or newer; only the standard library is used
- SDCC 4.6.0 with `sdcc` and `packihx` on `PATH`
  (`C:\Program Files\SDCC\bin` is auto-detected on Windows)

From this directory, make a clean test-only build with:

```text
python firmware/build.py --prototype --clean
```

The build generates its two C include files from editable JSON, compiles every
source file, checks the CH552 interrupt vectors and ROM-bootloader jump, and
writes:

```text
firmware/build/shine-programmable.hex
firmware/build/shine-programmable.bin
firmware/reports/build-report.json
```

Generated files and build products are ignored and are not part of this source
set. Run `python firmware/build.py --clean-only` to return to the published
tree. GNU Make users may run `make -C firmware prototype`.

### Flashing overview

Enter the CH552 ROM bootloader by bridging PCB test pads TP6 (`BV`) and TP7
(`D+`) while connecting USB, then remove the bridge. In WCHISPStudio select
CH55x / CH552 / USB and load `shine-programmable.hex` into **Object File1**,
not DataFlash File. Keep DataFlash unchanged. A working Programmable 2.3.1 or
newer image can also request the same ROM updater through the documented Vendor
HID handoff; physical TP6–TP7 recovery remains available.

## USB VID/PID

**No production PID has been allocated yet.**

`firmware/config/usb-identity.json` is the only editable identity source. The
published configuration uses pid.codes test identity `1209:0001` and is marked
`TEST ONLY / NOT FOR DISTRIBUTION OR SALE`. `production_pid` contains the
literal `PID_CODES_PID_PLACEHOLDER`; it is not an allocation.

After a pid.codes request is accepted, replace the VID/PID with the allocated
pair, set `status` to `allocated`, record the accepted registry or pull-request
URL in `allocation_evidence`, and run:

```text
python firmware/build.py --production --clean
```

The production build fails closed until all of those conditions are met. Do
not publish or sell a binary built with `1209:0001`, an unallocated candidate,
or an invented VID/PID.

Current pid.codes prerequisites and application instructions are maintained at
<https://pid.codes/howto/>. pid.codes states that it is not supported,
endorsed by, or associated with USB-IF: <https://pid.codes/faq/>.

## WebHID and configurator scope

The static Web Studio is not required to inspect, modify or build this USB
device and is therefore excluded from the minimum pid.codes source set. The
firmware remains a standard keyboard without it. Because interface 1 is a
Vendor HID configuration channel, its complete frame and command description
is retained in `docs/vendor-hid-protocol.md`; an independent configurator can
be implemented from that document and the firmware source.

## License

- Electronic hardware in `hardware/`: CERN Open Hardware Licence Version 2 -
  Permissive (`CERN-OHL-P-2.0`); see `hardware/LICENSE`.
- Firmware in `firmware/`: MIT License; see `firmware/LICENSE`.
- `tools/verify_hardware.py` and `docs/vendor-hid-protocol.md`: MIT License.
- Other explanatory/audit documents: no separate open-content licence granted.

Enclosure, keycap, artwork, product branding, and other mechanical designs are
not included in this open-source release unless explicitly stated. Trademark
rights are not granted. See the root `LICENSE` notice for the exact scope.

The firmware copyright/provenance review is recorded in
`docs/firmware-provenance-audit.md`.
