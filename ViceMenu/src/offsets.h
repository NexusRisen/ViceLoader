#ifndef VICE_OFFSETS_H
#define VICE_OFFSETS_H

/*
 * Game addresses used by Vice Custom Mod (ViceMenu).
 *
 * Every game address resolves at run time through `g_offs` (populated by ViceLoader
 * from the matched region/version profile or dynamic scanner before hooks are installed).
 * Data constants (hashes, struct strides) and fixed UI control-page slots remain constants.
 */

#include <stdint.h>

#include "game_offsets.h"
#include "natives.h"

extern GameOffsets g_offs;

/* ---- entity, ped and vehicle access ------------------------------- */

#define GAME_WARDROBE_ITEM_LOOKUP (g_offs.wardrobe_item_lookup)
#define GAME_VEHICLE_DATA_LOOKUP (g_offs.vehicle_data_lookup)
#define GAME_ENTITY_FROM_HANDLE (g_offs.entity_from_handle)
#define GAME_HANDLE_FROM_ENTITY (g_offs.handle_from_entity)
#define GAME_ENTITY_DELETE (g_offs.entity_delete)
#define GAME_VEHICLE_SEATS (g_offs.vehicle_seats)
#define GAME_VEHICLE_LAYOUT (g_offs.vehicle_layout)
#define GAME_PED_CREATE (g_offs.ped_create)
#define GAME_REQUEST_VALID (g_offs.request_valid)
#define GAME_VEHICLE_CREATE_REQUEST (g_offs.vehicle_create_request)

/* ---- vehicle item registries & toast vtables ---------------------- */

#define GAME_PAD_CALLBACK_SLOT (g_offs.pad_callback_slot_rva) /* RVA added to game_base */
#define GAME_VEHICLE_PAINT_REF_B (g_offs.vehicle_paint_ref_b)
#define GAME_VEHICLE_PAINT_REF_A (g_offs.vehicle_paint_ref_a)
#define GAME_VEHICLE_ITEM_VTABLE (g_offs.vehicle_item_vtable)
#define GAME_VEHICLE_PAINT_VTABLE (g_offs.vehicle_paint_vtable)
#define GAME_VEHICLE_COMPONENT_VTABLE (g_offs.vehicle_component_vtable)
#define GAME_VEHICLE_PRESET_VTABLE (g_offs.vehicle_preset_vtable)
#define GAME_TOAST_VTABLE_A (g_offs.toast_vtable_a)
#define GAME_TOAST_VTABLE_B (g_offs.toast_vtable_b)

/* ---- HUD, blips and notification objects -------------------------- */

#define GAME_HUD_READY (g_offs.hud_ready)
#define GAME_WAYPOINT_BLIP (g_offs.waypoint_blip)
#define GAME_OBJECTIVE_HANDLE (g_offs.objective_handle)
#define GAME_HUD_OBJECT (g_offs.hud_object)
#define GAME_ENTITY_STATES (g_offs.entity_states)
#define GAME_APPEARANCE_SLOTS (g_offs.appearance_slots)
#define GAME_APPEARANCE_COUNT (g_offs.appearance_count)
#define GAME_APPEARANCE_ITEMS (g_offs.appearance_items)
#define GAME_OUTFIT_TABLE (g_offs.outfit_table)

#define GAME_SOUND_BANK (g_offs.sound_bank)
#define GAME_WATER_GRID (g_offs.water_grid)
#define GAME_OBJECTIVE_MANAGER (g_offs.objective_manager)
#define GAME_DRAW_BUFFER_0 (g_offs.draw_buffer_0)
#define GAME_DRAW_COUNT_0 (g_offs.draw_count_0)
#define GAME_DRAW_BUFFER_1 (g_offs.draw_buffer_1)
#define GAME_DRAW_COUNT_1 (g_offs.draw_count_1)
#define GAME_ESP_ANCHOR_BUFFER (g_offs.esp_anchor_buffer)
#define GAME_ESP_ANCHOR_COUNT (g_offs.esp_anchor_count)

