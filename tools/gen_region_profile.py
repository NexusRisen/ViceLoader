#!/usr/bin/env python3
"""
Vice Loader multi-region eboot signature extractor & profile generator.

Workflow to add support for ANY GTA VI region (PPSA01547 US/EU, PPSA29660 JP, etc.)
or patch version (01.002.002, 01.003.xxx):

  1. Extract AOB + RIP-relative xref signatures from the reference PPSA38500 01.002.001 eboot ELF:
       python3 tools/gen_region_profile.py extract \\
           --ref-eboot /path/to/PPSA38500_01.002.001_eboot.elf \\
           --out tools/ppsa38500_sigs.json

  2. Port all ~150 offsets automatically to any target region/version eboot ELF:
       python3 tools/gen_region_profile.py port \\
           --sigs tools/ppsa38500_sigs.json \\
           --target-eboot /path/to/PPSA01547_01.002.001_eboot.elf \\
           --id PPSA01547_01.002.001 \\
           --desc "GTA VI US/EU 01.002.001" \\
           --out ViceLoader/source/region_profiles_extra.h

  3. Rebuild ViceLoader.elf (the Makefile automatically picks up region_profiles_extra.h).
"""

from __future__ import annotations

import argparse
import json
import re
import struct
import sys
from pathlib import Path
from typing import Dict, List, Optional, Tuple

ROOT = Path(__file__).resolve().parents[1]
GAME_OFFSETS_H = ROOT / "ViceMenu" / "src" / "game_offsets.h"


class ElfImage:
    """Minimal 64-bit little-endian ELF loader for decrypted PS5 eboot ELFs."""

    def __init__(self, path: Path) -> None:
        self.path = path
        self.data = path.read_bytes()
        if self.data[:4] != b"\x7fELF" or self.data[4] != 2 or self.data[5] != 1:
            raise ValueError(f"{path}: not a 64-bit little-endian ELF (decrypt SELF to ELF first)")

        e_phoff = struct.unpack_from("<Q", self.data, 32)[0]
        e_phentsize, e_phnum = struct.unpack_from("<HH", self.data, 54)

        self.segments: List[Tuple[int, int, int, int, int]] = []  # (vaddr, memsz, offset, filesz, flags)
        self.text_vaddr = 0
        self.text_bytes = b""
        self.base_vaddr = 0

        for i in range(e_phnum):
            off = e_phoff + i * e_phentsize
            p_type, p_flags, p_offset, p_vaddr, _p_paddr, p_filesz, p_memsz, _p_align = struct.unpack_from(
                "<IIQQQQQQ", self.data, off
            )
            if p_type == 1:  # PT_LOAD
                self.segments.append((p_vaddr, p_memsz, p_offset, p_filesz, p_flags))
                if self.base_vaddr == 0 or p_vaddr < self.base_vaddr:
                    self.base_vaddr = p_vaddr
                if (p_flags & 1) and len(self.text_bytes) < p_filesz:  # PF_X
                    self.text_vaddr = p_vaddr
                    self.text_bytes = self.data[p_offset : p_offset + p_filesz]

        if not self.text_bytes:
            raise ValueError(f"{path}: no executable PT_LOAD segment found")

    def read_vaddr(self, vaddr: int, size: int) -> Optional[bytes]:
        for seg_va, _memsz, seg_off, filesz, _flags in self.segments:
            if seg_va <= vaddr and vaddr + size <= seg_va + filesz:
                pos = seg_off + (vaddr - seg_va)
                return self.data[pos : pos + size]
        return None

    def is_exec(self, vaddr: int) -> bool:
        return self.text_vaddr <= vaddr < self.text_vaddr + len(self.text_bytes)


