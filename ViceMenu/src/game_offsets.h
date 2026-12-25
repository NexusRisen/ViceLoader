#ifndef VICE_GAME_OFFSETS_H
#define VICE_GAME_OFFSETS_H

#include <stddef.h>
#include <stdint.h>

/*
 * Runtime game address table shared between ViceLoader and ViceMenu ("Vice Custom Mod").
 *
 * Instead of baking PPSA38500 01.002.001 addresses as compile-time constants into ViceMenu.elf,
 * all game functions, globals, vtables, native handlers, and visual patch RVAs live in this flat
 * structure (exported as `g_offs`). ViceLoader populates and writes `g_offs` into the menu image
 * after detecting the running region/build (and rebasing if eboot.bin is mapped at a non-default
 * base address).
 *
 * Conventions:
 *   - Fields ending in `_rva` and `visual_offsets[]` are relative to `game_base` (eboot vaddr).
 *   - All other `uint64_t` address fields are runtime virtual addresses (`game_base + rva`).
 */

#define VICE_OFFSETS_MAGIC UINT64_C(0x31305346464f4356) /* "VCOFFS01" */
#define VICE_OFFSETS_VERSION 1u
#define VICE_VISUAL_SITE_COUNT 11u

typedef struct GameOffsets {
	/* ---- Header & metadata ---------------------------------------- */
	uint64_t magic;
	uint32_t version;
	uint32_t flags;
	uint64_t game_base; /* Default/resolved eboot.bin mapping base (typically 0x400000) */
	char profile_name[32];

	/* ---- Loader hook & HUD discovery addresses -------------------- */
	uint64_t pad_callback_slot_rva; /* RVA from game_base: game input callback fn-ptr slot */
	uint64_t onacquire_slot;        /* runtime addr: OnAcquire fn-ptr slot */
	uint64_t onacquire_orig;        /* runtime addr: expected original value of onacquire_slot */
	uint64_t native_lock;           /* runtime addr: lock fn called at start of native handlers */
	uint64_t hud_list;              /* runtime addr: HUD/UI object list pointer */

	/* ---- Entity, ped and vehicle access --------------------------- */
	uint64_t wardrobe_item_lookup;
	uint64_t vehicle_data_lookup;
	uint64_t entity_from_handle;
	uint64_t handle_from_entity;
	uint64_t entity_delete;
	uint64_t vehicle_seats;
	uint64_t vehicle_layout;
	uint64_t ped_create;
	uint64_t request_valid;
	uint64_t vehicle_create_request;

	/* ---- Vehicle item vtables & toast vtables --------------------- */
	uint64_t vehicle_paint_ref_b;
	uint64_t vehicle_paint_ref_a;
	uint64_t vehicle_item_vtable;
	uint64_t vehicle_paint_vtable;
	uint64_t vehicle_component_vtable;
	uint64_t vehicle_preset_vtable;
	uint64_t toast_vtable_a;
	uint64_t toast_vtable_b;

	/* ---- HUD, blips and notification objects ---------------------- */
	uint64_t hud_ready;
	uint64_t waypoint_blip;
	uint64_t objective_handle;
	uint64_t hud_object;
	uint64_t entity_states;
	uint64_t appearance_slots;
	uint64_t appearance_count;
	uint64_t appearance_items;
	uint64_t outfit_table;

	uint64_t sound_bank;
	uint64_t water_grid;
	uint64_t objective_manager;
	uint64_t draw_buffer_0;
	uint64_t draw_count_0;
	uint64_t draw_buffer_1;
	uint64_t draw_count_1;
	uint64_t esp_anchor_buffer;
	uint64_t esp_anchor_count;

	/* ---- Vehicle, paint and wardrobe registries ------------------- */
	uint64_t vehicle_component_registry;
	uint64_t vehicle_paint_registry;
	uint64_t vehicle_item_registry;
	uint64_t sound_manager;

	/* ---- Weather, water and clock --------------------------------- */
	uint64_t weather_count;
	uint64_t weather_cloud_table;
	uint64_t weather_rows;
	uint64_t weather_slot_current;
	uint64_t weather_slot_next;
	uint64_t weather_slot_extra;
	uint64_t weather_param_index;
	uint64_t weather_param_count;

	uint64_t vehicle_pool;
	uint64_t flood_height;
	uint64_t camera_frame_base;
	uint64_t local_ped_pointer;
	uint64_t clock_hour;
	uint64_t clock_minute;
	uint64_t clock_second;
	uint64_t vehicle_preset_registry;
	uint64_t vehicle_label_registry;
	uint64_t ped_pool;
	uint64_t wardrobe_registry;
	uint64_t wardrobe_records;
	uint64_t wardrobe_bucket_count;
	uint64_t wardrobe_buckets;
	uint64_t wardrobe_category_records;
	uint64_t wardrobe_category_count;
	uint64_t model_registry_count;
	uint64_t model_registry_buckets;
	uint64_t resource_base;
	uint64_t frame_buffer_index;
	uint64_t blip_pool;
	uint64_t txd_pool_data;
	uint64_t txd_pool_stride;
	uint64_t txd_pool_count;
	uint64_t txd_pool_occupied;
	uint64_t txd_pool_entries;

	/* ---- Game functions (non-native) ------------------------------ */
	uint64_t ui_get_member;
	uint64_t ui_set_member;
	uint64_t ui_create_object;
	uint64_t ui_invoke_method;
	uint64_t ui_find_object;

	uint64_t ped_request_release;
	uint64_t appearance_start;
	uint64_t play_sound;
	uint64_t ped_init;
	uint64_t appearance_create;
	uint64_t appearance_release;
	uint64_t objective_text;
	uint64_t label_lookup;
	uint64_t central_message;
	uint64_t notification_banner;
	uint64_t help_text;
	uint64_t timed_help;
	uint64_t ticker_text;
	uint64_t toast;
	uint64_t vehicle_node;
	uint64_t ground_probe;

	/* ---- No clothing (VI-Patch "No clothing" v1.1) ---------------- */
	uint64_t script_lock;
	uint64_t lock;
	uint64_t unlock;
	uint64_t pad_state;
	uint64_t asset_lookup;
	uint64_t asset_request;
	uint64_t appearance_lock;
	uint64_t appearance_slot_count;
	uint64_t appearance_alloc;
	uint64_t appearance_fill;
	uint64_t appearance_set_item;
	uint64_t appearance_free;
	uint64_t appearance_apply;
	uint64_t request_busy;
	uint64_t appearance_cb_ped;
	uint64_t appearance_cb_copy8;
	uint64_t appearance_cb_noop;
	uint64_t appearance_cb_commit;
	uint64_t appearance_cb_copy4;
	uint64_t hash_lookup;
	uint64_t mandy_outfit;

	/* ---- Direct native handlers (58) ------------------------------ */
	uint64_t nat_0x61E3F9C208A4F29D;
	uint64_t nat_GET_VEHICLE_PED_IS_IN;
	uint64_t nat_SET_CLOCK_TIME;
	uint64_t nat_GET_ENTITY_COORDS;
	uint64_t nat_SET_ENTITY_INVINCIBLE;
	uint64_t nat_0xEC63BA54940423B9;
	uint64_t nat_0xA3DF0FC3F6E71CA9;
	uint64_t nat_0x9F47B86CD5A28148;
	uint64_t nat_0xC55C0C33D58CEC75;
	uint64_t nat_0x29CB6E04F1C0B50D;
	uint64_t nat_0xDF6B189FEBC2F881;
	uint64_t nat_0x3AB3C0C80248B363;
	uint64_t nat_0x33E80177B03DA5B6;
	uint64_t nat_0xFCB8DFE9665755DB;
	uint64_t nat_0x8D7FC24751107432;
	uint64_t nat_0xF3C87E2F9F2FF6B1;
	uint64_t nat_0x702229C7017811F7;
	uint64_t nat_0x015459341C6A1F83;
	uint64_t nat_0xB50C7619AE6B8700;
	uint64_t nat_0x720E1FEEB8C2F549;
	uint64_t nat_0x01F6A4A5A6E8B0E5;
	uint64_t nat_0xECE1B51627A201A3;
	uint64_t nat_0x2BA240376BEA9F2D;
	uint64_t nat_0xA3B96F8F322C9361;
	uint64_t nat_0x4097FE9742C2CC15;
	uint64_t nat_0x11D6124E121B891A;
	uint64_t nat_0x066C9A3A33F10EBF;
	uint64_t nat_SET_PED_CONFIG_FLAG;
	uint64_t nat_PLAYER_PED_ID;
	uint64_t nat_0xDA47D31E9BE29968;
	uint64_t nat_CHANGE_PLAYER_PED;
	uint64_t nat_0xAEF704E212175383;
	uint64_t nat_0x5CE1AA79C886F927;
	uint64_t nat_0x1B6C104179335083;
	uint64_t nat_0x622A2E49ED7C4747;
	uint64_t nat_0xAF2E76B07C5728E9;
	uint64_t nat_0x99BABF1DDA091077;
	uint64_t nat_0xF848F103C6D37271;
	uint64_t nat_REQUEST_MODEL;
	uint64_t nat_IS_MODEL_A_PED;
	uint64_t nat_0xD742B065B5269106;
	uint64_t nat_0x34DBCCABDC3002B3;
	uint64_t nat_0x0AEFBBF666EBA88C;
	uint64_t nat_0xDBAB40D05DCF1C47;
	uint64_t nat_0x4B9BA7B224E42F80;
	uint64_t nat_0xD462AAF772414BFB;
	uint64_t nat_0xD884BE07200F2BE8;
	uint64_t nat_0x2138E9FF1666FAAD;
	uint64_t nat_0xE1CEBD1DD4CBAE05;
	uint64_t nat_0x64F3F1110638A77E;
	uint64_t nat_0xF8D9720AB9633C40;
	uint64_t nat_0x116EA2F58A73CB9F;
	uint64_t nat_0x4696A1E656B0C1F5;
	uint64_t nat_0xBAF45734DD937C4E;
	uint64_t nat_0xCAEF901A142F5B16;
	uint64_t nat_0xFE1F80AD8D9CCCDA;
	uint64_t nat_0x6641A3E95C5A9BCF;

	/* ---- Visual patch RVAs (relative to game_base) ---------------- */
	uint32_t visual_offsets[VICE_VISUAL_SITE_COUNT];
	uint32_t visual_pad;
} GameOffsets;

