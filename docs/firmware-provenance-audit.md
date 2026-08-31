# Firmware copyright and licence provenance audit

Audit date: 2026-08-31  
Scope: every published file under `firmware/`, plus the associated Vendor HID
protocol document

This is a source-provenance review, not legal advice. It records the evidence
available in the project tree and public upstream references so that the owner
can make an informed MIT-licensing decision.

## Result

**PASS — no third-party expressive source code requiring an incompatible or
additional licence notice was identified.**

The published firmware may reasonably remain under the existing MIT License,
subject to the project owner's confirmation that no undisclosed code was
copied from another source outside the repository history.

## Review performed

1. Scanned all 13 C sources, 14 headers, Python build/generation scripts,
   Makefile, configuration and protocol documentation for copyright, SPDX,
   licence, author, derived/adapted/ported/copied and source-origin markers.
2. Reviewed the repository history for `programmable/firmware/`. The complete
   firmware set was introduced as new project content in commit
   `1cdd5fbd67ab305bb486e504b9cb7800ec248ee6` and subsequently modified only in
   this project. No imported-file history or foreign copyright notice appears.
3. Compared every published `.c` and `.h` file by SHA-256 with the public
   source trees below. No complete-file match was found.
4. Compared whitespace/comment-normalized contiguous source lines against both
   upstream trees. No implementation run of three or more lines matched. The
   only runs were specification constants:
   - four CH552 USB-control register bit values in `ch552.h`;
   - six standard USB HID request numeric values in `usb_device.c`.
5. Reviewed USB descriptors, endpoint state handling, Data Flash access,
   keyboard report generation, key scanning, macro/layer/MT/LT behavior,
   shine! mode and build scripts. Their structure and implementation are
   project-specific and did not match the reviewed upstream implementations.

## External references reviewed

- WCH CH551/CH552 datasheet and CH554 example package were used as hardware and
  protocol references. WCH-authored example source is not present in this
  release.
- [`dsm/USB-Blaster_CH552`](https://github.com/dsm/USB-Blaster_CH552), pinned at
  commit `0b542e473994a5fe772976e9245fb4e5c0baa4c9`, was previously used to
  cross-check CH55x register facts. That repository is MIT licensed, but no
  expressive code from it was identified in this firmware.
- [`Blinkinlabs/ch554_sdcc`](https://github.com/Blinkinlabs/ch554_sdcc), checked
  at commit `6d7aa8f351877eb709484b30cac5af3f7a375b2d`, was used as an additional
  comparison corpus. Some of its headers retain WCH copyright notices; none of
  those headers or their comments are included here.

Register addresses, bit masks, USB request numbers, descriptor field values
and ROM entry addresses are interface facts required for CH552T/USB
compatibility. The release carries a newly written minimal `ch552.h` containing
only the facts actually used by this firmware, without vendor comments or
example implementation code.

## Licence conclusion

- Project-authored firmware and associated protocol document: MIT.
- WCH documentation and examples: reference only, not redistributed.
- SDCC and WCHISPStudio: external tools, not linked or bundled.
- No GPL, reciprocal, non-commercial, binary-only, signing-key or generated
  vendor-library content was found in the published firmware set.

If the owner later imports third-party source, that file's original copyright
and licence must be retained and this audit must be repeated before release.
