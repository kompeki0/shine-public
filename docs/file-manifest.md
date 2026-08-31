# Complete file manifest

This source set contains 58 published files. Generated build outputs are not
counted and are removed/ignored.

## Root and documentation

| File | Purpose | Why required |
|---|---|---|
| `.gitignore` | Excludes generated firmware and KiCad/Python temporary files | Keeps the public source repository free of binaries and local state |
| `LICENSE` | Separates firmware, hardware and documentation licensing scopes | Makes the current license state explicit and exposes the remaining blocker |
| `README.md` | Device, hardware, firmware, flashing, VID/PID and license instructions | Required entry point for independent inspection and reproduction |
| `THIRD_PARTY.md` | External references and non-redistributed tool attribution | Clarifies source provenance and external dependencies |
| `docs/file-manifest.md` | Complete inventory and inclusion rationale | Required public-set audit trail |
| `docs/firmware-provenance-audit.md` | Firmware copyright/origin and upstream similarity audit | Supports the owner's decision to distribute the firmware under MIT |
| `docs/reproducibility-report.md` | ERC/DRC, physical-pin, build, privacy and readiness results | Records evidence that the extracted set is self-contained |
| `docs/vendor-hid-protocol.md` | Vendor HID frame, commands and bootloader handoff | Needed to understand interface 1 without publishing the Web Studio |
| `tools/verify_hardware.py` | Source-only U1/U2/J1 and local-footprint checker | Makes the critical physical-pin audit repeatable from this set |

## Hardware project

| File | Purpose | Why required |
|---|---|---|
| `hardware/LICENSE` | Unmodified CERN-OHL-P-2.0 licence text | Grants the recognized permissive OSHW licence selected by the owner |
| `hardware/fp-lib-table` | Project-relative custom footprint library registration | Keeps footprint reassignment/editing free of broken parent-tree paths |
| `hardware/sym-lib-table` | Project-relative custom symbol library registration | Resolves the audited CH552T symbol in another KiCad installation |
| `hardware/shine-keyboard-revb.kicad_pro` | KiCad 10 project settings | Normal project entry point and schematic/PCB settings |
| `hardware/shine-keyboard-revb.kicad_sch` | Editable Rev.B schematic | Required modifiable electronic schematic source |
| `hardware/shine-keyboard-revb.kicad_pcb` | Editable routed Rev.B layout | Required modifiable PCB layout with actual pad/net mapping |
| `hardware/shine-keyboard-revb.kicad_sym` | Audited project-local CH552T symbol | Preserves correct physical pins 1–20 independently of global libraries |
| `hardware/shine-keyboard-revb.kicad_dru` | Project design-rule settings | Preserves the rules used to validate the routed board |
| `hardware/shine-keyboard.pretty/C_0603_1608Metric_NoSilk.kicad_mod` | 0603 capacitor footprint | Used by C1–C3; required for editable local footprint references |
| `hardware/shine-keyboard.pretty/MX_Hotswap_1U_CPG151101S11_16.kicad_mod` | 1U Kailh hot-swap/MX footprint | Used by six top-row switches and preserves corrected top-entry geometry |
| `hardware/shine-keyboard.pretty/MX_Hotswap_2U_CPG151101S11_16.kicad_mod` | 2U Kailh hot-swap/MX footprint | Used by three bottom-row switches and preserves corrected top-entry geometry |
| `hardware/shine-keyboard.pretty/R_0603_1608Metric_NoSilk.kicad_mod` | 0603 resistor footprint | Used by CC and boot resistors |
| `hardware/shine-keyboard.pretty/SOT-23-6_NoSilk.kicad_mod` | USBLC6-2SC6 footprint | Required for U2 USB protection pin mapping |
| `hardware/shine-keyboard.pretty/TestPoint_Pad_D1.5mm_NoSilk.kicad_mod` | Electrical test-pad footprint | Used by USB, reset and boot/recovery test pads |
| `hardware/shine-keyboard.pretty/TSSOP-20_4.4x6.5mm_P0.65mm_NoSilk.kicad_mod` | CH552T TSSOP-20 footprint | Required for U1 physical pin numbering and assembly geometry |
| `hardware/shine-keyboard.pretty/USB_C_Receptacle_HRO_TYPE-C-31-M-12_NoSilk.kicad_mod` | HRO USB-C receptacle footprint | Required for J1 A/B/SH physical pad mapping and board-edge geometry |