/* ---- vehicle, paint and wardrobe registries ----------------------- */

#define GAME_VEHICLE_COMPONENT_REGISTRY (g_offs.vehicle_component_registry)
#define GAME_VEHICLE_PAINT_REGISTRY (g_offs.vehicle_paint_registry)
#define GAME_VEHICLE_ITEM_REGISTRY (g_offs.vehicle_item_registry)
#define GAME_SOUND_MANAGER (g_offs.sound_manager)

/* ---- weather, water and clock ------------------------------------- */

#define GAME_WEATHER_COUNT (g_offs.weather_count)
#define GAME_WEATHER_CLOUD_TABLE (g_offs.weather_cloud_table)
#define GAME_WEATHER_ROWS (g_offs.weather_rows)
#define GAME_WEATHER_SLOT_CURRENT (g_offs.weather_slot_current)
#define GAME_WEATHER_SLOT_NEXT (g_offs.weather_slot_next)
#define GAME_WEATHER_SLOT_EXTRA (g_offs.weather_slot_extra)
#define GAME_WEATHER_PARAM_INDEX (g_offs.weather_param_index)
#define GAME_WEATHER_PARAM_COUNT (g_offs.weather_param_count)

#define GAME_VEHICLE_POOL (g_offs.vehicle_pool)
#define GAME_FLOOD_HEIGHT (g_offs.flood_height)
#define GAME_CAMERA_FRAME_BASE (g_offs.camera_frame_base)
#define GAME_LOCAL_PED_POINTER (g_offs.local_ped_pointer)
#define GAME_CLOCK_HOUR (g_offs.clock_hour)
#define GAME_CLOCK_MINUTE (g_offs.clock_minute)
#define GAME_CLOCK_SECOND (g_offs.clock_second)
#define GAME_VEHICLE_PRESET_REGISTRY (g_offs.vehicle_preset_registry)
#define GAME_VEHICLE_LABEL_REGISTRY (g_offs.vehicle_label_registry)
#define GAME_PED_POOL (g_offs.ped_pool)
#define GAME_WARDROBE_REGISTRY (g_offs.wardrobe_registry)
#define GAME_WARDROBE_RECORDS (g_offs.wardrobe_records)
#define GAME_WARDROBE_BUCKET_COUNT (g_offs.wardrobe_bucket_count)
#define GAME_WARDROBE_BUCKETS (g_offs.wardrobe_buckets)
#define GAME_WARDROBE_CATEGORY_RECORDS (g_offs.wardrobe_category_records)
#define GAME_WARDROBE_CATEGORY_COUNT (g_offs.wardrobe_category_count)
#define GAME_MODEL_REGISTRY_COUNT (g_offs.model_registry_count)
#define GAME_MODEL_REGISTRY_BUCKETS (g_offs.model_registry_buckets)
#define GAME_RESOURCE_BASE (g_offs.resource_base)
#define GAME_FRAME_BUFFER_INDEX (g_offs.frame_buffer_index)
#define GAME_BLIP_POOL (g_offs.blip_pool)
#define GAME_TXD_POOL_DATA (g_offs.txd_pool_data)
#define GAME_TXD_POOL_STRIDE (g_offs.txd_pool_stride)
#define GAME_TXD_POOL_COUNT (g_offs.txd_pool_count)
#define GAME_TXD_POOL_OCCUPIED (g_offs.txd_pool_occupied)
#define GAME_TXD_POOL_ENTRIES (g_offs.txd_pool_entries)
#define GAME_HUMAN_MODEL_TYPE UINT64_C(0xf6a70676)

/* ---- game functions (non-native) ---------------------------------- */

