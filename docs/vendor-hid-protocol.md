# WebHID protocol v1

Interface 1 is vendor HID Usage Page `0xFF60`, Usage `0x61`, with one 32-byte interrupt OUT (`0x02`) and one 32-byte interrupt IN (`0x82`). There is no Report ID; WebHID calls `sendReport(0, data)` and receives `reportId === 0`.

Frame bytes: command, sequence, payload length 0–26, flags/status, 26-byte zero-padded payload, then little-endian CRC-16/CCITT-FALSE over bytes 0–29. A response command is request command OR `0x80`.

| Command | Request | Successful response |
|---:|---|---|
| `01` GET_INFO | empty | 17-byte device info |
| `02` READ_CONFIG | offset, length 1–26 | bytes |
| `10` BEGIN_WRITE | 128, expected CRC16 | empty |
| `11` WRITE_CHUNK | offset + 1–25 bytes | offset, accepted length |
| `12` COMMIT_WRITE | expected CRC16 | generation, config CRC |
| `13` ABORT_WRITE | empty | empty |
| `20` FACTORY_RESET_ARM | empty | session token u32 |
| `21` FACTORY_RESET_CONFIRM | token u32 | generation, config CRC |
| `22` BOOTLOADER_ARM | empty | session token u32 |
| `23` BOOTLOADER_CONFIRM | token u32 | empty, followed by ROM bootloader handoff |

GET_INFO offsets: protocol major/minor 0/1; firmware major/minor/patch 2–4; schema 5; config size u16 6–7; key/layer/macro/step counts 8–11; max chunk 12; capability flags u16 13–14; generation 15; config state 16. Firmware 2.4.0 reports schema 3. Capability bits are layers `0x0001`, macros `0x0002`, persistent config `0x0004`, factory reset `0x0008`, ROM bootloader handoff `0x0010`, and engineering diagnostics `0x0020`. The product release reports `0x001F`; reserved engineering commands `0x03`/`0x04` are absent from both the release image and end-user Studio. Config states are 0 saved-valid, 1 compiled defaults, 2 Safe start defaults, and 3 schema-v1/v2 migrated in RAM.

Status values `00..0B` are OK, CRC, length, command, range, state, schema, config validation, Flash write, busy, token, timeout. Malformed frames do not change configuration. Transactions expire after 30 seconds of inactivity or a USB lifecycle reset. Factory-reset and bootloader tokens expire after 5 seconds, are bound to their corresponding CONFIRM command, and are cleared on session reset.

BOOTLOADER_ARM is rejected while a configuration write owns the staging buffer. A valid BOOTLOADER_CONFIRM first cancels behavior engines and requests an all-zero keyboard report. Firmware sends the empty success response and waits until the host has completed that Vendor HID IN transfer and EP1 is neutral. It then disables USB interrupts, clears the application USB pull-up/port, resets the SIE, waits 100 ms in the detached state, disables global interrupts, and executes an absolute jump to the CH552 ROM bootloader at `0x3800`. No Data Flash configuration bytes are changed. The physical TP6–TP7 boot path remains the independent recovery route. Studio requires firmware 2.3.1 or later because 2.3.0 lacked the explicit USB detach.

WebHID behavior follows the [WebHID specification](https://wicg.github.io/webhid/) and Chrome's [WebHID device connection guide](https://developer.chrome.com/docs/capabilities/hid): permission is user initiated, previously granted interfaces are found with `getDevices()`, the filter includes VID/PID plus top-level usage, and the standard keyboard collection remains separate/protected.
