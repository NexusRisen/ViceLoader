#ifndef VICE_NATIVES_H
#define VICE_NATIVES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "game_offsets.h"

extern GameOffsets g_offs;

/* GTA VI direct-handler ABI. Arguments are 64-bit slots, not source-level
 * parameters: Entity values occupy two slots. All native handler addresses
 * are resolved at run time via `g_offs` for multi-region compatibility. */
typedef struct NativeCtx {
	const uint64_t* args;     /* 0x00 */
	void* result;             /* 0x08 */
	int32_t arg_count;        /* 0x10: slot count */
	uint32_t data_count;      /* 0x14: cleared by the menu */
	unsigned char data[0x30]; /* 0x18: zeroed context scratch */
} NativeCtx;

_Static_assert(offsetof(NativeCtx, args) == 0x00, "native args offset");
_Static_assert(offsetof(NativeCtx, result) == 0x08, "native result offset");
_Static_assert(offsetof(NativeCtx, arg_count) == 0x10, "native count offset");
_Static_assert(offsetof(NativeCtx, data_count) == 0x14, "native data count offset");
_Static_assert(offsetof(NativeCtx, data) == 0x18, "native scratch offset");
_Static_assert(sizeof(NativeCtx) == 0x48, "native context size");

typedef struct NativeResult {
	uint64_t slot[4];
} NativeResult;
typedef struct NativeVector3 {
	float x, y, z, w;
} NativeVector3;

/* Result storage is 32 zeroed bytes, sufficient for the observed results.
 * In particular, do not use nat_call for a two-slot Entity result. */
static inline NativeResult nat_result(uintptr_t handler, const uint64_t* args, int n)
{
	uint64_t empty_args[4] = {0};
	NativeResult result = {{0}};
	NativeCtx ctx = {.args = args ? args : empty_args, .result = &result, .arg_count = n};
	((void (*)(NativeCtx*))handler)(&ctx);
	return result;
}
static inline uint64_t nat_call(uintptr_t handler, const uint64_t* args, int n)
{
	return nat_result(handler, args, n).slot[0];
}
static inline uint64_t nat0(uintptr_t h)
{
	return nat_call(h, NULL, 0);
}
static inline uint64_t nat1(uintptr_t h, uint64_t a)
{
	return nat_call(h, (uint64_t[]){a}, 1);
}
static inline uint64_t nat2(uintptr_t h, uint64_t a, uint64_t b)
{
	return nat_call(h, (uint64_t[]){a, b}, 2);
}
static inline uint64_t nat3(uintptr_t h, uint64_t a, uint64_t b, uint64_t c)
{
	return nat_call(h, (uint64_t[]){a, b, c}, 3);
}
static inline uint64_t nat4(uintptr_t h, uint64_t a, uint64_t b, uint64_t c, uint64_t d)
{
	return nat_call(h, (uint64_t[]){a, b, c, d}, 4);
}
static inline uint64_t nat5(uintptr_t h, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e)
{
	return nat_call(h, (uint64_t[]){a, b, c, d, e}, 5);
}
static inline uint64_t nat6(uintptr_t h, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f)
{
	return nat_call(h, (uint64_t[]){a, b, c, d, e, f}, 6);
}

/* The menu puts the IEEE binary32 bits in the low half of a zeroed slot. */
static inline uint64_t nat_float(float value)
{
	union {
		float f;
		uint32_t u;
	} bits = {.f = value};
	return bits.u;
}
static inline float nat_as_float(uint64_t value)
{
	union {
		uint32_t u;
		float f;
	} bits = {.u = (uint32_t)value};
	return bits.f;
}
/* This build's handler writes four contiguous floats directly to result;
 * there is no post-call vector fixup at the observed menu call sites. */
static inline NativeVector3 nat_vec3(uintptr_t handler, const uint64_t* args, int n)
{
	union {
		NativeResult raw;
		NativeVector3 vector;
	} result;
	result.raw = nat_result(handler, args, n);
	return result.vector;
}