def parse_default_offsets(header_path: Path) -> Tuple[int, Dict[str, int], List[int]]:
    """Parse VICE_OFFSETS_PPSA38500_01002001 from ViceMenu/src/game_offsets.h."""
    text = header_path.read_text(encoding="utf-8")
    m = re.search(r"#define\s+VICE_OFFSETS_PPSA38500_01002001\b(.*?)(?:\n#endif|\Z)", text, re.S)
    if not m:
        raise RuntimeError(f"Could not find VICE_OFFSETS_PPSA38500_01002001 in {header_path}")
    body = m.group(1)

    fields: Dict[str, int] = {}
    for fm in re.finditer(r"\.([A-Za-z0-9_]+)\s*=\s*UINT64_C\((0x[0-9a-fA-F]+)\)", body):
        fields[fm.group(1)] = int(fm.group(2), 16)

    vm = re.search(r"\.visual_offsets\s*=\s*\{(.*?)\}", body, re.S)
    visual: List[int] = []
    if vm:
        visual = [int(x, 16) for x in re.findall(r"0x[0-9a-fA-F]+", vm.group(1))]

    game_base = fields.pop("game_base", 0x400000)
    return game_base, fields, visual


def make_code_sig(buf: bytes) -> Tuple[str, str]:
    """Create a hex + mask signature, wildcarding obvious rel32 / rip-rel displacements."""
    mask = bytearray(b"\xff" * len(buf))
    i = 0
    n = len(buf)
    while i < n:
        b = buf[i]
        # CALL rel32 / JMP rel32
        if b in (0xE8, 0xE9) and i + 5 <= n:
            mask[i + 1 : i + 5] = b"\x00\x00\x00\x00"
            i += 5
            continue
        # Jcc rel32 (0F 80..8F)
        if b == 0x0F and i + 6 <= n and 0x80 <= buf[i + 1] <= 0x8F:
            mask[i + 2 : i + 6] = b"\x00\x00\x00\x00"
            i += 6
            continue
        # Common RIP-relative ModRM (mod=00, rm=101 -> (modrm & 0xC7) == 0x05) after REX+opcode
        if 0x40 <= b <= 0x4F and i + 7 <= n and buf[i + 1] in (0x8B, 0x8D, 0x89, 0x3B, 0x83, 0x85, 0x0F):
            modrm_idx = i + 3 if buf[i + 1] == 0x0F else i + 2
            if modrm_idx + 5 <= n and (buf[modrm_idx] & 0xC7) == 0x05:
                mask[modrm_idx + 1 : modrm_idx + 5] = b"\x00\x00\x00\x00"
                i = modrm_idx + 5
                continue
        i += 1
    return buf.hex(), mask.hex()


def scan_pattern(haystack: bytes, pat: bytes, mask: bytes) -> List[int]:
    """Fast anchor-based masked byte-pattern search."""
    plen = len(pat)
    # Pick the longest contiguous non-wildcard run as an anchor for bytes.find()
    best_start, best_len = 0, 0
    cur_start, cur_len = 0, 0
    for idx, m in enumerate(mask):
        if m == 0xFF:
            if cur_len == 0:
                cur_start = idx
            cur_len += 1
            if cur_len > best_len:
                best_start, best_len = cur_start, cur_len
        else:
            cur_len = 0
    if best_len < 3:
        return []

    anchor = pat[best_start : best_start + best_len]
    hits: List[int] = []
    pos = 0
    limit = len(haystack) - plen
    while True:
        found = haystack.find(anchor, pos)
        if found == -1:
            break
        start = found - best_start
        if 0 <= start <= limit:
            ok = True
            for j in range(plen):
                if mask[j] and haystack[start + j] != pat[j]:
                    ok = False
                    break
            if ok:
                hits.append(start)
                if len(hits) > 4:
                    break
        pos = found + 1
    return hits


def find_rip_xref(elf: ElfImage, target_va: int) -> Optional[Tuple[int, int]]:
    """Find a unique RIP-relative LEA/MOV instruction in .text referencing target_va.
    Returns (ins_offset_in_text, disp_offset_from_ins_start)."""
    text = elf.text_bytes
    base = elf.text_vaddr
    n = len(text)
    for i in range(n - 7):
        b0 = text[i]
        if 0x40 <= b0 <= 0x4F and text[i + 1] in (0x8D, 0x8B, 0x89) and (text[i + 2] & 0xC7) == 0x05:
            disp = struct.unpack_from("<i", text, i + 3)[0]
            if base + i + 7 + disp == target_va:
                return (i, 3)
    return None


