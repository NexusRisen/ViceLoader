#!/usr/bin/env python3
"""
Dump the running GTA VI eboot.bin from a PS5 over ps5debug-NG (TCP port 744) into
a 64-bit ELF file compatible with tools/gen_region_profile.py.

Usage:
    python tools/dump_eboot_ps5debug.py --ip <PS5_IP> --out eboot_1.003.001.elf

Requirements:
    - ps5debug-NG v1.3.4+ running on the PS5 (port 744)
    - GTA VI running on the PS5
    - No FTP required; pure Python standard library (zero extra packages).
"""

from __future__ import annotations

import argparse
import socket
import struct
import sys
from pathlib import Path
from typing import List, Tuple

PS5DEBUG_PORT = 744
PACKET_MAGIC = 0xFFAABBCC
CMD_PROC_LIST = 0xBDAA0001
CMD_PROC_READ = 0xBDAA0002
CMD_PROC_MAPS = 0xBDAA0004
CMD_SUCCESS = 0x80000000

CHUNK_SIZE = 0x40000  # 256 KiB per CMD_PROC_READ


class Ps5DebugClient:
    def __init__(self, ip: str, port: int = PS5DEBUG_PORT, timeout: float = 10.0) -> None:
        self.ip = ip
        self.port = port
        self.sock = socket.create_connection((ip, port), timeout=timeout)
        self.sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)

    def close(self) -> None:
        try:
            self.sock.close()
        except OSError:
            pass

    def _recv_exact(self, n: int) -> bytes:
        buf = bytearray()
        while len(buf) < n:
            chunk = self.sock.recv(n - len(buf))
            if not chunk:
                raise EOFError(f"ps5debug-NG closed connection (got {len(buf)}/{n} bytes)")
            buf.extend(chunk)
        return bytes(buf)

    def _send_cmd(self, cmd: int, body: bytes = b"") -> None:
        hdr = struct.pack("<III", PACKET_MAGIC, cmd, len(body))
        self.sock.sendall(hdr + body)

    def _expect_ok(self) -> None:
        (status,) = struct.unpack("<I", self._recv_exact(4))
        if status != CMD_SUCCESS:
            raise RuntimeError(f"ps5debug-NG returned error status 0x{status:08X}")

    def proc_list(self) -> List[Tuple[str, int]]:
        self._send_cmd(CMD_PROC_LIST)
        self._expect_ok()
        (count,) = struct.unpack("<I", self._recv_exact(4))
        out: List[Tuple[str, int]] = []
        for _ in range(count):
            raw = self._recv_exact(36)
            name = raw[:32].split(b"\x00", 1)[0].decode("utf-8", errors="replace")
            (pid,) = struct.unpack("<i", raw[32:36])
            out.append((name, pid))
        return out

    def proc_maps(self, pid: int) -> List[Tuple[str, int, int, int, int]]:
        self._send_cmd(CMD_PROC_MAPS, struct.pack("<I", pid))
        self._expect_ok()
        (count,) = struct.unpack("<I", self._recv_exact(4))
        out: List[Tuple[str, int, int, int, int]] = []
        for _ in range(count):
            raw = self._recv_exact(58)
            name = raw[:32].split(b"\x00", 1)[0].decode("utf-8", errors="replace")
            start, end, offset, prot = struct.unpack("<QQQH", raw[32:58])
            out.append((name, start, end, offset, prot))
        return out

    def proc_read(self, pid: int, addr: int, length: int) -> bytes:
        self._send_cmd(CMD_PROC_READ, struct.pack("<IQI", pid, addr, length))
        self._expect_ok()
        return self._recv_exact(length)