#define GAME_UI_GET_MEMBER (g_offs.ui_get_member)
#define GAME_UI_SET_MEMBER (g_offs.ui_set_member)
#define GAME_UI_CREATE_OBJECT (g_offs.ui_create_object)
#define GAME_UI_INVOKE_METHOD (g_offs.ui_invoke_method)
#define GAME_UI_FIND_OBJECT (g_offs.ui_find_object)

#define GAME_PED_REQUEST_RELEASE (g_offs.ped_request_release)
#define GAME_APPEARANCE_START (g_offs.appearance_start)
#define GAME_PLAY_SOUND (g_offs.play_sound)
#define GAME_PED_INIT (g_offs.ped_init)
#define GAME_APPEARANCE_CREATE (g_offs.appearance_create)
#define GAME_APPEARANCE_RELEASE (g_offs.appearance_release)
#define GAME_OBJECTIVE_TEXT (g_offs.objective_text)
#define GAME_LABEL_LOOKUP (g_offs.label_lookup)
#define GAME_CENTRAL_MESSAGE (g_offs.central_message)
#define GAME_NOTIFICATION_BANNER (g_offs.notification_banner)
#define GAME_HELP_TEXT (g_offs.help_text)
#define GAME_TIMED_HELP (g_offs.timed_help)
#define GAME_TICKER_TEXT (g_offs.ticker_text)
#define GAME_TOAST (g_offs.toast)
#define GAME_VEHICLE_NODE (g_offs.vehicle_node)
#define GAME_GROUND_PROBE (g_offs.ground_probe)

/* Native handlers aliased to their use in the menu. */
#define GAME_SCENE_READY NATIVE_0x2BA240376BEA9F2D
#define GAME_SCENE_START NATIVE_0xA3B96F8F322C9361
#define GAME_SCENE_LOAD NATIVE_0x4097FE9742C2CC15
#define GAME_SCENE_STOP NATIVE_0x1B6C104179335083
#define GAME_ENTITY_SET_POSITION NATIVE_0xA3DF0FC3F6E71CA9
#define GAME_VEHICLE_RESET_MOTION NATIVE_0xFE1F80AD8D9CCCDA
#define GAME_COLLISION_READY NATIVE_0xEC63BA54940423B9
#define GAME_REQUEST_STREAMING NATIVE_0xAF2E76B07C5728E9
#define GAME_BLIP_SPRITE_DRAW NATIVE_0x9F47B86CD5A28148

/* ---- menu UI control page (this menu's own state) ----------------- */

#define UI_EXT_POINTER_ADDRESS UINT64_C(0x9200000800)     /* -> 64 KiB scratch allocation */
#define UI_EXTERNAL_STATUS_ADDRESS UINT64_C(0x9200000810) /* pad hook status words */
#define UI_CONTROL_BASE UINT64_C(0x9200001000)
#define UI_GENERATION_ADDRESS UINT64_C(0x9200001008)
#define UI_ROOT_ADDRESS UINT64_C(0x9200001038)
#define UI_SCRATCH_ADDRESS UINT64_C(0x92000010a8)
#define UI_ANIM_TEXT_ADDRESS UINT64_C(0x9200001128) /* footer text object */
#define UI_TEXT_FIELDS_ADDRESS UINT64_C(0x9200001168)
#define UI_SLIDER_HIGHLIGHT_ADDRESS UINT64_C(0x92000014c8)
#define UI_SELECTED_ADDRESS UINT64_C(0x92000014f8)
#define UI_POSITION_TEXT_ADDRESS UINT64_C(0x9200001590)
#define UI_VALUE_FIELDS_ADDRESS UINT64_C(0x9200001620)
#define UI_SLIDER_BACKGROUND_ADDRESS UINT64_C(0x9200001980)
#define UI_SLIDER_BAR_ADDRESS UINT64_C(0x9200001b60)
#define UI_WIDGET_SLOTS_ADDRESS UINT64_C(0x9200001d40)
#define UI_SEPARATOR_ADDRESS UINT64_C(0x9200001e78)
#define UI_PREVIEW_HEADER_ADDRESS UINT64_C(0x9200002180)
#define UI_PREVIEW_TITLE_ADDRESS UINT64_C(0x92000021b0)
#define UI_PREVIEW_BODY_ADDRESS UINT64_C(0x92000021e0)
#define UI_PREVIEW_FOOTER_ADDRESS UINT64_C(0x9200002210)
#define UI_PREVIEW_DETAIL_ADDRESS UINT64_C(0x9200002240)
#define UI_SLIDER_FILL_ADDRESS UINT64_C(0x92000022a0)
#define UI_SLIDER_KNOB_ADDRESS UINT64_C(0x9200002480)
#define UI_SLIDER_KNOB_INNER_ADDRESS UINT64_C(0x9200002660)
#define UI_SCROLL_BAR_ADDRESS UINT64_C(0x9200002870)