def cmd_extract(args: argparse.Namespace) -> int:
    elf = ElfImage(Path(args.ref_eboot))
    ref_base, fields, visual = parse_default_offsets(GAME_OFFSETS_H)
    print(f"Loaded reference ELF: base=0x{elf.base_vaddr:x}, text=0x{elf.text_vaddr:x} ({len(elf.text_bytes):,} bytes)")

    sigs: Dict[str, dict] = {}
    extracted = 0

    for name, val in fields.items():
        va = (ref_base + val) if name.endswith("_rva") else val
        is_rva = name.endswith("_rva")

        if elf.is_exec(va):
            raw = elf.read_vaddr(va, 32)
            if raw:
                pat_hex, mask_hex = make_code_sig(raw)
                hits = scan_pattern(elf.text_bytes, bytes.fromhex(pat_hex), bytes.fromhex(mask_hex))
                if len(hits) == 1:
                    sigs[name] = {"kind": "code", "is_rva": is_rva, "pat": pat_hex, "mask": mask_hex}
                    extracted += 1
                    continue
        else:
            xref = find_rip_xref(elf, va)
            if xref:
                ins_off, disp_off = xref
                win_start = max(0, ins_off - 8)
                win = elf.text_bytes[win_start : win_start + 32]
                pat_hex, mask_hex = make_code_sig(win)
                # Ensure the target disp32 itself is wildcarded
                rel_disp = (ins_off - win_start) + disp_off
                mb = bytearray.fromhex(mask_hex)
                mb[rel_disp : rel_disp + 4] = b"\x00\x00\x00\x00"
                mask_hex = mb.hex()
                hits = scan_pattern(elf.text_bytes, bytes.fromhex(pat_hex), bytes.fromhex(mask_hex))
                if len(hits) == 1:
                    sigs[name] = {
                        "kind": "rip_xref",
                        "is_rva": is_rva,
                        "pat": pat_hex,
                        "mask": mask_hex,
                        "disp_off": rel_disp,
                        "next_ip_off": (ins_off - win_start) + disp_off + 4,
                    }
                    extracted += 1
                    continue

        sigs[name] = {"kind": "unresolved", "is_rva": is_rva, "ref_val": hex(val)}

    vis_sigs = []
    for idx, rva in enumerate(visual):
        va = ref_base + rva
        raw = elf.read_vaddr(va - 8, 32)
        if raw:
            pat_hex, mask_hex = make_code_sig(raw)
            hits = scan_pattern(elf.text_bytes, bytes.fromhex(pat_hex), bytes.fromhex(mask_hex))
            if len(hits) == 1:
                vis_sigs.append({"index": idx, "pat": pat_hex, "mask": mask_hex, "bias": 8})
                continue
        vis_sigs.append({"index": idx, "ref_rva": hex(rva)})

    out_path = Path(args.out)
    out_path.write_text(
        json.dumps({"ref_base": hex(ref_base), "fields": sigs, "visual": vis_sigs}, indent=2),
        encoding="utf-8",
    )
    print(f"Extracted {extracted}/{len(fields)} unique field signatures -> {out_path}")
    return 0


