#ifndef VICE_REGION_PROFILES_H
#define VICE_REGION_PROFILES_H

#include "game_offsets.h"

/*
 * Registered GTA VI region/version offset profiles for Vice Loader.
 *
 * Vice Loader automatically tests each profile against the live eboot.bin in memory
 * (after rebasing to the actual eboot mapping base returned by ps5debug-NG CMD_PROC_MAPS):
 *   1. Reads [onacquire_slot] and verifies it matches onacquire_orig.
 *   2. Scans the prologue of nat_PLAYER_PED_ID for `call native_lock` (0xE8 rel32).
 *
 * This makes detection 100% Title-ID-independent: any regional release (PPSA38500 AU/NZ,
 * PPSA01547 US/EU, PPSA29660 JP, or cross-region backports) that matches a profile's
 * binary layout works automatically.
 *
 * To add a new region or patch profile (e.g. PPSA01547 01.002.001, PPSA29660, 01.002.002),
 * run `python3 tools/gen_region_profile.py` against a decrypted eboot.bin and place the
 * generated header at `ViceLoader/source/region_profiles_extra.h`.
 */

typedef struct RegionProfile {
	const char* id;          /* Short identifier, e.g. "PPSA38500_01.002.001" */
	const char* description; /* Human-readable region/version note */
	GameOffsets offsets;
} RegionProfile;

#if defined(__has_include)
#if __has_include("region_profiles_extra.h")
#define VICE_HAS_EXTRA_PROFILES 1
#include "region_profiles_extra.h"
#endif
#endif

static const RegionProfile kRegionProfiles[] = {
    {
        .id = "PPSA38500_01.002.001",
        .description = "GTA VI 01.002.001 (PPSA38500 / compatible regional builds)",
        .offsets = VICE_OFFSETS_PPSA38500_01002001,
    },
#ifdef VICE_EXTRA_REGION_PROFILES
    VICE_EXTRA_REGION_PROFILES
#endif
};

#define REGION_PROFILE_COUNT (sizeof(kRegionProfiles) / sizeof(kRegionProfiles[0]))

#endif
