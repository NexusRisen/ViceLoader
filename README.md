# Vice Loader — Vice Custom Mod (GTA VI PS5)

Open-source PS5 mod menu loader (**Vice Loader**) and in-game mod menu (**Vice Custom Mod**) for **GTA VI**, built for **PS5 firmware up to 14.42** with a **runtime multi-region offset architecture**.

Based on the open-source reconstruction of LeonidaLoader (`OpenLeonidaLoader`) and VI-Patch.

## Bundled Binaries

Ready-to-use binaries compiled with Clang/LLD and the latest `ps5-payload-dev/sdk` (FW 14.00–14.42 support) are included directly in this repository:

| File | Size | SHA-256 |
|---|---|---|
| `ViceLoader/ViceLoader.elf` | 996,792 bytes | `E2D17049673009C3AC10A62024DFA6430883A756B359945B623BD0C5CC5EB737` |
| `ViceMenu/ViceMenu.elf` (embedded in `ViceLoader.elf`) | 878,280 bytes | `63D705582A82016BEECC0FE4258135302525A559EA568A70789263193857E3AD` |

## Quick Start (PS5 FW up to 14.42)

1. Jailbreak your PS5 (e.g. **ElNino** on FW 14.00–14.42) and start an ELF payload loader.
2. Load **`ps5debug-NG` v1.3.4+** (listening on `127.0.0.1:744`).
3. Launch **GTA VI** and load into Story Mode (offline only).
4. Send **`ViceLoader/ViceLoader.elf`** to your PS5 ELF loader (e.g. port `9021`).
5. Press **L3 + Square** in-game to open/close **Vice Custom Mod**.
   - Toggle **No clothing** anytime with **D-pad Down + R3** (menu closed) or from the Player page.
   - Check `/data/vice_loader.log` on the PS5 for region profile match status and diagnostics.

## What's New in Vice Loader

- **PS5 Firmware 14.42 support:**
  - Compiled against the latest `ps5-payload-dev/sdk` (FW 14.00–14.42 kernel offsets for `kernel_dynlib_resolve`) and targets `ps5debug-NG` v1.3.4+ on port `744`.
  - Queries `ps5debug-NG` `CMD_PROC_MAPS` (`0xBDAA0004`) to detect `eboot.bin`'s live mapping base and `.text` bounds dynamically instead of blindly assuming `0x400000`.
  - Adds a hinted-allocation fallback (`dbg_alloc_hinted`) for the hook trampoline so it always lands within `rel32` reach of `PLAYER_PED_ID` on FW 14.xx.
  - Validates `kernel_dynlib_resolve` results and probes the live `eboot.bin` **before** installing any hooks so unsupported builds abort cleanly without crashing the game.
- **Multi-region runtime offset architecture:**
  - All 178 game addresses (engine functions, globals, vtables, registries, 58 direct native handlers) and all 11 VI-Patch visual site RVAs live in a shared runtime `GameOffsets` table (`ViceMenu/src/game_offsets.h`, exported as `g_offs`) instead of compile-time constants.
  - `ViceLoader` matches the running `eboot.bin` against registered profiles in `ViceLoader/source/region_profiles.h` by live binary verification (Title-ID-independent), automatically rebases if needed, and injects `g_offs` into `ViceMenu.elf`.
  - Ships with the verified `01.002.001` (`PPSA38500` / binary-compatible regional builds) profile and includes `tools/gen_region_profile.py` to port offsets to additional regions (`PPSA01547` US/EU, `PPSA29660` JP) or patches (`01.002.002`, `01.003.xxx`).
- **Vice Custom Mod branding:**
  - In-game UI header, banners, notifications, and logs (`/data/vice_loader.log`) updated to **Vice Loader / Vice Custom Mod**.

## Building from Source

### Docker on Windows (recommended)

```powershell
.\build.ps1
```

Builds the Ubuntu 24.04 + Clang/LLD + latest `ps5-payload-dev/sdk` container and outputs fresh `ViceMenu/ViceMenu.elf` and `ViceLoader/ViceLoader.elf` binaries.

### Linux / macOS native

```sh
make -C ViceMenu CLANG=clang LD=ld.lld
make -C ViceLoader PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk
```

## Adding Another GTA VI Region or Patch Version

```sh
# 1. Extract AOB + RIP-relative xref signatures from the reference PPSA38500 01.002.001 decrypted eboot ELF
python3 tools/gen_region_profile.py extract \
    --ref-eboot /path/to/PPSA38500_01.002.001_eboot.elf \
    --out tools/ppsa38500_sigs.json

# 2. Port all offsets to another region (e.g. PPSA01547 US/EU, PPSA29660 JP) or patch (01.002.002)
python3 tools/gen_region_profile.py port \
    --sigs tools/ppsa38500_sigs.json \
    --target-eboot /path/to/PPSA01547_01.002.001_eboot.elf \
    --id PPSA01547_01.002.001 \
    --desc "GTA VI US/EU 01.002.001" \
    --out ViceLoader/source/region_profiles_extra.h

# 3. Rebuild (ViceLoader automatically includes region_profiles_extra.h)
.\build.ps1
```

## Credits

- **AlexZero**: original LeonidaLoader.
- **bizkut**: OpenLeonidaLoader open-source reconstruction.
- **[VI-Patch](https://github.com/ZiZc3/VI-Patch)**: No clothing and lens/screen patches.
- **[ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk)** & **ps5debug-NG**: PS5 FW 14.42 payload and debugging stack.