/* Rebase all runtime-address fields in `o` by `delta = actual_base - o->game_base`.
 * RVA fields (`pad_callback_slot_rva`, `visual_offsets[]`) are left unchanged. */
static inline void game_offsets_rebase(GameOffsets* o, uint64_t actual_base)
{
	if (!o || actual_base == o->game_base) return;
	int64_t delta = (int64_t)(actual_base - o->game_base);
	uint64_t* first = &o->onacquire_slot;
	uint64_t* end = (uint64_t*)&o->visual_offsets[0];
	for (uint64_t* p = first; p < end; ++p) {
		if (*p) *p = (uint64_t)((int64_t)*p + delta);
	}
	o->game_base = actual_base;
}

/* Default verified profile: GTA VI PPSA38500 01.002.001 (eboot base 0x400000). */
#define VICE_OFFSETS_PPSA38500_01002001                                                                                \
	{                                                                                                              \
		.magic = VICE_OFFSETS_MAGIC,                                                                               \
		.version = VICE_OFFSETS_VERSION,                                                                           \
		.flags = 0,                                                                                                \
		.game_base = UINT64_C(0x00400000),                                                                         \
		.profile_name = "PPSA38500 01.002.001",                                                                    \
		.pad_callback_slot_rva = UINT64_C(0x0a3ea780),                                                             \
		.onacquire_slot = UINT64_C(0x0a6caff0),                                                                    \
		.onacquire_orig = UINT64_C(0x01b53b30),                                                                    \
		.native_lock = UINT64_C(0x00401050),                                                                       \
		.hud_list = UINT64_C(0x0eb6f4d0),                                                                          \
		.wardrobe_item_lookup = UINT64_C(0x0082deb0),                                                              \
		.vehicle_data_lookup = UINT64_C(0x00a9cb50),                                                               \
		.entity_from_handle = UINT64_C(0x00accc70),                                                                \
		.handle_from_entity = UINT64_C(0x00c962f0),                                                                \
		.entity_delete = UINT64_C(0x02cca6b0),                                                                     \
		.vehicle_seats = UINT64_C(0x004029d0),                                                                     \
		.vehicle_layout = UINT64_C(0x00422430),                                                                    \
		.ped_create = UINT64_C(0x057a8970),                                                                        \
		.request_valid = UINT64_C(0x060383b0),                                                                     \
		.vehicle_create_request = UINT64_C(0x071dd370),                                                            \
		.vehicle_paint_ref_b = UINT64_C(0x0a5141b8),                                                               \
		.vehicle_paint_ref_a = UINT64_C(0x0a514238),                                                               \
		.vehicle_item_vtable = UINT64_C(0x0a515b30),                                                               \
		.vehicle_paint_vtable = UINT64_C(0x0a515be0),                                                              \
		.vehicle_component_vtable = UINT64_C(0x0a516330),                                                          \
		.vehicle_preset_vtable = UINT64_C(0x0a5167a0),                                                             \
		.toast_vtable_a = UINT64_C(0x0a4fb3d0),                                                                    \
		.toast_vtable_b = UINT64_C(0x0a4e36d0),                                                                    \
		.hud_ready = UINT64_C(0x0b3a9500),                                                                         \
		.waypoint_blip = UINT64_C(0x0b392958),                                                                     \
		.objective_handle = UINT64_C(0x0b393110),                                                                  \
		.hud_object = UINT64_C(0x0b3b1b18),                                                                        \
		.entity_states = UINT64_C(0x0b4f6398),                                                                     \
		.appearance_slots = UINT64_C(0x0b506570),                                                                  \
		.appearance_count = UINT64_C(0x0b5065bc),                                                                  \
		.appearance_items = UINT64_C(0x0b5065c0),                                                                  \
		.outfit_table = UINT64_C(0x0b50c730),                                                                      \
		.sound_bank = UINT64_C(0x0c39b8368),                                                                       \
		.water_grid = UINT64_C(0x0c54ef98),                                                                        \
		.objective_manager = UINT64_C(0x0c71fce0),                                                                 \
		.draw_buffer_0 = UINT64_C(0x0c742ee0),                                                                     \
		.draw_count_0 = UINT64_C(0x0c74abe0),                                                                      \
		.draw_buffer_1 = UINT64_C(0x0c74abe8),                                                                     \
		.draw_count_1 = UINT64_C(0x0c7528e8),                                                                      \
		.esp_anchor_buffer = UINT64_C(0x0c7528f0),                                                                 \
		.esp_anchor_count = UINT64_C(0x0c752cf0),                                                                  \
		.vehicle_component_registry = UINT64_C(0x0d065208),                                                        \
		.vehicle_paint_registry = UINT64_C(0x0d065210),                                                            \
		.vehicle_item_registry = UINT64_C(0x0d065280),                                                             \
		.sound_manager = UINT64_C(0x0d12ad40),                                                                     \
		.weather_count = UINT64_C(0x0db96a00),                                                                     \
		.weather_cloud_table = UINT64_C(0x0db96a18),                                                               \
		.weather_rows = UINT64_C(0x0db96a38),                                                                      \
		.weather_slot_current = UINT64_C(0x0db96d10),                                                              \
		.weather_slot_next = UINT64_C(0x0db96d14),                                                                 \
		.weather_slot_extra = UINT64_C(0x0db96d4c),                                                                \
		.weather_param_index = UINT64_C(0x0db97188),                                                               \
		.weather_param_count = UINT64_C(0x0db97190),                                                               \
		.vehicle_pool = UINT64_C(0x0dc27180),                                                                      \
		.flood_height = UINT64_C(0x0e08b864),                                                                      \
		.camera_frame_base = UINT64_C(0x0e0c83d0),                                                                 \
		.local_ped_pointer = UINT64_C(0x0e0dbcb0),                                                                 \
		.clock_hour = UINT64_C(0x0e0ec6e0),                                                                        \
		.clock_minute = UINT64_C(0x0e0ec6e4),                                                                      \
		.clock_second = UINT64_C(0x0e0ec6e8),                                                                      \
		.vehicle_preset_registry = UINT64_C(0x0e0ecdd8),                                                           \
		.vehicle_label_registry = UINT64_C(0x0e0edb10),                                                            \
		.ped_pool = UINT64_C(0x0e0ece80),                                                                          \
		.wardrobe_registry = UINT64_C(0x0e95fb08),                                                                 \
		.wardrobe_records = UINT64_C(0x0e95fb18),                                                                  \
		.wardrobe_bucket_count = UINT64_C(0x0e95fb20),                                                             \
		.wardrobe_buckets = UINT64_C(0x0e95fb28),                                                                  \
		.wardrobe_category_records = UINT64_C(0x0e95fc38),                                                         \
		.wardrobe_category_count = UINT64_C(0x0e95fc40),                                                           \
		.model_registry_count = UINT64_C(0x0e961804),                                                              \
		.model_registry_buckets = UINT64_C(0x0e961808),                                                            \
		.resource_base = UINT64_C(0x0ea7dac0),                                                                     \
		.frame_buffer_index = UINT64_C(0x0eab6fe8),                                                                \
		.blip_pool = UINT64_C(0x0eb69488),                                                                         \
		.txd_pool_data = UINT64_C(0x0eb923e8),                                                                     \
		.txd_pool_stride = UINT64_C(0x0eb923f0),                                                                   \
		.txd_pool_count = UINT64_C(0x0eb923f4),                                                                    \
		.txd_pool_occupied = UINT64_C(0x0eb92408),                                                                 \
		.txd_pool_entries = UINT64_C(0x0eb92428),                                                                  \
		.ui_get_member = UINT64_C(0x02149810),                                                                     \
		.ui_set_member = UINT64_C(0x0214c170),                                                                     \
		.ui_create_object = UINT64_C(0x0214f9b0),                                                                  \
		.ui_invoke_method = UINT64_C(0x021516d0),                                                                  \
		.ui_find_object = UINT64_C(0x091df110),                                                                    \
		.ped_request_release = UINT64_C(0x01c32910),                                                               \
		.appearance_start = UINT64_C(0x01d07e80),                                                                  \
		.play_sound = UINT64_C(0x02312970),                                                                        \
		.ped_init = UINT64_C(0x023cd9a0),                                                                          \
		.appearance_create = UINT64_C(0x02ec0430),                                                                 \
		.appearance_release = UINT64_C(0x02eee7d0),                                                                \
		.objective_text = UINT64_C(0x0367a5c0),                                                                    \
		.label_lookup = UINT64_C(0x03d1dc90),                                                                      \
		.central_message = UINT64_C(0x05711c60),                                                                   \
		.notification_banner = UINT64_C(0x05711eb0),                                                               \
		.help_text = UINT64_C(0x05712040),                                                                         \
		.timed_help = UINT64_C(0x05712480),                                                                        \
		.ticker_text = UINT64_C(0x05712b80),                                                                       \
		.toast = UINT64_C(0x05712bc0),                                                                             \
		.vehicle_node = UINT64_C(0x070dc760),                                                                      \
		.ground_probe = UINT64_C(0x071739e0),                                                                      \
		.script_lock = UINT64_C(0x0eab6f10),                                                                       \
		.lock = UINT64_C(0x00401050),                                                                              \
		.unlock = UINT64_C(0x00401000),                                                                            \
		.pad_state = UINT64_C(0x0e463630),                                                                         \
		.asset_lookup = UINT64_C(0x031509d0),                                                                      \
		.asset_request = UINT64_C(0x01d08520),                                                                     \
		.appearance_lock = UINT64_C(0x0b4f8b50),                                                                   \
		.appearance_slot_count = UINT64_C(0x0b50656c),                                                             \
		.appearance_alloc = UINT64_C(0x02da9870),                                                                  \
		.appearance_fill = UINT64_C(0x02dac4b0),                                                                   \
		.appearance_set_item = UINT64_C(0x060349e0),                                                               \
		.appearance_free = UINT64_C(0x02dabd90),                                                                   \
		.appearance_apply = UINT64_C(0x06048470),                                                                  \
		.request_busy = UINT64_C(0x03b764f0),                                                                      \
		.appearance_cb_ped = UINT64_C(0x080b09d0),                                                                 \
		.appearance_cb_copy8 = UINT64_C(0x049ec6e0),                                                               \
		.appearance_cb_noop = UINT64_C(0x004012d0),                                                                \
		.appearance_cb_commit = UINT64_C(0x080af3b0),                                                              \
		.appearance_cb_copy4 = UINT64_C(0x00896e40),                                                               \
		.hash_lookup = UINT64_C(0x03c0a220),                                                                       \
		.mandy_outfit = UINT64_C(0x0e95fb70),                                                                      \
		.nat_0x61E3F9C208A4F29D = UINT64_C(0x06eed140),                                                            \
		.nat_GET_VEHICLE_PED_IS_IN = UINT64_C(0x06eeeb50),                                                         \
		.nat_SET_CLOCK_TIME = UINT64_C(0x06f144d0),                                                                \
		.nat_GET_ENTITY_COORDS = UINT64_C(0x06f5d2e0),                                                             \
		.nat_SET_ENTITY_INVINCIBLE = UINT64_C(0x06f63a70),                                                         \
		.nat_0xEC63BA54940423B9 = UINT64_C(0x06f73ed0),                                                            \
		.nat_0xA3DF0FC3F6E71CA9 = UINT64_C(0x06f753e0),                                                            \
		.nat_0x9F47B86CD5A28148 = UINT64_C(0x06f7f5f0),                                                            \
		.nat_0xC55C0C33D58CEC75 = UINT64_C(0x06f7f960),                                                            \
		.nat_0x29CB6E04F1C0B50D = UINT64_C(0x06f84040),                                                            \
		.nat_0xDF6B189FEBC2F881 = UINT64_C(0x06f87970),                                                            \
		.nat_0x3AB3C0C80248B363 = UINT64_C(0x06f88150),                                                            \
		.nat_0x33E80177B03DA5B6 = UINT64_C(0x06facbf0),                                                            \
		.nat_0xFCB8DFE9665755DB = UINT64_C(0x06fadd30),                                                            \
		.nat_0x8D7FC24751107432 = UINT64_C(0x06faeea0),                                                            \
		.nat_0xF3C87E2F9F2FF6B1 = UINT64_C(0x06faefa0),                                                            \
		.nat_0x702229C7017811F7 = UINT64_C(0x06faf1d0),                                                            \
		.nat_0x015459341C6A1F83 = UINT64_C(0x06fb1940),                                                            \
		.nat_0xB50C7619AE6B8700 = UINT64_C(0x06fb2990),                                                            \
		.nat_0x720E1FEEB8C2F549 = UINT64_C(0x06fc45c0),                                                            \
		.nat_0x01F6A4A5A6E8B0E5 = UINT64_C(0x06fc52e0),                                                            \
		.nat_0xECE1B51627A201A3 = UINT64_C(0x06fcc050),                                                            \
		.nat_0x2BA240376BEA9F2D = UINT64_C(0x06fd76d0),                                                            \
		.nat_0xA3B96F8F322C9361 = UINT64_C(0x06fd8050),                                                            \
		.nat_0x4097FE9742C2CC15 = UINT64_C(0x06fd81e0),                                                            \
		.nat_0x11D6124E121B891A = UINT64_C(0x07031c70),                                                            \
		.nat_0x066C9A3A33F10EBF = UINT64_C(0x07033b20),                                                            \
		.nat_SET_PED_CONFIG_FLAG = UINT64_C(0x0703ee80),                                                           \
		.nat_PLAYER_PED_ID = UINT64_C(0x0707c1d0),                                                                 \
		.nat_0xDA47D31E9BE29968 = UINT64_C(0x0707c390),                                                            \
		.nat_CHANGE_PLAYER_PED = UINT64_C(0x0707c7a0),                                                             \
		.nat_0xAEF704E212175383 = UINT64_C(0x070cf0a0),                                                            \
		.nat_0x5CE1AA79C886F927 = UINT64_C(0x070d06f0),                                                            \
		.nat_0x1B6C104179335083 = UINT64_C(0x070d0b30),                                                            \
		.nat_0x622A2E49ED7C4747 = UINT64_C(0x070d0cd0),                                                            \
		.nat_0xAF2E76B07C5728E9 = UINT64_C(0x070d1280),                                                            \
		.nat_0x99BABF1DDA091077 = UINT64_C(0x070d1af0),                                                            \
		.nat_0xF848F103C6D37271 = UINT64_C(0x070d1c90),                                                            \
		.nat_REQUEST_MODEL = UINT64_C(0x070d1e10),                                                                 \
		.nat_IS_MODEL_A_PED = UINT64_C(0x070d2250),                                                                \
		.nat_0xD742B065B5269106 = UINT64_C(0x070d6590),                                                            \
		.nat_0x34DBCCABDC3002B3 = UINT64_C(0x070dc760),                                                            \
		.nat_0x0AEFBBF666EBA88C = UINT64_C(0x071104a0),                                                            \
		.nat_0xDBAB40D05DCF1C47 = UINT64_C(0x07110690),                                                            \
		.nat_0x4B9BA7B224E42F80 = UINT64_C(0x071193b0),                                                            \
		.nat_0xD462AAF772414BFB = UINT64_C(0x07152620),                                                            \
		.nat_0xD884BE07200F2BE8 = UINT64_C(0x07162180),                                                            \
		.nat_0x2138E9FF1666FAAD = UINT64_C(0x07162260),                                                            \
		.nat_0xE1CEBD1DD4CBAE05 = UINT64_C(0x071739e0),                                                            \
		.nat_0x64F3F1110638A77E = UINT64_C(0x07191510),                                                            \
		.nat_0xF8D9720AB9633C40 = UINT64_C(0x07193a60),                                                            \
		.nat_0x116EA2F58A73CB9F = UINT64_C(0x0719e2b0),                                                            \
		.nat_0x4696A1E656B0C1F5 = UINT64_C(0x0719f040),                                                            \
		.nat_0xBAF45734DD937C4E = UINT64_C(0x071a0790),                                                            \
		.nat_0xCAEF901A142F5B16 = UINT64_C(0x071aa5b0),                                                            \
		.nat_0xFE1F80AD8D9CCCDA = UINT64_C(0x071b2690),                                                            \
		.nat_0x6641A3E95C5A9BCF = UINT64_C(0x071b2df0),                                                            \
		.visual_offsets = {                                                                                        \
		    0x00a722afu, 0x00a724cdu, 0x064b7466u, 0x064b7481u, 0x064b748fu, 0x064b754bu,                          \
		    0x064b7559u, 0x040252bbu, 0x00a727e9u, 0x00a72ff4u, 0x00a7300eu,                                       \
		},                                                                                                         \
		.visual_pad = 0,                                                                                           \
	}

#endif