def cmd_port(args: argparse.Namespace) -> int:
    sig_db = json.loads(Path(args.sigs).read_text(encoding="utf-8"))
    elf = ElfImage(Path(args.target_eboot))
    print(f"Scanning target ELF: base=0x{elf.base_vaddr:x}, text=0x{elf.text_vaddr:x} ({len(elf.text_bytes):,} bytes)")

    resolved: Dict[str, int] = {}
    missing: List[str] = []

    for name, entry in sig_db["fields"].items():
        kind = entry["kind"]
        if kind == "code":
            hits = scan_pattern(elf.text_bytes, bytes.fromhex(entry["pat"]), bytes.fromhex(entry["mask"]))
            if len(hits) == 1:
                va = elf.text_vaddr + hits[0]
                resolved[name] = (va - elf.base_vaddr) if entry["is_rva"] else va
            else:
                missing.append(f"{name} (code hits={len(hits)})")
                resolved[name] = 0
        elif kind == "rip_xref":
            hits = scan_pattern(elf.text_bytes, bytes.fromhex(entry["pat"]), bytes.fromhex(entry["mask"]))
            if len(hits) == 1:
                off = hits[0]
                disp = struct.unpack_from("<i", elf.text_bytes, off + entry["disp_off"])[0]
                va = elf.text_vaddr + off + entry["next_ip_off"] + disp
                resolved[name] = (va - elf.base_vaddr) if entry["is_rva"] else va
            else:
                missing.append(f"{name} (xref hits={len(hits)})")
                resolved[name] = 0
        else:
            missing.append(f"{name} (no sig)")
            resolved[name] = 0

    vis_out: List[int] = []
    for v in sig_db["visual"]:
        if "pat" in v:
            hits = scan_pattern(elf.text_bytes, bytes.fromhex(v["pat"]), bytes.fromhex(v["mask"]))
            if len(hits) == 1:
                va = elf.text_vaddr + hits[0] + v["bias"]
                vis_out.append(va - elf.base_vaddr)
                continue
        vis_out.append(0)

    print(f"Resolved {len(resolved) - len(missing)}/{len(resolved)} fields; visual sites: {sum(1 for x in vis_out if x)}/{len(vis_out)}")
    if missing:
        print("Unresolved fields (need manual review or wider signature):")
        for m in missing[:25]:
            print(f"  - {m}")
        if len(missing) > 25:
            print(f"  ... and {len(missing) - 25} more")

    lines = [
        f"/* Auto-generated by tools/gen_region_profile.py for {args.id} */",
        "#define VICE_EXTRA_REGION_PROFILES \\",
        "    { \\",
        f'        .id = "{args.id}", \\',
        f'        .description = "{args.desc}", \\',
        "        .offsets = { \\",
        "            .magic = VICE_OFFSETS_MAGIC, \\",
        "            .version = VICE_OFFSETS_VERSION, \\",
        "            .flags = 0, \\",
        f"            .game_base = UINT64_C(0x{elf.base_vaddr:08x}), \\",
        f'            .profile_name = "{args.id[:31]}", \\',
    ]
    for name, val in resolved.items():
        lines.append(f"            .{name} = UINT64_C(0x{val:08x}), \\")
    vis_str = ", ".join(f"0x{x:08x}u" for x in vis_out)
    lines.append(f"            .visual_offsets = {{{vis_str}}}, \\")
    lines.append("            .visual_pad = 0, \\")
    lines.append("        }, \\")
    lines.append("    },")

    out_path = Path(args.out)
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Wrote profile header -> {out_path}")
    return 0


def main() -> int:
    p = argparse.ArgumentParser(description="Vice Loader multi-region eboot signature & profile tool")
    sub = p.add_subparsers(dest="cmd", required=True)

    pe = sub.add_parser("extract", help="Extract AOB/xref signatures from reference PPSA38500 01.002.001 eboot ELF")
    pe.add_argument("--ref-eboot", required=True, help="Path to decrypted PPSA38500 01.002.001 eboot.elf")
    pe.add_argument("--out", required=True, help="Output JSON signature database")
    pe.set_defaults(func=cmd_extract)

    pp = sub.add_parser("port", help="Scan a target region/version eboot ELF and emit region_profiles_extra.h")
    pp.add_argument("--sigs", required=True, help="Signature JSON from extract")
    pp.add_argument("--target-eboot", required=True, help="Path to target region decrypted eboot.elf")
    pp.add_argument("--id", required=True, help="Profile ID, e.g. PPSA01547_01.002.001")
    pp.add_argument("--desc", required=True, help="Human-readable description")
    pp.add_argument("--out", required=True, help="Output header path (e.g. ViceLoader/source/region_profiles_extra.h)")
    pp.set_defaults(func=cmd_port)

    args = p.parse_args()
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