def build_elf(segments: List[Tuple[int, int, bytes]]) -> bytes:
    """Pack dumped (vaddr, prot, data) segments into a valid 64-bit little-endian ELF."""
    ehdr_size = 64
    phdr_size = 56
    phnum = len(segments)
    header_end = ehdr_size + phdr_size * phnum
    data_off = (header_end + 0x3FFF) & ~0x3FFF

    phdrs = bytearray()
    payload = bytearray(b"\x00" * (data_off - header_end))
    cur_off = data_off

    for vaddr, prot, data in segments:
        # Convert FreeBSD PROT_READ(1)/WRITE(2)/EXEC(4) -> ELF PF_R(4)/PF_W(2)/PF_X(1)
        p_flags = 0
        if prot & 1:
            p_flags |= 4
        if prot & 2:
            p_flags |= 2
        if prot & 4:
            p_flags |= 1

        size = len(data)
        phdrs.extend(
            struct.pack(
                "<IIQQQQQQ",
                1,        # PT_LOAD
                p_flags,  # p_flags
                cur_off,  # p_offset
                vaddr,    # p_vaddr
                vaddr,    # p_paddr
                size,     # p_filesz
                size,     # p_memsz
                0x4000,   # p_align
            )
        )
        payload.extend(data)
        pad = ((cur_off + size + 0x3FFF) & ~0x3FFF) - (cur_off + size)
        if pad:
            payload.extend(b"\x00" * pad)
        cur_off += size + pad

    e_ident = b"\x7fELF" + bytes([2, 1, 1, 9]) + b"\x00" * 8
    ehdr = struct.pack(
        "<16sHHIQQQIHHHHHH",
        e_ident,
        2,          # ET_EXEC
        62,         # EM_X86_64
        1,          # EV_CURRENT
        segments[0][0] if segments else 0x400000,
        ehdr_size,  # e_phoff
        0,          # e_shoff
        0,          # e_flags
        ehdr_size,
        phdr_size,
        phnum,
        0,
        0,
        0,
    )
    return ehdr + bytes(phdrs) + bytes(payload)


def main() -> int:
    ap = argparse.ArgumentParser(description="Dump GTA VI eboot.bin from PS5 via ps5debug-NG (port 744)")
    ap.add_argument("--ip", required=True, help="PS5 IP address on your local network (e.g. 192.168.1.50)")
    ap.add_argument("--port", type=int, default=PS5DEBUG_PORT, help="ps5debug-NG port (default: 744)")
    ap.add_argument("--out", default="eboot_dump.elf", help="Output ELF path (default: eboot_dump.elf)")
    ap.add_argument("--text-only", action="store_true", help="Dump only the executable .text segment (faster)")
    args = ap.parse_args()

    print(f"Connecting to ps5debug-NG at {args.ip}:{args.port}...")
    dbg = Ps5DebugClient(args.ip, args.port)
    try:
        procs = dbg.proc_list()
        eboot_pids = [pid for name, pid in procs if "eboot.bin" in name]
        if not eboot_pids:
            print("ERROR: eboot.bin not found in process list. Is GTA VI running?")
            return 1
        pid = eboot_pids[-1]
        print(f"Found eboot.bin: PID={pid}")

        maps = dbg.proc_maps(pid)
        selected: List[Tuple[str, int, int, int]] = []
        for name, start, end, _off, prot in maps:
            # Keep readable main executable mappings ('executable' or 'eboot.bin'); skip XOM/sigtramp/heaps
            if not (prot & 1):
                continue
            is_eboot = (name == "executable") or ("eboot.bin" in name and start < 0x100000000)
            if not is_eboot:
                continue
            if args.text_only and not (prot & 4):
                continue
            selected.append((name or "executable", start, end, prot))

        if not selected:
            print("ERROR: No readable eboot.bin mappings found.")
            return 2

        total_bytes = sum(end - start for _, start, end, _ in selected)
        print(f"Selected {len(selected)} segment(s), total {total_bytes / (1024 * 1024):.1f} MiB:")
        for name, start, end, prot in selected:
            rwx = ("r" if prot & 1 else "-") + ("w" if prot & 2 else "-") + ("x" if prot & 4 else "-")
            print(f"  0x{start:010x} - 0x{end:010x} ({(end - start) / (1024 * 1024):6.1f} MiB) {rwx}  {name}")

        dumped: List[Tuple[int, int, bytes]] = []
        done = 0
        for name, start, end, prot in selected:
            seg_buf = bytearray()
            addr = start
            while addr < end:
                n = min(CHUNK_SIZE, end - addr)
                try:
                    seg_buf.extend(dbg.proc_read(pid, addr, n))
                except Exception as exc:
                    print(f"\nWarn: read failed at 0x{addr:x} ({exc}); zero-filling {n} bytes")
                    seg_buf.extend(b"\x00" * n)
                addr += n
                done += n
                pct = (done * 100.0) / max(1, total_bytes)
                print(f"\rDumping... {done / (1024 * 1024):6.1f} / {total_bytes / (1024 * 1024):.1f} MiB ({pct:5.1f}%)", end="", flush=True)
            dumped.append((start, prot, bytes(seg_buf)))

        print("\nBuilding ELF...")
        out_path = Path(args.out)
        out_path.write_bytes(build_elf(dumped))
        print(f"Done! Saved {out_path} ({out_path.stat().st_size:,} bytes)")
        return 0
    finally:
        dbg.close()


if __name__ == "__main__":
    sys.exit(main())