#define NATIVE_0x61E3F9C208A4F29D (g_offs.nat_0x61E3F9C208A4F29D)
#define NATIVE_GET_VEHICLE_PED_IS_IN (g_offs.nat_GET_VEHICLE_PED_IS_IN)
#define NATIVE_SET_CLOCK_TIME (g_offs.nat_SET_CLOCK_TIME)
#define NATIVE_GET_ENTITY_COORDS (g_offs.nat_GET_ENTITY_COORDS)
#define NATIVE_SET_ENTITY_INVINCIBLE (g_offs.nat_SET_ENTITY_INVINCIBLE)
#define NATIVE_0xEC63BA54940423B9 (g_offs.nat_0xEC63BA54940423B9)
#define NATIVE_0xA3DF0FC3F6E71CA9 (g_offs.nat_0xA3DF0FC3F6E71CA9)
#define NATIVE_0x9F47B86CD5A28148 (g_offs.nat_0x9F47B86CD5A28148)
#define NATIVE_0xC55C0C33D58CEC75 (g_offs.nat_0xC55C0C33D58CEC75)
#define NATIVE_0x29CB6E04F1C0B50D (g_offs.nat_0x29CB6E04F1C0B50D)
#define NATIVE_0xDF6B189FEBC2F881 (g_offs.nat_0xDF6B189FEBC2F881)
#define NATIVE_0x3AB3C0C80248B363 (g_offs.nat_0x3AB3C0C80248B363)
#define NATIVE_0x33E80177B03DA5B6 (g_offs.nat_0x33E80177B03DA5B6)
#define NATIVE_0xFCB8DFE9665755DB (g_offs.nat_0xFCB8DFE9665755DB)
#define NATIVE_0x8D7FC24751107432 (g_offs.nat_0x8D7FC24751107432)
#define NATIVE_0xF3C87E2F9F2FF6B1 (g_offs.nat_0xF3C87E2F9F2FF6B1)
#define NATIVE_0x702229C7017811F7 (g_offs.nat_0x702229C7017811F7)
#define NATIVE_0x015459341C6A1F83 (g_offs.nat_0x015459341C6A1F83)
#define NATIVE_0xB50C7619AE6B8700 (g_offs.nat_0xB50C7619AE6B8700)
#define NATIVE_0x720E1FEEB8C2F549 (g_offs.nat_0x720E1FEEB8C2F549)
#define NATIVE_0x01F6A4A5A6E8B0E5 (g_offs.nat_0x01F6A4A5A6E8B0E5)
#define NATIVE_0xECE1B51627A201A3 (g_offs.nat_0xECE1B51627A201A3)
#define NATIVE_0x2BA240376BEA9F2D (g_offs.nat_0x2BA240376BEA9F2D)
#define NATIVE_0xA3B96F8F322C9361 (g_offs.nat_0xA3B96F8F322C9361)
#define NATIVE_0x4097FE9742C2CC15 (g_offs.nat_0x4097FE9742C2CC15)
#define NATIVE_0x11D6124E121B891A (g_offs.nat_0x11D6124E121B891A)
#define NATIVE_0x066C9A3A33F10EBF (g_offs.nat_0x066C9A3A33F10EBF)
#define NATIVE_SET_PED_CONFIG_FLAG (g_offs.nat_SET_PED_CONFIG_FLAG)
#define NATIVE_PLAYER_PED_ID (g_offs.nat_PLAYER_PED_ID)
#define NATIVE_0xDA47D31E9BE29968 (g_offs.nat_0xDA47D31E9BE29968)
#define NATIVE_CHANGE_PLAYER_PED (g_offs.nat_CHANGE_PLAYER_PED)
#define NATIVE_0xAEF704E212175383 (g_offs.nat_0xAEF704E212175383)
#define NATIVE_0x5CE1AA79C886F927 (g_offs.nat_0x5CE1AA79C886F927)
#define NATIVE_0x1B6C104179335083 (g_offs.nat_0x1B6C104179335083)
#define NATIVE_0x622A2E49ED7C4747 (g_offs.nat_0x622A2E49ED7C4747)
#define NATIVE_0xAF2E76B07C5728E9 (g_offs.nat_0xAF2E76B07C5728E9)
#define NATIVE_0x99BABF1DDA091077 (g_offs.nat_0x99BABF1DDA091077)
#define NATIVE_0xF848F103C6D37271 (g_offs.nat_0xF848F103C6D37271)
#define NATIVE_REQUEST_MODEL (g_offs.nat_REQUEST_MODEL)
#define NATIVE_IS_MODEL_A_PED (g_offs.nat_IS_MODEL_A_PED)
#define NATIVE_0xD742B065B5269106 (g_offs.nat_0xD742B065B5269106)
#define NATIVE_0x34DBCCABDC3002B3 (g_offs.nat_0x34DBCCABDC3002B3)
#define NATIVE_0x0AEFBBF666EBA88C (g_offs.nat_0x0AEFBBF666EBA88C)
#define NATIVE_0xDBAB40D05DCF1C47 (g_offs.nat_0xDBAB40D05DCF1C47)
#define NATIVE_0x4B9BA7B224E42F80 (g_offs.nat_0x4B9BA7B224E42F80)
#define NATIVE_0xD462AAF772414BFB (g_offs.nat_0xD462AAF772414BFB)
#define NATIVE_0xD884BE07200F2BE8 (g_offs.nat_0xD884BE07200F2BE8)
#define NATIVE_0x2138E9FF1666FAAD (g_offs.nat_0x2138E9FF1666FAAD)
#define NATIVE_0xE1CEBD1DD4CBAE05 (g_offs.nat_0xE1CEBD1DD4CBAE05)
#define NATIVE_0x64F3F1110638A77E (g_offs.nat_0x64F3F1110638A77E)
#define NATIVE_0xF8D9720AB9633C40 (g_offs.nat_0xF8D9720AB9633C40)
#define NATIVE_0x116EA2F58A73CB9F (g_offs.nat_0x116EA2F58A73CB9F)
#define NATIVE_0x4696A1E656B0C1F5 (g_offs.nat_0x4696A1E656B0C1F5)
#define NATIVE_0xBAF45734DD937C4E (g_offs.nat_0xBAF45734DD937C4E)
#define NATIVE_0xCAEF901A142F5B16 (g_offs.nat_0xCAEF901A142F5B16)
#define NATIVE_0xFE1F80AD8D9CCCDA (g_offs.nat_0xFE1F80AD8D9CCCDA)
#define NATIVE_0x6641A3E95C5A9BCF (g_offs.nat_0x6641A3E95C5A9BCF)

#endif
