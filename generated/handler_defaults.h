/* Generated from TMX/TSX; do not edit. */

#pragma once
#include "chunk.h"
#include "map_positions.h"
namespace {
inline constexpr TilePos GENERATED_TILE_1_70_0{1, 24, 72};
inline constexpr TilePos GENERATED_TILE_1_76_0{1, 57, 51};
inline constexpr TilePos GENERATED_TILE_1_77_0{1, 56, 52};
inline constexpr TilePos GENERATED_TILE_1_78_0{1, 57, 52};
inline constexpr TilePos GENERATED_TILE_1_79_0{1, 28, 69};
inline constexpr TilePos GENERATED_TILE_1_80_0{1, 28, 71};
inline constexpr TilePos GENERATED_TILE_1_81_0{1, 14, 73};
inline constexpr TilePos GENERATED_TILE_1_82_0{1, 17, 73};
inline constexpr TilePos GENERATED_TILE_1_83_0{1, 19, 73};
inline constexpr TilePos GENERATED_TILE_1_84_0{1, 26, 73};
inline constexpr TilePos GENERATED_TILE_1_85_0{1, 8, 76};
inline constexpr TilePos GENERATED_TILE_1_86_0{1, 14, 76};
inline constexpr TilePos GENERATED_TILE_1_166_0{1, 59, 72};
inline constexpr TilePos GENERATED_TILE_1_167_0{1, 58, 73};
inline constexpr TilePos GENERATED_TILE_1_168_0{1, 59, 73};
inline constexpr TilePos GENERATED_TILE_1_170_0{1, 11, 77};
inline constexpr TilePos GENERATED_TILE_1_171_0{1, 10, 78};
inline constexpr TilePos GENERATED_TILE_1_172_0{1, 11, 78};
inline constexpr TilePos GENERATED_TILE_1_174_0{1, 102, 61};
inline constexpr TilePos GENERATED_TILE_1_175_0{1, 101, 62};
inline constexpr TilePos GENERATED_TILE_1_176_0{1, 102, 62};
}
namespace handler_impl {
struct EmptyHandler {};
template <typename T> inline constexpr bool authored_handler = false;
template <> inline constexpr bool authored_handler<void> = true;
template <TilePos POS, HandlerStage STAGE> struct Tag {};
template <TilePos POS> using Gameplay = Tag<POS, STAGE_GAMEPLAY>;
template <TilePos POS> using Tiles = Tag<POS, STAGE_TILES>;
template <TilePos POS> using Dialog = Tag<POS, STAGE_DIALOG>;
template <TilePos POS, HandlerStage STAGE>
EmptyHandler abandoned_house_mirror(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler alden_bed(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler apothecary_counter(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler archive_case(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler archive_vault_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler autobiography(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler baker_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bakery_oven(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler barn_cellar_saw(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler barn_crate_aside(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler barn_hatch(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bertram_ballad(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bertram_basket(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bertram_beast_plaque(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bertram_den(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bertram_plaque(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bertram_shore(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bertram_thread(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bess_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler black_knight_stand(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bridge_deck(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler bridge_work(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_cart(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_cart_region(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_chest(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_drawings(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_key(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_ledger(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_mitten(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_parcels(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_sack(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_shelf(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_square_sack(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_stakeout(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_tally(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_tea(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_trapdoor(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler burglar_vault(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler camp_trail(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler carriers_hall_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler cell_gate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler cell_label(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler cellar_beam(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler cellar_desk(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler cellar_mirror(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler clock_wall(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler clockmaker_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler crooked_cart(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler crystal_cave_pulse_crystal(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler crystal_cave_shockwaves(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler crystal_cave_spikes(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler crystal_cave_stone(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_camp_bootprints(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_camp_footprints(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_rail_east_north(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_rail_end_east(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_rail_end_north(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_rail_end_south(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_rail_end_west(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_scorch_north_east(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_scorch_north_west(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_scorch_south_east(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_scorch_south_west(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler decor_wheel_rut(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler dormitory_stair(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler dragon_label(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler enter_house(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler falling_gate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler final_circle(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler ford_float(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler ford_rod(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler garrick_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler gate_stone(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler gatehouse_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler granary_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler guest_bed(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler guest_pillow(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler hall_gate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler inn_bed(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler inn_counter(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler inn_mending_box(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler inn_taken_bed(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler inscription_shrine_cursed_floor(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler inscription_shrine_hidden_wall(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler inscription_shrine_ladder(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler inscription_shrine_pedestal(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler inscription_shrine_rune(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler inscription_shrine_seal(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler jory_note(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler landslide(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler laser_vault_beam(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler laser_vault_mirror(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler leave_house(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler lights_out_cave_entrance(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler lights_out_cave_plate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler lock_board(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler malrec_bars(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler march_board(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler meadow_ash(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler meadow_survey(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_cart(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_drain(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_evidence(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_exit(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_flood(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_gate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_landing(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_lights_out_plate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_mark_north_east(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_mark_north_west(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_mark_south_east(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_mark_south_west(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_points(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_pulse(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_spill(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_stone(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_timber(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_torch(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_trail(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mine_warning(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mirror_room_beam(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mirror_room_mirror(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler mirror_room_plate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler moon_pennant(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler moon_road(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler moon_road_north(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler nessa_call(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler oak_cut(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler open_chest(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler osbert_bars(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler pettifer_bars(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler press_plate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler private_drawing(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler quarry_brake(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler quarry_hoist(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler quarry_runoff(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rat_hall(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rat_table(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rat_wreck(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler read_town_notice(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler ritual_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_agnes_room(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_basket(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_board(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_bridge_figure(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_door_wreck(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_field(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_fold_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_fold_poster(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_green(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_hall_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_hall_figure(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_loom(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_portcullis(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_river_note(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_stool(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_supper(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler rose_way_out(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler royal_chest(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler royal_plaque(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler runic_cave_board(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler runic_cave_reset(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler runner(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler seal_crystal(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler seal_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler seal_exit(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler shop_counter(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler show_message(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler show_state(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler soles_board(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler stone_rest(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler stonehaven_inn_bed(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler stonehaven_inn_counter(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler stonehaven_inn_taken_bed(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler sunken_beam(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler sunken_blocks(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler sunken_key_gate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler sunken_mirror(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler sunken_plate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler sunken_sliders(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler sunken_web_arch(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler take_find(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler take_passage(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler turn_idol(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler undercroft_case(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler undercroft_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler undercroft_spikes(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler venlor_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler venlor_notice(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler watch_log(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler watchtower_cot(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler weaver_door(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler workshop_counter(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_abandoned_house_mirror() {
    return authored_handler<decltype(abandoned_house_mirror(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_abandoned_house_mirror() {
    abandoned_house_mirror(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_alden_bed() {
    return authored_handler<decltype(alden_bed(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_alden_bed() {
    alden_bed(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_apothecary_counter() {
    return authored_handler<decltype(apothecary_counter(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_apothecary_counter() {
    apothecary_counter(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_archive_case() {
    return authored_handler<decltype(archive_case(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_archive_case() {
    archive_case(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_archive_vault_door() {
    return authored_handler<decltype(archive_vault_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_archive_vault_door() {
    archive_vault_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_autobiography() {
    return authored_handler<decltype(autobiography(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_autobiography() {
    autobiography(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_baker_door() {
    return authored_handler<decltype(baker_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_baker_door() {
    baker_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bakery_oven() {
    return authored_handler<decltype(bakery_oven(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bakery_oven() {
    bakery_oven(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_barn_cellar_saw() {
    return authored_handler<decltype(barn_cellar_saw(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_barn_cellar_saw() {
    barn_cellar_saw(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_barn_crate_aside() {
    return authored_handler<decltype(barn_crate_aside(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_barn_crate_aside() {
    barn_crate_aside(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_barn_hatch() {
    return authored_handler<decltype(barn_hatch(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_barn_hatch() {
    barn_hatch(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bertram_ballad() {
    return authored_handler<decltype(bertram_ballad(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bertram_ballad() {
    bertram_ballad(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bertram_basket() {
    return authored_handler<decltype(bertram_basket(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bertram_basket() {
    bertram_basket(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bertram_beast_plaque() {
    return authored_handler<decltype(bertram_beast_plaque(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bertram_beast_plaque() {
    bertram_beast_plaque(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bertram_den() {
    return authored_handler<decltype(bertram_den(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bertram_den() {
    bertram_den(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bertram_plaque() {
    return authored_handler<decltype(bertram_plaque(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bertram_plaque() {
    bertram_plaque(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bertram_shore() {
    return authored_handler<decltype(bertram_shore(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bertram_shore() {
    bertram_shore(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bertram_thread() {
    return authored_handler<decltype(bertram_thread(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bertram_thread() {
    bertram_thread(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bess_door() {
    return authored_handler<decltype(bess_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bess_door() {
    bess_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_black_knight_stand() {
    return authored_handler<decltype(black_knight_stand(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_black_knight_stand() {
    black_knight_stand(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bridge_deck() {
    return authored_handler<decltype(bridge_deck(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bridge_deck() {
    bridge_deck(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_bridge_work() {
    return authored_handler<decltype(bridge_work(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_bridge_work() {
    bridge_work(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_cart() {
    return authored_handler<decltype(burglar_cart(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_cart() {
    burglar_cart(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_cart_region() {
    return authored_handler<decltype(burglar_cart_region(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_cart_region() {
    burglar_cart_region(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_chest() {
    return authored_handler<decltype(burglar_chest(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_chest() {
    burglar_chest(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_door() {
    return authored_handler<decltype(burglar_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_door() {
    burglar_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_drawings() {
    return authored_handler<decltype(burglar_drawings(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_drawings() {
    burglar_drawings(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_key() {
    return authored_handler<decltype(burglar_key(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_key() {
    burglar_key(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_ledger() {
    return authored_handler<decltype(burglar_ledger(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_ledger() {
    burglar_ledger(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_mitten() {
    return authored_handler<decltype(burglar_mitten(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_mitten() {
    burglar_mitten(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_parcels() {
    return authored_handler<decltype(burglar_parcels(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_parcels() {
    burglar_parcels(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_sack() {
    return authored_handler<decltype(burglar_sack(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_sack() {
    burglar_sack(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_shelf() {
    return authored_handler<decltype(burglar_shelf(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_shelf() {
    burglar_shelf(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_square_sack() {
    return authored_handler<decltype(burglar_square_sack(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_square_sack() {
    burglar_square_sack(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_stakeout() {
    return authored_handler<decltype(burglar_stakeout(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_stakeout() {
    burglar_stakeout(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_tally() {
    return authored_handler<decltype(burglar_tally(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_tally() {
    burglar_tally(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_tea() {
    return authored_handler<decltype(burglar_tea(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_tea() {
    burglar_tea(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_trapdoor() {
    return authored_handler<decltype(burglar_trapdoor(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_trapdoor() {
    burglar_trapdoor(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_burglar_vault() {
    return authored_handler<decltype(burglar_vault(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_burglar_vault() {
    burglar_vault(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_camp_trail() {
    return authored_handler<decltype(camp_trail(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_camp_trail() {
    camp_trail(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_carriers_hall_door() {
    return authored_handler<decltype(carriers_hall_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_carriers_hall_door() {
    carriers_hall_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_cell_gate() {
    return authored_handler<decltype(cell_gate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_cell_gate() {
    cell_gate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_cell_label() {
    return authored_handler<decltype(cell_label(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_cell_label() {
    cell_label(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_cellar_beam() {
    return authored_handler<decltype(cellar_beam(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_cellar_beam() {
    cellar_beam(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_cellar_desk() {
    return authored_handler<decltype(cellar_desk(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_cellar_desk() {
    cellar_desk(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_cellar_mirror() {
    return authored_handler<decltype(cellar_mirror(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_cellar_mirror() {
    cellar_mirror(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_clock_wall() {
    return authored_handler<decltype(clock_wall(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_clock_wall() {
    clock_wall(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_clockmaker_door() {
    return authored_handler<decltype(clockmaker_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_clockmaker_door() {
    clockmaker_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_crooked_cart() {
    return authored_handler<decltype(crooked_cart(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_crooked_cart() {
    crooked_cart(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_crystal_cave_pulse_crystal() {
    return authored_handler<decltype(crystal_cave_pulse_crystal(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_crystal_cave_pulse_crystal() {
    crystal_cave_pulse_crystal(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_crystal_cave_shockwaves() {
    return authored_handler<decltype(crystal_cave_shockwaves(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_crystal_cave_shockwaves() {
    crystal_cave_shockwaves(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_crystal_cave_spikes() {
    return authored_handler<decltype(crystal_cave_spikes(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_crystal_cave_spikes() {
    crystal_cave_spikes(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_crystal_cave_stone() {
    return authored_handler<decltype(crystal_cave_stone(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_crystal_cave_stone() {
    crystal_cave_stone(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_camp_bootprints() {
    return authored_handler<decltype(decor_camp_bootprints(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_camp_bootprints() {
    decor_camp_bootprints(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_camp_footprints() {
    return authored_handler<decltype(decor_camp_footprints(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_camp_footprints() {
    decor_camp_footprints(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_rail_east_north() {
    return authored_handler<decltype(decor_rail_east_north(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_rail_east_north() {
    decor_rail_east_north(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_rail_end_east() {
    return authored_handler<decltype(decor_rail_end_east(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_rail_end_east() {
    decor_rail_end_east(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_rail_end_north() {
    return authored_handler<decltype(decor_rail_end_north(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_rail_end_north() {
    decor_rail_end_north(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_rail_end_south() {
    return authored_handler<decltype(decor_rail_end_south(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_rail_end_south() {
    decor_rail_end_south(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_rail_end_west() {
    return authored_handler<decltype(decor_rail_end_west(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_rail_end_west() {
    decor_rail_end_west(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_scorch_north_east() {
    return authored_handler<decltype(decor_scorch_north_east(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_scorch_north_east() {
    decor_scorch_north_east(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_scorch_north_west() {
    return authored_handler<decltype(decor_scorch_north_west(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_scorch_north_west() {
    decor_scorch_north_west(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_scorch_south_east() {
    return authored_handler<decltype(decor_scorch_south_east(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_scorch_south_east() {
    decor_scorch_south_east(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_scorch_south_west() {
    return authored_handler<decltype(decor_scorch_south_west(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_scorch_south_west() {
    decor_scorch_south_west(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_decor_wheel_rut() {
    return authored_handler<decltype(decor_wheel_rut(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_decor_wheel_rut() {
    decor_wheel_rut(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_dormitory_stair() {
    return authored_handler<decltype(dormitory_stair(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_dormitory_stair() {
    dormitory_stair(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_dragon_label() {
    return authored_handler<decltype(dragon_label(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_dragon_label() {
    dragon_label(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_enter_house() {
    return authored_handler<decltype(enter_house(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_enter_house() {
    enter_house(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_falling_gate() {
    return authored_handler<decltype(falling_gate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_falling_gate() {
    falling_gate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_final_circle() {
    return authored_handler<decltype(final_circle(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_final_circle() {
    final_circle(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_ford_float() {
    return authored_handler<decltype(ford_float(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_ford_float() {
    ford_float(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_ford_rod() {
    return authored_handler<decltype(ford_rod(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_ford_rod() {
    ford_rod(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_garrick_door() {
    return authored_handler<decltype(garrick_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_garrick_door() {
    garrick_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_gate_stone() {
    return authored_handler<decltype(gate_stone(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_gate_stone() {
    gate_stone(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_gatehouse_door() {
    return authored_handler<decltype(gatehouse_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_gatehouse_door() {
    gatehouse_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_granary_door() {
    return authored_handler<decltype(granary_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_granary_door() {
    granary_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_guest_bed() {
    return authored_handler<decltype(guest_bed(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_guest_bed() {
    guest_bed(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_guest_pillow() {
    return authored_handler<decltype(guest_pillow(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_guest_pillow() {
    guest_pillow(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_hall_gate() {
    return authored_handler<decltype(hall_gate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_hall_gate() {
    hall_gate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_inn_bed() {
    return authored_handler<decltype(inn_bed(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_inn_bed() {
    inn_bed(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_inn_counter() {
    return authored_handler<decltype(inn_counter(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_inn_counter() {
    inn_counter(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_inn_mending_box() {
    return authored_handler<decltype(inn_mending_box(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_inn_mending_box() {
    inn_mending_box(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_inn_taken_bed() {
    return authored_handler<decltype(inn_taken_bed(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_inn_taken_bed() {
    inn_taken_bed(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_inscription_shrine_cursed_floor() {
    return authored_handler<decltype(inscription_shrine_cursed_floor(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_inscription_shrine_cursed_floor() {
    inscription_shrine_cursed_floor(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_inscription_shrine_hidden_wall() {
    return authored_handler<decltype(inscription_shrine_hidden_wall(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_inscription_shrine_hidden_wall() {
    inscription_shrine_hidden_wall(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_inscription_shrine_ladder() {
    return authored_handler<decltype(inscription_shrine_ladder(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_inscription_shrine_ladder() {
    inscription_shrine_ladder(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_inscription_shrine_pedestal() {
    return authored_handler<decltype(inscription_shrine_pedestal(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_inscription_shrine_pedestal() {
    inscription_shrine_pedestal(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_inscription_shrine_rune() {
    return authored_handler<decltype(inscription_shrine_rune(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_inscription_shrine_rune() {
    inscription_shrine_rune(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_inscription_shrine_seal() {
    return authored_handler<decltype(inscription_shrine_seal(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_inscription_shrine_seal() {
    inscription_shrine_seal(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_jory_note() {
    return authored_handler<decltype(jory_note(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_jory_note() {
    jory_note(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_landslide() {
    return authored_handler<decltype(landslide(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_landslide() {
    landslide(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_laser_vault_beam() {
    return authored_handler<decltype(laser_vault_beam(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_laser_vault_beam() {
    laser_vault_beam(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_laser_vault_mirror() {
    return authored_handler<decltype(laser_vault_mirror(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_laser_vault_mirror() {
    laser_vault_mirror(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_leave_house() {
    return authored_handler<decltype(leave_house(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_leave_house() {
    leave_house(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_lights_out_cave_entrance() {
    return authored_handler<decltype(lights_out_cave_entrance(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_lights_out_cave_entrance() {
    lights_out_cave_entrance(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_lights_out_cave_plate() {
    return authored_handler<decltype(lights_out_cave_plate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_lights_out_cave_plate() {
    lights_out_cave_plate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_lock_board() {
    return authored_handler<decltype(lock_board(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_lock_board() {
    lock_board(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_malrec_bars() {
    return authored_handler<decltype(malrec_bars(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_malrec_bars() {
    malrec_bars(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_march_board() {
    return authored_handler<decltype(march_board(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_march_board() {
    march_board(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_meadow_ash() {
    return authored_handler<decltype(meadow_ash(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_meadow_ash() {
    meadow_ash(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_meadow_survey() {
    return authored_handler<decltype(meadow_survey(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_meadow_survey() {
    meadow_survey(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_cart() {
    return authored_handler<decltype(mine_cart(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_cart() {
    mine_cart(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_drain() {
    return authored_handler<decltype(mine_drain(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_drain() {
    mine_drain(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_evidence() {
    return authored_handler<decltype(mine_evidence(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_evidence() {
    mine_evidence(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_exit() {
    return authored_handler<decltype(mine_exit(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_exit() {
    mine_exit(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_flood() {
    return authored_handler<decltype(mine_flood(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_flood() {
    mine_flood(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_gate() {
    return authored_handler<decltype(mine_gate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_gate() {
    mine_gate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_landing() {
    return authored_handler<decltype(mine_landing(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_landing() {
    mine_landing(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_lights_out_plate() {
    return authored_handler<decltype(mine_lights_out_plate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_lights_out_plate() {
    mine_lights_out_plate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_mark_north_east() {
    return authored_handler<decltype(mine_mark_north_east(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_mark_north_east() {
    mine_mark_north_east(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_mark_north_west() {
    return authored_handler<decltype(mine_mark_north_west(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_mark_north_west() {
    mine_mark_north_west(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_mark_south_east() {
    return authored_handler<decltype(mine_mark_south_east(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_mark_south_east() {
    mine_mark_south_east(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_mark_south_west() {
    return authored_handler<decltype(mine_mark_south_west(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_mark_south_west() {
    mine_mark_south_west(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_points() {
    return authored_handler<decltype(mine_points(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_points() {
    mine_points(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_pulse() {
    return authored_handler<decltype(mine_pulse(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_pulse() {
    mine_pulse(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_spill() {
    return authored_handler<decltype(mine_spill(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_spill() {
    mine_spill(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_stone() {
    return authored_handler<decltype(mine_stone(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_stone() {
    mine_stone(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_timber() {
    return authored_handler<decltype(mine_timber(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_timber() {
    mine_timber(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_torch() {
    return authored_handler<decltype(mine_torch(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_torch() {
    mine_torch(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_trail() {
    return authored_handler<decltype(mine_trail(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_trail() {
    mine_trail(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mine_warning() {
    return authored_handler<decltype(mine_warning(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mine_warning() {
    mine_warning(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mirror_room_beam() {
    return authored_handler<decltype(mirror_room_beam(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mirror_room_beam() {
    mirror_room_beam(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mirror_room_mirror() {
    return authored_handler<decltype(mirror_room_mirror(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mirror_room_mirror() {
    mirror_room_mirror(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_mirror_room_plate() {
    return authored_handler<decltype(mirror_room_plate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_mirror_room_plate() {
    mirror_room_plate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_moon_pennant() {
    return authored_handler<decltype(moon_pennant(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_moon_pennant() {
    moon_pennant(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_moon_road() {
    return authored_handler<decltype(moon_road(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_moon_road() {
    moon_road(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_moon_road_north() {
    return authored_handler<decltype(moon_road_north(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_moon_road_north() {
    moon_road_north(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_nessa_call() {
    return authored_handler<decltype(nessa_call(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_nessa_call() {
    nessa_call(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_oak_cut() {
    return authored_handler<decltype(oak_cut(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_oak_cut() {
    oak_cut(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_open_chest() {
    return authored_handler<decltype(open_chest(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_open_chest() {
    open_chest(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_osbert_bars() {
    return authored_handler<decltype(osbert_bars(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_osbert_bars() {
    osbert_bars(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_pettifer_bars() {
    return authored_handler<decltype(pettifer_bars(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_pettifer_bars() {
    pettifer_bars(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_press_plate() {
    return authored_handler<decltype(press_plate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_press_plate() {
    press_plate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_private_drawing() {
    return authored_handler<decltype(private_drawing(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_private_drawing() {
    private_drawing(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_quarry_brake() {
    return authored_handler<decltype(quarry_brake(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_quarry_brake() {
    quarry_brake(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_quarry_hoist() {
    return authored_handler<decltype(quarry_hoist(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_quarry_hoist() {
    quarry_hoist(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_quarry_runoff() {
    return authored_handler<decltype(quarry_runoff(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_quarry_runoff() {
    quarry_runoff(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rat_hall() {
    return authored_handler<decltype(rat_hall(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rat_hall() {
    rat_hall(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rat_table() {
    return authored_handler<decltype(rat_table(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rat_table() {
    rat_table(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rat_wreck() {
    return authored_handler<decltype(rat_wreck(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rat_wreck() {
    rat_wreck(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_read_town_notice() {
    return authored_handler<decltype(read_town_notice(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_read_town_notice() {
    read_town_notice(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_ritual_door() {
    return authored_handler<decltype(ritual_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_ritual_door() {
    ritual_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_agnes_room() {
    return authored_handler<decltype(rose_agnes_room(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_agnes_room() {
    rose_agnes_room(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_basket() {
    return authored_handler<decltype(rose_basket(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_basket() {
    rose_basket(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_board() {
    return authored_handler<decltype(rose_board(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_board() {
    rose_board(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_bridge_figure() {
    return authored_handler<decltype(rose_bridge_figure(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_bridge_figure() {
    rose_bridge_figure(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_door_wreck() {
    return authored_handler<decltype(rose_door_wreck(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_door_wreck() {
    rose_door_wreck(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_field() {
    return authored_handler<decltype(rose_field(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_field() {
    rose_field(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_fold_door() {
    return authored_handler<decltype(rose_fold_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_fold_door() {
    rose_fold_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_fold_poster() {
    return authored_handler<decltype(rose_fold_poster(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_fold_poster() {
    rose_fold_poster(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_green() {
    return authored_handler<decltype(rose_green(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_green() {
    rose_green(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_hall_door() {
    return authored_handler<decltype(rose_hall_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_hall_door() {
    rose_hall_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_hall_figure() {
    return authored_handler<decltype(rose_hall_figure(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_hall_figure() {
    rose_hall_figure(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_loom() {
    return authored_handler<decltype(rose_loom(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_loom() {
    rose_loom(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_portcullis() {
    return authored_handler<decltype(rose_portcullis(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_portcullis() {
    rose_portcullis(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_river_note() {
    return authored_handler<decltype(rose_river_note(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_river_note() {
    rose_river_note(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_stool() {
    return authored_handler<decltype(rose_stool(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_stool() {
    rose_stool(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_supper() {
    return authored_handler<decltype(rose_supper(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_supper() {
    rose_supper(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_rose_way_out() {
    return authored_handler<decltype(rose_way_out(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_rose_way_out() {
    rose_way_out(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_royal_chest() {
    return authored_handler<decltype(royal_chest(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_royal_chest() {
    royal_chest(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_royal_plaque() {
    return authored_handler<decltype(royal_plaque(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_royal_plaque() {
    royal_plaque(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_runic_cave_board() {
    return authored_handler<decltype(runic_cave_board(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_runic_cave_board() {
    runic_cave_board(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_runic_cave_reset() {
    return authored_handler<decltype(runic_cave_reset(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_runic_cave_reset() {
    runic_cave_reset(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_runner() {
    return authored_handler<decltype(runner(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_runner() {
    runner(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_seal_crystal() {
    return authored_handler<decltype(seal_crystal(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_seal_crystal() {
    seal_crystal(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_seal_door() {
    return authored_handler<decltype(seal_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_seal_door() {
    seal_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_seal_exit() {
    return authored_handler<decltype(seal_exit(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_seal_exit() {
    seal_exit(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_shop_counter() {
    return authored_handler<decltype(shop_counter(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_shop_counter() {
    shop_counter(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_show_message() {
    return authored_handler<decltype(show_message(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_show_message() {
    show_message(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_show_state() {
    return authored_handler<decltype(show_state(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_show_state() {
    show_state(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_soles_board() {
    return authored_handler<decltype(soles_board(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_soles_board() {
    soles_board(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_stone_rest() {
    return authored_handler<decltype(stone_rest(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_stone_rest() {
    stone_rest(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_stonehaven_inn_bed() {
    return authored_handler<decltype(stonehaven_inn_bed(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_stonehaven_inn_bed() {
    stonehaven_inn_bed(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_stonehaven_inn_counter() {
    return authored_handler<decltype(stonehaven_inn_counter(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_stonehaven_inn_counter() {
    stonehaven_inn_counter(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_stonehaven_inn_taken_bed() {
    return authored_handler<decltype(stonehaven_inn_taken_bed(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_stonehaven_inn_taken_bed() {
    stonehaven_inn_taken_bed(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_sunken_beam() {
    return authored_handler<decltype(sunken_beam(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_sunken_beam() {
    sunken_beam(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_sunken_blocks() {
    return authored_handler<decltype(sunken_blocks(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_sunken_blocks() {
    sunken_blocks(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_sunken_key_gate() {
    return authored_handler<decltype(sunken_key_gate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_sunken_key_gate() {
    sunken_key_gate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_sunken_mirror() {
    return authored_handler<decltype(sunken_mirror(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_sunken_mirror() {
    sunken_mirror(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_sunken_plate() {
    return authored_handler<decltype(sunken_plate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_sunken_plate() {
    sunken_plate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_sunken_sliders() {
    return authored_handler<decltype(sunken_sliders(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_sunken_sliders() {
    sunken_sliders(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_sunken_web_arch() {
    return authored_handler<decltype(sunken_web_arch(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_sunken_web_arch() {
    sunken_web_arch(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_take_find() {
    return authored_handler<decltype(take_find(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_take_find() {
    take_find(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_take_passage() {
    return authored_handler<decltype(take_passage(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_take_passage() {
    take_passage(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_turn_idol() {
    return authored_handler<decltype(turn_idol(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_turn_idol() {
    turn_idol(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_undercroft_case() {
    return authored_handler<decltype(undercroft_case(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_undercroft_case() {
    undercroft_case(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_undercroft_door() {
    return authored_handler<decltype(undercroft_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_undercroft_door() {
    undercroft_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_undercroft_spikes() {
    return authored_handler<decltype(undercroft_spikes(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_undercroft_spikes() {
    undercroft_spikes(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_venlor_door() {
    return authored_handler<decltype(venlor_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_venlor_door() {
    venlor_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_venlor_notice() {
    return authored_handler<decltype(venlor_notice(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_venlor_notice() {
    venlor_notice(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_watch_log() {
    return authored_handler<decltype(watch_log(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_watch_log() {
    watch_log(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_watchtower_cot() {
    return authored_handler<decltype(watchtower_cot(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_watchtower_cot() {
    watchtower_cot(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_weaver_door() {
    return authored_handler<decltype(weaver_door(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_weaver_door() {
    weaver_door(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_workshop_counter() {
    return authored_handler<decltype(workshop_counter(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_workshop_counter() {
    workshop_counter(Tag<POS, STAGE>{});
}
}
template <TilePos POS, HandlerStage STAGE>
struct Handler {
    void abandoned_house_mirror() {
        handler_impl::dispatch_abandoned_house_mirror<POS, STAGE>();
    }
    void alden_bed() {
        handler_impl::dispatch_alden_bed<POS, STAGE>();
    }
    void apothecary_counter() {
        handler_impl::dispatch_apothecary_counter<POS, STAGE>();
    }
    void archive_case() {
        handler_impl::dispatch_archive_case<POS, STAGE>();
    }
    void archive_vault_door() {
        handler_impl::dispatch_archive_vault_door<POS, STAGE>();
    }
    void autobiography() {
        handler_impl::dispatch_autobiography<POS, STAGE>();
    }
    void baker_door() {
        handler_impl::dispatch_baker_door<POS, STAGE>();
    }
    void bakery_oven() {
        handler_impl::dispatch_bakery_oven<POS, STAGE>();
    }
    void barn_cellar_saw() {
        handler_impl::dispatch_barn_cellar_saw<POS, STAGE>();
    }
    void barn_crate_aside() {
        handler_impl::dispatch_barn_crate_aside<POS, STAGE>();
    }
    void barn_hatch() {
        handler_impl::dispatch_barn_hatch<POS, STAGE>();
    }
    void bertram_ballad() {
        handler_impl::dispatch_bertram_ballad<POS, STAGE>();
    }
    void bertram_basket() {
        handler_impl::dispatch_bertram_basket<POS, STAGE>();
    }
    void bertram_beast_plaque() {
        handler_impl::dispatch_bertram_beast_plaque<POS, STAGE>();
    }
    void bertram_den() {
        handler_impl::dispatch_bertram_den<POS, STAGE>();
    }
    void bertram_plaque() {
        handler_impl::dispatch_bertram_plaque<POS, STAGE>();
    }
    void bertram_shore() {
        handler_impl::dispatch_bertram_shore<POS, STAGE>();
    }
    void bertram_thread() {
        handler_impl::dispatch_bertram_thread<POS, STAGE>();
    }
    void bess_door() {
        handler_impl::dispatch_bess_door<POS, STAGE>();
    }
    void black_knight_stand() {
        handler_impl::dispatch_black_knight_stand<POS, STAGE>();
    }
    void bridge_deck() {
        handler_impl::dispatch_bridge_deck<POS, STAGE>();
    }
    void bridge_work() {
        handler_impl::dispatch_bridge_work<POS, STAGE>();
    }
    void burglar_cart() {
        handler_impl::dispatch_burglar_cart<POS, STAGE>();
    }
    void burglar_cart_region() {
        handler_impl::dispatch_burglar_cart_region<POS, STAGE>();
    }
    void burglar_chest() {
        handler_impl::dispatch_burglar_chest<POS, STAGE>();
    }
    void burglar_door() {
        handler_impl::dispatch_burglar_door<POS, STAGE>();
    }
    void burglar_drawings() {
        handler_impl::dispatch_burglar_drawings<POS, STAGE>();
    }
    void burglar_key() {
        handler_impl::dispatch_burglar_key<POS, STAGE>();
    }
    void burglar_ledger() {
        handler_impl::dispatch_burglar_ledger<POS, STAGE>();
    }
    void burglar_mitten() {
        handler_impl::dispatch_burglar_mitten<POS, STAGE>();
    }
    void burglar_parcels() {
        handler_impl::dispatch_burglar_parcels<POS, STAGE>();
    }
    void burglar_sack() {
        handler_impl::dispatch_burglar_sack<POS, STAGE>();
    }
    void burglar_shelf() {
        handler_impl::dispatch_burglar_shelf<POS, STAGE>();
    }
    void burglar_square_sack() {
        handler_impl::dispatch_burglar_square_sack<POS, STAGE>();
    }
    void burglar_stakeout() {
        handler_impl::dispatch_burglar_stakeout<POS, STAGE>();
    }
    void burglar_tally() {
        handler_impl::dispatch_burglar_tally<POS, STAGE>();
    }
    void burglar_tea() {
        handler_impl::dispatch_burglar_tea<POS, STAGE>();
    }
    void burglar_trapdoor() {
        handler_impl::dispatch_burglar_trapdoor<POS, STAGE>();
    }
    void burglar_vault() {
        handler_impl::dispatch_burglar_vault<POS, STAGE>();
    }
    void camp_trail() {
        handler_impl::dispatch_camp_trail<POS, STAGE>();
    }
    void carriers_hall_door() {
        handler_impl::dispatch_carriers_hall_door<POS, STAGE>();
    }
    void cell_gate() {
        handler_impl::dispatch_cell_gate<POS, STAGE>();
    }
    void cell_label() {
        handler_impl::dispatch_cell_label<POS, STAGE>();
    }
    void cellar_beam() {
        handler_impl::dispatch_cellar_beam<POS, STAGE>();
    }
    void cellar_desk() {
        handler_impl::dispatch_cellar_desk<POS, STAGE>();
    }
    void cellar_mirror() {
        handler_impl::dispatch_cellar_mirror<POS, STAGE>();
    }
    void clock_wall() {
        handler_impl::dispatch_clock_wall<POS, STAGE>();
    }
    void clockmaker_door() {
        handler_impl::dispatch_clockmaker_door<POS, STAGE>();
    }
    void crooked_cart() {
        handler_impl::dispatch_crooked_cart<POS, STAGE>();
    }
    void crystal_cave_pulse_crystal() {
        handler_impl::dispatch_crystal_cave_pulse_crystal<POS, STAGE>();
    }
    void crystal_cave_shockwaves() {
        handler_impl::dispatch_crystal_cave_shockwaves<POS, STAGE>();
    }
    void crystal_cave_spikes() {
        handler_impl::dispatch_crystal_cave_spikes<POS, STAGE>();
    }
    void crystal_cave_stone() {
        handler_impl::dispatch_crystal_cave_stone<POS, STAGE>();
    }
    void decor_camp_bootprints() {
        handler_impl::dispatch_decor_camp_bootprints<POS, STAGE>();
    }
    void decor_camp_footprints() {
        handler_impl::dispatch_decor_camp_footprints<POS, STAGE>();
    }
    void decor_rail_east_north() {
        handler_impl::dispatch_decor_rail_east_north<POS, STAGE>();
    }
    void decor_rail_end_east() {
        handler_impl::dispatch_decor_rail_end_east<POS, STAGE>();
    }
    void decor_rail_end_north() {
        handler_impl::dispatch_decor_rail_end_north<POS, STAGE>();
    }
    void decor_rail_end_south() {
        handler_impl::dispatch_decor_rail_end_south<POS, STAGE>();
    }
    void decor_rail_end_west() {
        handler_impl::dispatch_decor_rail_end_west<POS, STAGE>();
    }
    void decor_scorch_north_east() {
        handler_impl::dispatch_decor_scorch_north_east<POS, STAGE>();
    }
    void decor_scorch_north_west() {
        handler_impl::dispatch_decor_scorch_north_west<POS, STAGE>();
    }
    void decor_scorch_south_east() {
        handler_impl::dispatch_decor_scorch_south_east<POS, STAGE>();
    }
    void decor_scorch_south_west() {
        handler_impl::dispatch_decor_scorch_south_west<POS, STAGE>();
    }
    void decor_wheel_rut() {
        handler_impl::dispatch_decor_wheel_rut<POS, STAGE>();
    }
    void dormitory_stair() {
        handler_impl::dispatch_dormitory_stair<POS, STAGE>();
    }
    void dragon_label() {
        handler_impl::dispatch_dragon_label<POS, STAGE>();
    }
    void enter_house() {
        handler_impl::dispatch_enter_house<POS, STAGE>();
    }
    void falling_gate() {
        handler_impl::dispatch_falling_gate<POS, STAGE>();
    }
    void final_circle() {
        handler_impl::dispatch_final_circle<POS, STAGE>();
    }
    void ford_float() {
        handler_impl::dispatch_ford_float<POS, STAGE>();
    }
    void ford_rod() {
        handler_impl::dispatch_ford_rod<POS, STAGE>();
    }
    void garrick_door() {
        handler_impl::dispatch_garrick_door<POS, STAGE>();
    }
    void gate_stone() {
        handler_impl::dispatch_gate_stone<POS, STAGE>();
    }
    void gatehouse_door() {
        handler_impl::dispatch_gatehouse_door<POS, STAGE>();
    }
    void granary_door() {
        handler_impl::dispatch_granary_door<POS, STAGE>();
    }
    void guest_bed() {
        handler_impl::dispatch_guest_bed<POS, STAGE>();
    }
    void guest_pillow() {
        handler_impl::dispatch_guest_pillow<POS, STAGE>();
    }
    void hall_gate() {
        handler_impl::dispatch_hall_gate<POS, STAGE>();
    }
    void inn_bed() {
        handler_impl::dispatch_inn_bed<POS, STAGE>();
    }
    void inn_counter() {
        handler_impl::dispatch_inn_counter<POS, STAGE>();
    }
    void inn_mending_box() {
        handler_impl::dispatch_inn_mending_box<POS, STAGE>();
    }
    void inn_taken_bed() {
        handler_impl::dispatch_inn_taken_bed<POS, STAGE>();
    }
    void inscription_shrine_cursed_floor() {
        handler_impl::dispatch_inscription_shrine_cursed_floor<POS, STAGE>();
    }
    void inscription_shrine_hidden_wall() {
        handler_impl::dispatch_inscription_shrine_hidden_wall<POS, STAGE>();
    }
    void inscription_shrine_ladder() {
        handler_impl::dispatch_inscription_shrine_ladder<POS, STAGE>();
    }
    void inscription_shrine_pedestal() {
        handler_impl::dispatch_inscription_shrine_pedestal<POS, STAGE>();
    }
    void inscription_shrine_rune() {
        handler_impl::dispatch_inscription_shrine_rune<POS, STAGE>();
    }
    void inscription_shrine_seal() {
        handler_impl::dispatch_inscription_shrine_seal<POS, STAGE>();
    }
    void jory_note() {
        handler_impl::dispatch_jory_note<POS, STAGE>();
    }
    void landslide() {
        handler_impl::dispatch_landslide<POS, STAGE>();
    }
    void laser_vault_beam() {
        handler_impl::dispatch_laser_vault_beam<POS, STAGE>();
    }
    void laser_vault_mirror() {
        handler_impl::dispatch_laser_vault_mirror<POS, STAGE>();
    }
    void leave_house() {
        handler_impl::dispatch_leave_house<POS, STAGE>();
    }
    void lights_out_cave_entrance() {
        handler_impl::dispatch_lights_out_cave_entrance<POS, STAGE>();
    }
    void lights_out_cave_plate() {
        handler_impl::dispatch_lights_out_cave_plate<POS, STAGE>();
    }
    void lock_board() {
        handler_impl::dispatch_lock_board<POS, STAGE>();
    }
    void malrec_bars() {
        handler_impl::dispatch_malrec_bars<POS, STAGE>();
    }
    void march_board() {
        handler_impl::dispatch_march_board<POS, STAGE>();
    }
    void meadow_ash() {
        handler_impl::dispatch_meadow_ash<POS, STAGE>();
    }
    void meadow_survey() {
        handler_impl::dispatch_meadow_survey<POS, STAGE>();
    }
    void mine_cart() {
        handler_impl::dispatch_mine_cart<POS, STAGE>();
    }
    void mine_drain() {
        handler_impl::dispatch_mine_drain<POS, STAGE>();
    }
    void mine_evidence() {
        handler_impl::dispatch_mine_evidence<POS, STAGE>();
    }
    void mine_exit() {
        handler_impl::dispatch_mine_exit<POS, STAGE>();
    }
    void mine_flood() {
        handler_impl::dispatch_mine_flood<POS, STAGE>();
    }
    void mine_gate() {
        handler_impl::dispatch_mine_gate<POS, STAGE>();
    }
    void mine_landing() {
        handler_impl::dispatch_mine_landing<POS, STAGE>();
    }
    void mine_lights_out_plate() {
        handler_impl::dispatch_mine_lights_out_plate<POS, STAGE>();
    }
    void mine_mark_north_east() {
        handler_impl::dispatch_mine_mark_north_east<POS, STAGE>();
    }
    void mine_mark_north_west() {
        handler_impl::dispatch_mine_mark_north_west<POS, STAGE>();
    }
    void mine_mark_south_east() {
        handler_impl::dispatch_mine_mark_south_east<POS, STAGE>();
    }
    void mine_mark_south_west() {
        handler_impl::dispatch_mine_mark_south_west<POS, STAGE>();
    }
    void mine_points() {
        handler_impl::dispatch_mine_points<POS, STAGE>();
    }
    void mine_pulse() {
        handler_impl::dispatch_mine_pulse<POS, STAGE>();
    }
    void mine_spill() {
        handler_impl::dispatch_mine_spill<POS, STAGE>();
    }
    void mine_stone() {
        handler_impl::dispatch_mine_stone<POS, STAGE>();
    }
    void mine_timber() {
        handler_impl::dispatch_mine_timber<POS, STAGE>();
    }
    void mine_torch() {
        handler_impl::dispatch_mine_torch<POS, STAGE>();
    }
    void mine_trail() {
        handler_impl::dispatch_mine_trail<POS, STAGE>();
    }
    void mine_warning() {
        handler_impl::dispatch_mine_warning<POS, STAGE>();
    }
    void mirror_room_beam() {
        handler_impl::dispatch_mirror_room_beam<POS, STAGE>();
    }
    void mirror_room_mirror() {
        handler_impl::dispatch_mirror_room_mirror<POS, STAGE>();
    }
    void mirror_room_plate() {
        handler_impl::dispatch_mirror_room_plate<POS, STAGE>();
    }
    void moon_pennant() {
        handler_impl::dispatch_moon_pennant<POS, STAGE>();
    }
    void moon_road() {
        handler_impl::dispatch_moon_road<POS, STAGE>();
    }
    void moon_road_north() {
        handler_impl::dispatch_moon_road_north<POS, STAGE>();
    }
    void nessa_call() {
        handler_impl::dispatch_nessa_call<POS, STAGE>();
    }
    void oak_cut() {
        handler_impl::dispatch_oak_cut<POS, STAGE>();
    }
    void open_chest() {
        handler_impl::dispatch_open_chest<POS, STAGE>();
    }
    void osbert_bars() {
        handler_impl::dispatch_osbert_bars<POS, STAGE>();
    }
    void pettifer_bars() {
        handler_impl::dispatch_pettifer_bars<POS, STAGE>();
    }
    void press_plate() {
        handler_impl::dispatch_press_plate<POS, STAGE>();
    }
    void private_drawing() {
        handler_impl::dispatch_private_drawing<POS, STAGE>();
    }
    void quarry_brake() {
        handler_impl::dispatch_quarry_brake<POS, STAGE>();
    }
    void quarry_hoist() {
        handler_impl::dispatch_quarry_hoist<POS, STAGE>();
    }
    void quarry_runoff() {
        handler_impl::dispatch_quarry_runoff<POS, STAGE>();
    }
    void rat_hall() {
        handler_impl::dispatch_rat_hall<POS, STAGE>();
    }
    void rat_table() {
        handler_impl::dispatch_rat_table<POS, STAGE>();
    }
    void rat_wreck() {
        handler_impl::dispatch_rat_wreck<POS, STAGE>();
    }
    void read_town_notice() {
        handler_impl::dispatch_read_town_notice<POS, STAGE>();
    }
    void ritual_door() {
        handler_impl::dispatch_ritual_door<POS, STAGE>();
    }
    void rose_agnes_room() {
        handler_impl::dispatch_rose_agnes_room<POS, STAGE>();
    }
    void rose_basket() {
        handler_impl::dispatch_rose_basket<POS, STAGE>();
    }
    void rose_board() {
        handler_impl::dispatch_rose_board<POS, STAGE>();
    }
    void rose_bridge_figure() {
        handler_impl::dispatch_rose_bridge_figure<POS, STAGE>();
    }
    void rose_door_wreck() {
        handler_impl::dispatch_rose_door_wreck<POS, STAGE>();
    }
    void rose_field() {
        handler_impl::dispatch_rose_field<POS, STAGE>();
    }
    void rose_fold_door() {
        handler_impl::dispatch_rose_fold_door<POS, STAGE>();
    }
    void rose_fold_poster() {
        handler_impl::dispatch_rose_fold_poster<POS, STAGE>();
    }
    void rose_green() {
        handler_impl::dispatch_rose_green<POS, STAGE>();
    }
    void rose_hall_door() {
        handler_impl::dispatch_rose_hall_door<POS, STAGE>();
    }
    void rose_hall_figure() {
        handler_impl::dispatch_rose_hall_figure<POS, STAGE>();
    }
    void rose_loom() {
        handler_impl::dispatch_rose_loom<POS, STAGE>();
    }
    void rose_portcullis() {
        handler_impl::dispatch_rose_portcullis<POS, STAGE>();
    }
    void rose_river_note() {
        handler_impl::dispatch_rose_river_note<POS, STAGE>();
    }
    void rose_stool() {
        handler_impl::dispatch_rose_stool<POS, STAGE>();
    }
    void rose_supper() {
        handler_impl::dispatch_rose_supper<POS, STAGE>();
    }
    void rose_way_out() {
        handler_impl::dispatch_rose_way_out<POS, STAGE>();
    }
    void royal_chest() {
        handler_impl::dispatch_royal_chest<POS, STAGE>();
    }
    void royal_plaque() {
        handler_impl::dispatch_royal_plaque<POS, STAGE>();
    }
    void runic_cave_board() {
        handler_impl::dispatch_runic_cave_board<POS, STAGE>();
    }
    void runic_cave_reset() {
        handler_impl::dispatch_runic_cave_reset<POS, STAGE>();
    }
    void runner() {
        handler_impl::dispatch_runner<POS, STAGE>();
    }
    void seal_crystal() {
        handler_impl::dispatch_seal_crystal<POS, STAGE>();
    }
    void seal_door() {
        handler_impl::dispatch_seal_door<POS, STAGE>();
    }
    void seal_exit() {
        handler_impl::dispatch_seal_exit<POS, STAGE>();
    }
    void shop_counter() {
        handler_impl::dispatch_shop_counter<POS, STAGE>();
    }
    void show_message() {
        handler_impl::dispatch_show_message<POS, STAGE>();
    }
    void show_state() {
        handler_impl::dispatch_show_state<POS, STAGE>();
    }
    void soles_board() {
        handler_impl::dispatch_soles_board<POS, STAGE>();
    }
    void stone_rest() {
        handler_impl::dispatch_stone_rest<POS, STAGE>();
    }
    void stonehaven_inn_bed() {
        handler_impl::dispatch_stonehaven_inn_bed<POS, STAGE>();
    }
    void stonehaven_inn_counter() {
        handler_impl::dispatch_stonehaven_inn_counter<POS, STAGE>();
    }
    void stonehaven_inn_taken_bed() {
        handler_impl::dispatch_stonehaven_inn_taken_bed<POS, STAGE>();
    }
    void sunken_beam() {
        handler_impl::dispatch_sunken_beam<POS, STAGE>();
    }
    void sunken_blocks() {
        handler_impl::dispatch_sunken_blocks<POS, STAGE>();
    }
    void sunken_key_gate() {
        handler_impl::dispatch_sunken_key_gate<POS, STAGE>();
    }
    void sunken_mirror() {
        handler_impl::dispatch_sunken_mirror<POS, STAGE>();
    }
    void sunken_plate() {
        handler_impl::dispatch_sunken_plate<POS, STAGE>();
    }
    void sunken_sliders() {
        handler_impl::dispatch_sunken_sliders<POS, STAGE>();
    }
    void sunken_web_arch() {
        handler_impl::dispatch_sunken_web_arch<POS, STAGE>();
    }
    void take_find() {
        handler_impl::dispatch_take_find<POS, STAGE>();
    }
    void take_passage() {
        handler_impl::dispatch_take_passage<POS, STAGE>();
    }
    void turn_idol() {
        handler_impl::dispatch_turn_idol<POS, STAGE>();
    }
    void undercroft_case() {
        handler_impl::dispatch_undercroft_case<POS, STAGE>();
    }
    void undercroft_door() {
        handler_impl::dispatch_undercroft_door<POS, STAGE>();
    }
    void undercroft_spikes() {
        handler_impl::dispatch_undercroft_spikes<POS, STAGE>();
    }
    void venlor_door() {
        handler_impl::dispatch_venlor_door<POS, STAGE>();
    }
    void venlor_notice() {
        handler_impl::dispatch_venlor_notice<POS, STAGE>();
    }
    void watch_log() {
        handler_impl::dispatch_watch_log<POS, STAGE>();
    }
    void watchtower_cot() {
        handler_impl::dispatch_watchtower_cot<POS, STAGE>();
    }
    void weaver_door() {
        handler_impl::dispatch_weaver_door<POS, STAGE>();
    }
    void workshop_counter() {
        handler_impl::dispatch_workshop_counter<POS, STAGE>();
    }
};