## Firmware build and configuration

| File | Purpose | Why required |
|---|---|---|
| `firmware/LICENSE` | MIT license text | Recognized OSS license for the firmware source |
| `firmware/Makefile` | Optional Make entry points | Documents portable prototype, production and clean commands |
| `firmware/build.py` | Reproducible SDCC compiler/linker/build driver | Required to rebuild HEX/BIN and enforce memory/identity safety gates |
| `firmware/config/default-config.json` | Editable factory keymap, macro and behavior model | Source for the generated 128-byte Data Flash factory record |
| `firmware/config/usb-identity.json` | Editable VID, PID, manufacturer and product identity | Separates test identity and blocks unallocated production builds |
| `firmware/tools/generate_sources.py` | Generates default-record and USB-string C includes | Makes both JSON configurations deterministic compiler inputs |

## Firmware headers

| File | Purpose | Why required |
|---|---|---|
| `firmware/include/app.h` | Application behavior-engine API | Required by main loop and Vendor HID control path |
| `firmware/include/board.h` | Board clock, timer and GPIO API | Required hardware abstraction for CH552T |
| `firmware/include/ch552.h` | Minimal CH552T SFR/register/bit definitions | Required to compile USB, clock, GPIO and Data Flash access without vendor source |
| `firmware/include/config_store.h` | Persistent schema, actions and storage API | Required for editable keymap/macros and Data Flash validation |
| `firmware/include/dataflash.h` | CH552 Data Flash driver API | Required by persistent configuration storage |
| `firmware/include/fw_config.h` | Clock, USB, memory, timing and action constants | Central compiler configuration and TEST ONLY identity guard |
| `firmware/include/keyboard.h` | HID keyboard report engine API | Required to build standard keyboard interface behavior |
| `firmware/include/keymap.h` | Layer and dual-role action API | Required for programmable key resolution |
| `firmware/include/keyscan.h` | Nine-key debounce/scanner API | Required for direct active-low GPIO input |
| `firmware/include/macro.h` | Macro engine API | Required for configured key sequences |
| `firmware/include/protocol.h` | Vendor HID protocol task API | Required by main loop and configuration interface |
| `firmware/include/shine_mode.h` | Optional fixed shine! behavior API | Required by the product firmware's built-in mode |
| `firmware/include/usb_descriptors.h` | USB descriptor lookup API | Required by EP0 descriptor handling |
| `firmware/include/usb_device.h` | USB lifecycle, endpoint and report API | Required by keyboard and Vendor HID transports |

## Firmware C sources

| File | Purpose | Why required |
|---|---|---|
| `firmware/src/app.c` | Coordinates key actions, macros, layers and release behavior | Core programmable keyboard logic |
| `firmware/src/board.c` | Initializes 24 MHz clock, Timer2 and direct GPIO inputs | Reproduces CH552T board operation and timing |
| `firmware/src/config_store.c` | Validates/migrates/configures the 128-byte persistent record | Required for deterministic defaults and safe saved configuration |
| `firmware/src/dataflash.c` | Writes and reads CH552 Data Flash | Required for persistent settings on the actual MCU |
| `firmware/src/keyboard.c` | Constructs neutral/modified/6KRO Boot Keyboard reports | Required USB HID Keyboard function |
| `firmware/src/keymap.c` | Resolves layers, MT/LT and configured actions | Required programmable mapping behavior |
| `firmware/src/keyscan.c` | Debounces nine direct active-low inputs | Required physical key acquisition |
| `firmware/src/macro.c` | Executes bounded four-step macros | Required configured macro actions |
| `firmware/src/main.c` | Firmware entry point, scheduler and lifecycle reset handling | Required executable program control |
| `firmware/src/protocol.c` | Implements Vendor HID config/reset/update protocol | Required WebHID-compatible device configuration and ROM handoff |
| `firmware/src/shine_mode.c` | Implements optional fixed shine! mode and OS profiles | Required product feature retained in Programmable firmware |
| `firmware/src/usb_descriptors.c` | Device/configuration/HID/string descriptors | Required USB enumeration and identity strings |
| `firmware/src/usb_device.c` | CH552 USB SIE, EP0/EP1/EP2 and interrupt implementation | Required physical USB transport for both HID interfaces |