/* ---- No clothing (VI-Patch "No clothing" v1.1) --------------------- */

#define GAME_SCRIPT_LOCK (g_offs.script_lock)
#define GAME_LOCK (g_offs.lock)
#define GAME_UNLOCK (g_offs.unlock)

#define GAME_PAD_STATE (g_offs.pad_state)
#define GAME_PAD_STRIDE 0x5c0u

#define GAME_ASSET_LOOKUP (g_offs.asset_lookup)
#define GAME_ASSET_REQUEST (g_offs.asset_request)

#define GAME_APPEARANCE_LOCK (g_offs.appearance_lock)
#define GAME_APPEARANCE_SLOT_COUNT (g_offs.appearance_slot_count)
#define GAME_APPEARANCE_ALLOC (g_offs.appearance_alloc)
#define GAME_APPEARANCE_FILL (g_offs.appearance_fill)
#define GAME_APPEARANCE_SET_ITEM (g_offs.appearance_set_item)
#define GAME_APPEARANCE_FREE (g_offs.appearance_free)
#define GAME_APPEARANCE_APPLY (g_offs.appearance_apply)
#define GAME_REQUEST_BUSY (g_offs.request_busy)
#define GAME_APPEARANCE_CB_PED (g_offs.appearance_cb_ped)
#define GAME_APPEARANCE_CB_COPY8 (g_offs.appearance_cb_copy8)
#define GAME_APPEARANCE_CB_NOOP (g_offs.appearance_cb_noop)
#define GAME_APPEARANCE_CB_COMMIT (g_offs.appearance_cb_commit)
#define GAME_APPEARANCE_CB_COPY4 (g_offs.appearance_cb_copy4)
#define GAME_HASH_LOOKUP (g_offs.hash_lookup)
#define GAME_MANDY_OUTFIT (g_offs.mandy_outfit)

/* ---- data constants (hashes, not addresses) ----------------------- */

#define GAME_WARDROBE_BASE_VARIANT UINT64_C(0x44e21c90) /* "base" variant hash */
#define GAME_CPED_TYPE_HASH UINT64_C(0x94821659)        /* joaat("CPed") for the ped vtable test */
#define GAME_MANDY_MODEL_HASH UINT64_C(0xd7c0cdff)      /* cs_mandy model hash */
#define GAME_MANDY_CHARACTER_ID UINT64_C(0x95460bfdb3907738) /* cs_mandy 64-bit asset name */
#define GAME_MANDY_STREAM_HASH UINT64_C(0xefe7506b)     /* appearance entry added to the stream request */
#define GAME_MANDY_OUTFIT_HASH UINT64_C(0x8241e9c0)     /* Mandy's default outfit item */
#define GAME_NC_BODY_ITEM UINT64_C(0xde172cc1)          /* body drawable used by the strip path */

/* ---- preview sprite dictionary ------------------------------------ */

#define UI_PREVIEW_BLIP_DICTIONARY UINT64_C(0x6d1cc0f2d54799bb)

#endif
