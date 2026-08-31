#!/usr/bin/env python3
"""Generate deterministic firmware includes from editable JSON configuration."""

from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_SOURCE = ROOT / "config" / "default-config.json"
IDENTITY_SOURCE = ROOT / "config" / "usb-identity.json"
DEFAULT_OUT = ROOT / "include" / "factory_default.inc"
IDENTITY_OUT = ROOT / "include" / "usb_identity.inc"

SPECIAL = {
    "noop": 0xE8, "transparent": 0xE9,
    "mo1": 0xEA, "mo2": 0xEB, "tg1": 0xEC, "tg2": 0xED,
    "macro0": 0xF0, "macro1": 0xF1, "macro2": 0xF2, "macro3": 0xF3,
}
MOD_TAP_CODES = {1 << index: 0xE0 + index for index in range(8)}
LAYER_TAP_CODES = {1: 0xEE, 2: 0xEF}
HOST_PROFILES = {"windows-jis": 0, "windows-us": 1, "macos": 2}


def crc16(data: bytes) -> int:
    crc = 0xFFFF
    for value in data:
        crc ^= value << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def action_bytes(action: dict) -> tuple[int, int]:
    kind = action["type"]
    if kind == "key":
        return int(action.get("modifiers", 0)), int(action["usage"])
    if kind == "modTap":
        return int(action["tapUsage"]), MOD_TAP_CODES[int(action["holdModifier"])]
    if kind == "layerTap":
        return int(action["tapUsage"]), LAYER_TAP_CODES[int(action["holdLayer"])]
    if kind in SPECIAL:
        return 0, SPECIAL[kind]
    raise ValueError(f"unsupported action type: {kind}")


def encode_default(model: dict, generation: int = 0) -> bytes:
    out = bytearray(128)
    out[0:4] = b"S9MP"
    settings = model["settings"]
    if model.get("version") != 3:
        raise ValueError("factory model must use schema version 3")
    if settings.get("shineHostProfile") not in HOST_PROFILES:
        raise ValueError("unsupported shineHostProfile")
    flags = 0x01 if settings.get("shineMode") else 0
    out[4:12] = bytes((3, 128, generation & 0xFF, flags,
                       settings["debounceMs"], settings["macroPressMs"], 3, 4))
    position = 12
    for layer in model["keymap"]:
        if len(layer) != 9:
            raise ValueError("each layer must contain 9 actions")
        for action in layer:
            out[position], out[position + 1] = action_bytes(action)
            position += 2
    position = 66
    macros = model["macros"]
    if len(macros) != 4:
        raise ValueError("exactly four macros are required")
    for macro in macros:
        if len(macro) > 4:
            raise ValueError("macro has more than four steps")
        for step in macro:
            out[position:position + 3] = bytes((step.get("modifiers", 0), step["usage"], step.get("delay10ms", 0)))
            position += 3
        position += (4 - len(macro)) * 3
    out[114] = HOST_PROFILES[settings["shineHostProfile"]]
    if int(settings["tapHoldMs"]) != 200:
        raise ValueError("schema v3 uses a fixed 200 ms Tap/Hold term")
    value = crc16(out[:125])
    out[125:127] = value.to_bytes(2, "little")
    out[127] = 0xA5
    return bytes(out)


def descriptor_macro(name: str, value: str) -> str:
    try:
        encoded = value.encode("ascii")
    except UnicodeEncodeError as error:
        raise ValueError(f"{name} must currently be ASCII") from error
    if not encoded or len(encoded) > 62:
        raise ValueError(f"{name} must contain 1..62 ASCII bytes")
    payload = [2 + len(encoded) * 2, "DESC_STRING"]
    for byte in encoded:
        payload.extend((f"0x{byte:02X}", "0x00"))
    return f"#define {name} " + ", ".join(str(item) for item in payload)


def validate_identity(identity: dict) -> None:
    if identity.get("schema") != 1:
        raise ValueError("unsupported USB identity schema")
    status = identity.get("status")
    if status not in {"test-only-unallocated", "allocated"}:
        raise ValueError("unsupported USB identity status")
    vid = int(identity["vendor_id"], 0)
    pid = int(identity["product_id"], 0)
    if not 0 <= vid <= 0xFFFF or not 0 <= pid <= 0xFFFF:
        raise ValueError("VID/PID must be 16-bit values")
    if status == "test-only-unallocated":
        if (vid, pid) != (0x1209, 0x0001):
            raise ValueError("test-only build must use pid.codes testing identity 1209:0001")
        if "TEST ONLY" not in identity.get("warning", ""):
            raise ValueError("test-only identity requires an explicit warning")
    elif not identity.get("allocation_evidence") or (vid, pid) == (0x1209, 0x0001):
        raise ValueError("allocated identity requires evidence and a non-test PID")


def main() -> None:
    model = json.loads(DEFAULT_SOURCE.read_text(encoding="utf-8"))
    identity = json.loads(IDENTITY_SOURCE.read_text(encoding="utf-8"))
    validate_identity(identity)
    encoded = encode_default(model)
    rows = [encoded[index:index + 16] for index in range(0, len(encoded), 16)]
    body = ",\n    ".join(", ".join(f"0x{byte:02X}" for byte in row) for row in rows)
    DEFAULT_OUT.write_text(
        "/* Generated by tools/generate_sources.py; do not edit. */\n"
        f"#define FACTORY_DEFAULT_CRC 0x{crc16(encoded[:125]):04X}u\n"
        "static const __code uint8_t factory_default_bytes[CONFIG_SIZE] = {\n    "
        + body + "\n};\n", encoding="utf-8", newline="\n")
    IDENTITY_OUT.write_text(
        "/* Generated by tools/generate_sources.py; edit config/usb-identity.json. */\n"
        + descriptor_macro("USB_MANUFACTURER_STRING_DESCRIPTOR", identity["manufacturer"]) + "\n"
        + descriptor_macro("USB_PRODUCT_STRING_DESCRIPTOR", identity["product"]) + "\n",
        encoding="utf-8", newline="\n")
    print(f"generated firmware sources, factory CRC=0x{crc16(encoded[:125]):04X}")


if __name__ == "__main__":
    main()
