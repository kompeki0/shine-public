# Reproducibility and publication audit

Audit date: 2026-08-31  
Scope: only the files under this `pidcodes-source` directory

## Result

- Hardware source reproducibility: **PASS**
- Firmware test-identity clean build: **PASS**
- Production identity safety gate: **PASS (rejected while unallocated)**
- Secret/privacy scan: **PASS; no secret or private/order identifier found**
- Firmware provenance audit: **PASS; no incompatible third-party code identified**
- Hardware/software license completeness: **PASS; CERN-OHL-P-2.0 + MIT**
- Public repository prerequisite: **PENDING**

**PID.CODES READY: NO**

The source set is technically self-contained and now license-complete for its
electronic hardware and software. It is not application-ready until the owner
publishes this directory in a public source repository and confirms the
requested non-reserved PID immediately before opening the pid.codes pull
request.

## Hardware verification

Copied Rev.B source identity:

| File | SHA-256 |
|---|---|
| `hardware/shine-keyboard-revb.kicad_pro` | `f5296aa52843fc70f30b5204f8da4e29b15c33ed610b5fcdeeea56b8d0f68042` |
| `hardware/shine-keyboard-revb.kicad_sch` | `33e3dc192eb8b692abc262767cd372044b2b2a8e23aa43718b929a3b9de9527e` |
| `hardware/shine-keyboard-revb.kicad_pcb` | `a84929a631d71d893212c61536724c56d93b5957cc4af6ca6220d2fb6168edda` |
| `hardware/shine-keyboard-revb.kicad_sym` | `85b7a46113b62e6029d123ef173c675c1f65bafe81854ba5bb90d2d1e26da7c4` |
| `hardware/shine-keyboard-revb.kicad_dru` | `c1bb20fb5edbfb9c66bfb1ac184ed28374e138ef03aa86cc4cc8aedaaee3ff18` |

KiCad CLI 10.0.4 loaded only the copied project and produced:

- schematic ERC: 0 errors, 0 warnings;
- PCB DRC: 0 violations, 0 unconnected pads, 0 footprint errors;
- schematic netlist export: success;
- local-library check: all eight referenced `shine-keyboard` footprints exist;
- library tables: only `${KIPRJMOD}` relative paths, no parent/original-tree path.

The repeatable `tools/verify_hardware.py` check uses KiCad's `pcbnew` module and
passed the complete CH552T symbol table plus U1/U2/J1 physical PCB pad maps.
U1, U2 and J1 remain on B.Cu.

Critical U1 result:

| Physical pin | Symbol function | PCB net | Result |
|---:|---|---|---|
| 14 | P3.6/UDP | `/USB_D+` | PASS |
| 15 | P3.7/UDM | `/USB_D-` | PASS |
| 16 | P1.3/XO | unconnected | PASS |
| 17 | P1.2/XI | unconnected | PASS |
| 18 | GND | `/GND` | PASS |
| 19 | VCC | `/VBUS` | PASS |
| 20 | V33 | `/V33` | PASS |

The same source-level audit passed U2 USBLC6-2SC6 pins 1–6 and J1 USB-C
A/B/SH pins, including D+/D-, CC1/CC2, VBUS and GND continuity. This verifies
the editable PCB, not a Gerber substitute.

## Firmware verification

Selected source: Programmable firmware 2.4.0.

Reason: on received Rev.B hardware, this line has passed normal programmable
input and WebHID configuration, and its 2.3.1 update-handoff implementation has
physically enumerated the WCH ROM updater. Version 2.4.0 retains that behavior
while removing end-user engineering diagnostics and separating product
identity. The fixed-function recovery firmware is useful but is not the
intended product firmware, so duplicating it would not be a minimum source set.

Command executed from the parent repository using only this copied tree:

```text
uv run python release/pidcodes-source/firmware/build.py --prototype --clean
```

