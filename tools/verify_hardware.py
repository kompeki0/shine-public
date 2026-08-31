#!/usr/bin/env python3
"""Verify critical Rev.B physical pins using only this public source set.

Run with KiCad's bundled Python so that the pcbnew module is available.
"""

from __future__ import annotations

from pathlib import Path
import re

import pcbnew


ROOT = Path(__file__).resolve().parents[1]
HARDWARE = ROOT / "hardware"
BOARD = HARDWARE / "shine-keyboard-revb.kicad_pcb"
SYMBOL = HARDWARE / "shine-keyboard-revb.kicad_sym"

U1_SYMBOL_NAMES = {
    "1": "P3.2", "2": "P1.4/UCC1", "3": "P1.5/UCC2", "4": "P1.6", "5": "P1.7",
    "6": "RST", "7": "P1.0", "8": "P1.1", "9": "P3.1", "10": "P3.0",
    "11": "P3.3", "12": "P3.4", "13": "P3.5", "14": "P3.6/UDP",
    "15": "P3.7/UDM", "16": "P1.3/XO", "17": "P1.2/XI", "18": "GND",
    "19": "VCC", "20": "V33",
}
U1_NETS = {
    "1": "unconnected-(U1-P3.2-Pad1)", "2": "/KEY_I", "3": "/KEY_N",
    "4": "/KEY_E", "5": "/KEY_BANG", "6": "/RESET", "7": "/KEY_S",
    "8": "/KEY_H", "9": "/KEY_HANKAKU", "10": "/KEY_SPACE",
    "11": "/KEY_ENTER", "12": "unconnected-(U1-P3.4-Pad12)",
    "13": "unconnected-(U1-P3.5-Pad13)", "14": "/USB_D+", "15": "/USB_D-",
    "16": "unconnected-(U1-P1.3{slash}XO-Pad16)",
    "17": "unconnected-(U1-P1.2{slash}XI-Pad17)", "18": "/GND",
    "19": "/VBUS", "20": "/V33",
}
U2_NETS = {
    "1": "/USB_DP_CONN", "2": "/GND", "3": "/USB_DM_CONN",
    "4": "/USB_D-", "5": "/VBUS", "6": "/USB_D+",
}
J1_NETS = {
    "A1": "/GND", "A4": "/VBUS", "A5": "/USB_CC1", "A6": "/USB_DP_CONN",
    "A7": "/USB_DM_CONN", "A8": "unconnected-(J1-SBU1-PadA8)",
    "A9": "/VBUS", "A12": "/GND", "B1": "/GND", "B4": "/VBUS",
    "B5": "/USB_CC2", "B6": "/USB_DP_CONN", "B7": "/USB_DM_CONN",
    "B8": "unconnected-(J1-SBU2-PadB8)", "B9": "/VBUS", "B12": "/GND",
    "SH": "/GND",
}


def symbol_pin_names(path: Path) -> dict[str, str]:
    text = path.read_text(encoding="utf-8")
    start = text.index('(symbol "CH552T"')
    end = text.index('\n  (symbol "', start + 1)
    section = text[start:end]
    pairs = re.findall(
        r'\(name "([^"]+)"\s+\(effects.*?\)\)\s*'
        r'\(number "(\d+)"\s+\(effects',
        section,
        flags=re.DOTALL,
    )
    result = {number: name for name, number in pairs}
    if len(result) != 20:
        raise ValueError(f"expected 20 CH552T symbol pins, found {len(result)}")
    return result


def board_pad_nets(path: Path) -> tuple[dict[str, dict[str, str]], dict[str, object]]:
    board = pcbnew.LoadBoard(str(path))
    nets: dict[str, dict[str, str]] = {}
    footprints: dict[str, object] = {}
    for footprint in board.GetFootprints():
        ref = footprint.GetReference()
        footprints[ref] = footprint
        ref_nets: dict[str, str] = {}
        for pad in footprint.Pads():
            number = pad.GetNumber()
            if not number:
                continue
            net = pad.GetNetname()
            if number in ref_nets and ref_nets[number] != net:
                raise ValueError(f"{ref}.{number} has conflicting nets")
            ref_nets[number] = net
        nets[ref] = ref_nets
    return nets, footprints


def require_mapping(label: str, actual: dict[str, str], expected: dict[str, str]) -> None:
    failures = {
        pin: {"expected": net, "actual": actual.get(pin, "<missing>")}
        for pin, net in expected.items() if actual.get(pin) != net
    }
    if failures:
        raise ValueError(f"{label} physical-pin mapping failed: {failures}")


def main() -> int:
    require_mapping("U1 symbol", symbol_pin_names(SYMBOL), U1_SYMBOL_NAMES)
    nets, footprints = board_pad_nets(BOARD)
    require_mapping("U1 PCB", nets.get("U1", {}), U1_NETS)
    require_mapping("U2 PCB", nets.get("U2", {}), U2_NETS)
    require_mapping("J1 PCB", nets.get("J1", {}), J1_NETS)
    for reference in ("U1", "U2", "J1"):
        footprint = footprints.get(reference)
        if footprint is None:
            raise ValueError(f"missing critical footprint {reference}")
        if footprint.GetLayer() != pcbnew.B_Cu:
            raise ValueError(f"{reference} must remain on B.Cu")
    pretty = HARDWARE / "shine-keyboard.pretty"
    local_ids = {
        footprint.GetFPIDAsString().split(":", 1)[1]
        for footprint in footprints.values()
        if footprint.GetFPIDAsString().startswith("shine-keyboard:")
    }
    missing = sorted(name for name in local_ids if not (pretty / f"{name}.kicad_mod").is_file())
    if missing:
        raise ValueError(f"missing project-local footprints: {missing}")
    print("PASS: CH552T symbol pins 1..20 match the audited physical pin table")
    print("PASS: U1/U2/J1 PCB physical-pad nets match Rev.B")
    print("PASS: U1/U2/J1 remain on B.Cu")
    print(f"PASS: all {len(local_ids)} referenced project-local footprints are present")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
