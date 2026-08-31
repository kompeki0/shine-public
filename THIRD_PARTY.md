# Third-party references and attribution

The Programmable firmware in this directory is MIT licensed and links no
third-party runtime library. The Web configurator is intentionally not part of
this minimum source set; only its Vendor HID protocol is documented.

- WCH CH551/CH552 datasheet and WCH device examples: documentation/reference
  only; no vendor example source or vendor header is redistributed.
- WebHID API specification and Chrome documentation: interface reference only.
- SDCC is an external GPL-licensed build tool and is not bundled.
- WCHISPStudio is an external WCH flashing tool and is not bundled.
- The project cross-checked minimal register definitions against MIT-licensed
  `dsm/USB-Blaster_CH552` commit
  `0b542e473994a5fe772976e9245fb4e5c0baa4c9`; `ch552.h` retains only hardware
  register facts, not upstream implementation code or comments.

The complete source comparison and licence conclusion are recorded in
`docs/firmware-provenance-audit.md`.