`uv run` was required only because the current Windows terminal's plain
`python.exe` launcher was unavailable. The build script imports only Python
standard-library modules and the published command remains
`python firmware/build.py --prototype --clean` in a normal Python environment.

Build result:

| Item | Result |
|---|---|
| Compiler | SDCC 4.6.0 `#16555`, warning-free |
| Factory record | 128 bytes, CRC `0x807F` |
| Code | 13,928 / 14,336 bytes |
| XRAM | 636 linker-managed + 256 USB DMA = 892 / 1,024 bytes |
| Stack available | 129 bytes |
| HEX SHA-256 | `01879c230a666fa4dd13806183601b6ab2899c92023525cce6da4f878868e312` |
| BIN SHA-256 | `62c1a7c3fd6aca1e25951cb4a1970ebfa8a2ce9d308a7c6953acb233642e0707` |

The build regenerated factory/default and USB string descriptor includes from
the copied JSON configuration, compiled all 13 C translation units, verified
Timer2/USB vectors and the `LJMP 0x3800` recovery path, and did not reference
the original project tree.

Running `--production --clean` with the published test-only identity exited
before compilation with:

```text
production USB identity is not allocated; edit config/usb-identity.json only after documented allocation
```

## Secret and privacy scan

The copied source set was scanned recursively for credential and privacy
indicators including API keys, access tokens, passwords, private/signing/SSH
keys, email addresses, user-home absolute paths, local usernames, OneDrive
paths, JLCPCB order/cart identifiers and private URLs.

No credential, personal email/address, local user path, JLCPCB order number or
customer identifier was found. Expected technical words such as protocol
`token`, USB `TOKEN_IN/TOKEN_OUT`, public GitHub links and the public project
brand `kompeki` were reviewed as non-secret. Temporary KiCad reports and build
products were removed after recording the results.

## Major exclusions

| Excluded material | Reason |
|---|---|
| Gerber, drill, BOM, CPL, JLCPCB ZIP and placement files | Manufacturing outputs are neither editable PCB source nor needed to build firmware; they may contain order-specific context. |
| DFM screenshots, support correspondence, audit/order logs | Not needed to reproduce the electronic design; privacy/order minimization. |
| STEP, STL, case, keycap and print files | Mechanical product design is outside the electronic USB source required for this application. |
| Static Web Studio HTML/JavaScript | Keyboard firmware operates without it; the complete Vendor HID protocol is retained instead. |
| Fixed-function recovery firmware | Superseded as the intended product source by the stable Programmable line; including both would not be minimal. |
| Firmware HEX/BIN/IHX/MAP/LST/REL and build/report directories | Reproducibly generated from source and explicitly ignored. |
| Full host/browser test suites | Helpful in the private development tree but not required to inspect or clean-build the device; this report records the isolated build and source audits. |
| KiCad `.kicad_prl`, backups and autosaves | User-local UI state and temporary data; not required to open/edit the project. |
| Standard KiCad libraries and SDCC/WCHISPStudio binaries | External toolchain dependencies, not project-authored source and not redistributed. |

## Licence and application status

The owner selected CERN-OHL-P-2.0 for the complete `hardware/` Covered Source
and retained MIT for the project-authored firmware. The unmodified licence
texts and root scope notice are installed. The firmware provenance audit found
no incompatible third-party source; see `firmware-provenance-audit.md`.

Remaining application blockers:

1. This directory must be published at a stable public source URL.
2. Immediately before the pull request, choose an unused, non-reserved PID and
   update the application entry. `PID_CODES_PID_PLACEHOLDER` is not a PID.
3. After allocation is accepted, update `firmware/config/usb-identity.json`
   with the assigned pair and evidence, run the production clean build, and
   validate one physical production-identity sample before sale.

pid.codes currently requires a public repository with modifiable hardware
and/or USB source plus a recognized license file; projects containing both
hardware and software must license both. See <https://pid.codes/howto/>.
