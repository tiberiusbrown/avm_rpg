#ifndef RPG_H
#define RPG_H

#include <stdint.h>
#include <utility>

#include "world_types.h"
#include "supplies.h"
#include "area_ids.h"
#include "npc_ids.h"
#include "quest_ids.h"

#ifdef RPG_AVM
#include <avm/pgmspace.h>
#else
#define PROGMEM
#define F(text) (text)
#define memcpy_P(dst, src, size) memcpy((dst), (src), (size))
#define memcmp_P(a, b, size) memcmp((a), (b), (size))
#endif

#ifdef _MSC_VER
#define RPG_NOINLINE __declspec(noinline)
#else
#define RPG_NOINLINE __attribute__((noinline))
#endif

// Device QA guests (RPG_DEVICE_QA) record the simulation phase and frame markers that the device
// tests read. Shipping guests compile both out.
//
// A frame runs from the clock tick that starts it to its wait for the next, and the device tests
// hold every frame to the frame budget. Work that is not part of a frame, such as waiting for a
// press, lies between a wait and a start.
#if defined(RPG_AVM) && defined(RPG_DEVICE_QA)
extern volatile uint8_t world_phase;
#define RPG_PHASE(value) (world_phase = (value))
#define RPG_QA_MARK(call) call
extern "C" void rpg_frame_begin();
extern "C" void rpg_frame_end();
extern "C" void rpg_render_begin();
extern "C" void rpg_render_end();
extern "C" void rpg_qa_frame_start();
extern "C" void rpg_qa_frame_wait();
// Marks the frame in progress as a one-off transition between major game states, which may run
// over the budget. Use it for nothing that recurs within a state.
extern "C" void rpg_qa_frame_transition();
#else
#define RPG_PHASE(value) ((void)0)
#define RPG_QA_MARK(call) ((void)0)
#endif

// There are no released saves during development. Reject older save formats without migration.
inline constexpr uint8_t SAVE_VERSION = 50;

enum {
    BTN_B = 4,
    BTN_A = 8,
    BTN_DOWN = 16,
    BTN_LEFT = 32,
    BTN_RIGHT = 64,
    BTN_UP = 128,
    BTN_ALL = 252
};

enum DIRECTION : uint8_t { NORTH, EAST, SOUTH, WEST, STILL = 4 };

// DIALOG_TYPING means the overlay is open and its letters are still animating.
enum DIALOG_PROMPT : uint8_t {
    DIALOG_CLOSED,
    DIALOG_MORE,
    DIALOG_DONE,
    DIALOG_CHOICE,
    DIALOG_TYPING,
    DIALOG_OPTIONS,
};

struct Actor {
    uint16_t x, y;
    DIRECTION facing;
    uint8_t walking;
};

#include "npc_types.h"

// Each walking pose lasts this many simulation ticks, which is 160 ms at 50 Hz.
inline constexpr uint16_t WALK_POSE_TICKS = 8;

// Character rows in actors16.png; the generated sprite sheet asserts this count.
inline constexpr uint8_t ACTOR_ROW_COUNT = 56;
// Tessa's row, drawn for her because she joins the party. The orchard scene draws her in it too.
inline constexpr uint8_t TESSA_ROW = 41;
// Cuthbert's row, drawn for him because he joins the party.
inline constexpr uint8_t CUTHBERT_ROW = 42;
// Maud's row, drawn for her because she joins the party.
inline constexpr uint8_t MAUD_ROW = 43;
// Sir Bertram in his coat and out of it, and his sister without her gray hood and under it
// (quests/unbeatable.h).
inline constexpr uint8_t BERTRAM_ROW = 48, BERTRAM_SHIRT_ROW = 49, LINNET_ROW = 50,
                         LINNET_HOOD_ROW = 51;
// Bess with her basket and in the dark, and Osbert with his chain of office and under the hood
// (quests/backward_burglar.h).
inline constexpr uint8_t BESS_ROW = 52, OSBERT_ROW = 53, OSBERT_CLOAK_ROW = 54, BESS_SHADE_ROW = 55;

constexpr uint8_t actor_walk_pose(uint16_t ticks) {
    uint8_t phase = (ticks / WALK_POSE_TICKS) & 3;
    return phase & 1 ? (phase == 1 ? 1 : 2) : 0;
}

constexpr uint16_t actor_frame_at_pose(Actor const& actor, uint8_t sprite_row, uint8_t pose) {
    return (uint16_t)sprite_row * 12 + actor.facing * 3 + (actor.walking ? pose : 0);
}

constexpr uint16_t actor_frame(Actor const& actor, uint8_t sprite_row, uint16_t ticks) {
    return actor_frame_at_pose(actor, sprite_row, actor_walk_pose(ticks));
}

struct Camera {
    uint16_t x, y;
};

inline constexpr uint8_t OPTION_VOLUME_MAX = 15;

struct AudioOptions {
    uint8_t music = OPTION_VOLUME_MAX;
    // Older saves used levels 0–30 and left this high bit clear.
    uint8_t sfx : 7 = OPTION_VOLUME_MAX;
    uint8_t disabled : 1 = 0;
};
static_assert(sizeof(AudioOptions) == 2);

inline constexpr uint8_t PARTY_CAPACITY = 4;

// Class IDs also give the chooser's order, from simpler to more demanding.
enum MOVEMENT_CLASS : uint8_t {
    MOVEMENT_STEP,
    MOVEMENT_CHARGE,
    MOVEMENT_VAULT,
    MOVEMENT_GLIDE,
    MOVEMENT_LEAP,
    MOVEMENT_CLASS_COUNT
};

enum ATTACK_CLASS : uint8_t {
    ATTACK_STRIKE,
    ATTACK_REACH,
    ATTACK_DRAIN,
    ATTACK_REND,
    ATTACK_IMPACT,
    ATTACK_SHOOT,
    ATTACK_RECOIL,
    ATTACK_BLAST,
    ATTACK_ARC,
    ATTACK_FLANK,
    ATTACK_CLASS_COUNT
};

// Maximum HP and AP are not stored: party_max_hp and party_max_ap derive them for each member.
struct PartyMember {
    uint8_t hp, ap;
    uint8_t movement_class, attack_class;
    NPC_ID id; // NPC_ALDEN is the traveler; unique identities prevent duplicate recruits.
    uint8_t level;      // 1 through PARTY_MAX_LEVEL
    uint8_t experience; // toward the next level only; it resets to zero at each level-up
    uint8_t perk_ranks; // movement in bits 0–2, attack in bits 3–5
    uint8_t equipment[SLOT_COUNT]; // zero is empty, otherwise item ID plus one
};

struct Party {
    PartyMember members[PARTY_CAPACITY];
    uint8_t count;
};

constexpr ITEM_ID equipment_get(PartyMember const& member, EQUIPMENT_SLOT slot) {
    return slot < SLOT_COUNT ? equipment_decode(member.equipment[slot]) : ITEM_NONE;
}

static_assert(sizeof(PartyMember) == 11, "byte-sized party statistics, identity and progress");

inline constexpr uint8_t PARTY_MAX_LEVEL = 10;

// Experience needed to go from a level to the next: 10 at level 1, rising by 5 each level, so it
// fits a byte through the cap. Experience is not cumulative.
constexpr uint8_t party_experience_needed(uint8_t level) {
    return (uint8_t)(5 * (level + 1));
}

#define MOVEMENT_PERK(cls, rank, id, amount, range, name, text)                                    \
    inline constexpr uint8_t id##_CLASS = cls, id##_RANK = rank, id##_BONUS = amount,              \
                             id##_RANGE = range;
#define ATTACK_PERK MOVEMENT_PERK
#include "perks.def"
#undef ATTACK_PERK
#undef MOVEMENT_PERK

enum PERK_TRACK_KIND : uint8_t { PERK_MOVEMENT, PERK_ATTACK };

inline constexpr uint8_t PERK_TRACK_RANKS = 4;
inline constexpr uint8_t PERK_TRACK_COUNT = MOVEMENT_CLASS_COUNT + (uint8_t)ATTACK_CLASS_COUNT;

struct PerkTrack {
    uint8_t first, ranks;
};

struct PerkTracks {
    PerkTrack entries[PERK_TRACK_COUNT];
};

inline constexpr PerkTracks PERK_TRACKS = [] {
    PerkTracks tracks{};
    uint8_t entry = 0;
    auto add = [&](uint8_t track, uint8_t rank) {
        auto& info = tracks.entries[track];
        if(!info.ranks)
            info.first = entry;
        return ++info.ranks == rank && rank <= PERK_TRACK_RANKS && info.first + rank - 1 == entry++;
    };
#define MOVEMENT_PERK(cls, rank, id, amount, range, name, text)                                    \
    if(!add(cls, rank))                                                                            \
        return PerkTracks{};
#define ATTACK_PERK(cls, rank, id, amount, range, name, text)                                      \
    if(!add(MOVEMENT_CLASS_COUNT + (uint8_t)cls, rank))                                            \
        return PerkTracks{};
#include "perks.def"
#undef ATTACK_PERK
#undef MOVEMENT_PERK
    return tracks;
}();

static_assert(
    [] {
        for(auto const& track : PERK_TRACKS.entries)
            if(!track.ranks)
                return false;
        return true;
    }(),
    "every class has contiguous ranks in the perk catalog");

constexpr uint8_t party_perk_limit(PartyMember const& member, PERK_TRACK_KIND track) {
    if(track == PERK_MOVEMENT)
        return member.movement_class < MOVEMENT_CLASS_COUNT
                   ? PERK_TRACKS.entries[member.movement_class].ranks
                   : 0;
    return member.attack_class < ATTACK_CLASS_COUNT
               ? PERK_TRACKS.entries[MOVEMENT_CLASS_COUNT + member.attack_class].ranks
               : 0;
}

constexpr uint8_t party_movement_perk_rank(PartyMember const& member) {
    return member.perk_ranks & 7;
}

constexpr uint8_t party_attack_perk_rank(PartyMember const& member) {
    return (member.perk_ranks >> 3) & 7;
}

constexpr uint8_t party_perk_rank(PartyMember const& member, PERK_TRACK_KIND track) {
    return track == PERK_MOVEMENT ? party_movement_perk_rank(member)
                                 : party_attack_perk_rank(member);
}

constexpr uint8_t party_unspent_perks(PartyMember const& member) {
    int remaining = member.level / 2 - party_movement_perk_rank(member) -
                    party_attack_perk_rank(member);
    return remaining > 0 ? (uint8_t)remaining : 0;
}

bool party_can_learn_perk(PartyMember const& member, PERK_TRACK_KIND track);
bool party_learn_perk(PartyMember& member, PERK_TRACK_KIND track);

// Checks level, XP toward the next level, and ranks funded by the earned milestones.
constexpr bool party_progress_valid(PartyMember const& member) {
    if(member.level < 1 || member.level > PARTY_MAX_LEVEL || (member.perk_ranks & 0xc0) ||
       party_movement_perk_rank(member) > party_perk_limit(member, PERK_MOVEMENT) ||
       party_attack_perk_rank(member) > party_perk_limit(member, PERK_ATTACK) ||
       party_movement_perk_rank(member) + party_attack_perk_rank(member) > member.level / 2)
        return false;
    return member.level == PARTY_MAX_LEVEL ? member.experience == 0
                                           : member.experience < party_experience_needed(member.level);
}

// The experience a member earns from each victory, before any perk or item changes it.
inline constexpr uint8_t PARTY_VICTORY_EXPERIENCE = 2;

constexpr uint8_t party_victory_experience(PartyMember const&) {
    return PARTY_VICTORY_EXPERIENCE;
}

// Every member's AP maximum is the same until items and perks change it.
inline constexpr uint8_t PARTY_BASE_AP = 4;

// Every member's maximum HP before level and equipment bonuses.
inline constexpr uint8_t PARTY_BASE_HP = 12;

// The maximum HP of a party member: the base, plus 2 at level 3, 2 more at level 7, and any
// equipped HP bonuses.
constexpr uint8_t party_max_hp(PartyMember const& member) {
    uint8_t base = PARTY_BASE_HP;
    switch(equipment_get(member, SLOT_ARMOR)) {
        case ITEM_LEATHER_JERKIN:
        case ITEM_RIVETED_APRON:
            base += 3;
            break;
        case ITEM_TRAVELERS_BOOTS:
            base += 4;
            break;
        case ITEM_MOONWEAVE_ROBE:
            base += 2;
            break;
        case ITEM_ASH_CLOAK:
        case ITEM_SCOUT_SANDALS:
        case ITEM_HOPPER_VEST:
            ++base;
            break;
        default:
            break;
    }
    if(equipment_get(member, SLOT_WEAPON) == ITEM_CRACKED_SABER)
        base -= 3;
    if(equipment_get(member, SLOT_RELIC) == ITEM_TESSAS_ROSETTE)
        ++base;
    if(equipment_get(member, SLOT_RELIC) == ITEM_VITAL_PENDANT)
        base += 4;
    return (uint8_t)(base + (member.level >= 3 ? 2 : 0) + (member.level >= 7 ? 2 : 0));
}

// The normal-attack damage a party member adds: 1 at level 5 and 1 more at level 9.
constexpr uint8_t party_attack_bonus(PartyMember const& member) {
    return (uint8_t)((member.level >= 5 ? 1 : 0) + (member.level >= 9 ? 1 : 0));
}

constexpr uint8_t party_max_ap(PartyMember const& member) {
    ITEM_ID relic = equipment_get(member, SLOT_RELIC);
    return PARTY_BASE_AP + (relic == ITEM_MOON_SHARD || relic == ITEM_BALANCED_HOURGLASS) +
           (equipment_get(member, SLOT_ARMOR) == ITEM_MOONWEAVE_ROBE);
}

// The Fortifying Draught and Clearbell Tea lift a member's current HP and AP above the maximum, by
// at most this much, and nothing else does. The surplus is ordinary current HP or AP: only damage
// and spending take it away, and recovery never lowers it (recover).
inline constexpr uint8_t PARTY_HP_MARGIN = 3, PARTY_AP_MARGIN = 1;

constexpr uint8_t party_hp_ceiling(PartyMember const& member) {
    return (uint8_t)(party_max_hp(member) + PARTY_HP_MARGIN);
}

constexpr uint8_t party_ap_ceiling(PartyMember const& member) {
    return (uint8_t)(party_max_ap(member) + PARTY_AP_MARGIN);
}

// The value after a recovery of `amount`: up to the maximum, and never lower than it was. A member
// at or above the maximum keeps what they have, so a heal cannot refill a lost surplus and cannot
// take one away either.
constexpr uint8_t recover(uint8_t current, uint8_t maximum, uint16_t amount) {
    if(current >= maximum)
        return current;
    return current + amount < maximum ? (uint8_t)(current + amount) : maximum;
}

// Base AP recovery after each victory, capped at the member's maximum.
inline constexpr uint8_t PARTY_VICTORY_AP = 1;

// A member at full HP and AP, level 1 with no experience, as the traveler and new recruits join.
PartyMember party_new_member(NPC_ID id, MOVEMENT_CLASS movement, ATTACK_CLASS attack);

// Adds experience to one member and processes each level it completes at once. Returns the number
// of levels gained. At the cap, the experience is discarded.
uint8_t party_gain_experience(PartyMember& member, uint8_t amount);

struct LevelUpNotice {
    uint8_t members = 0;
    bool perk_earned = false;

    void award(Party& party, uint8_t slot, uint8_t experience);
};

bool party_has_unspent_perks(Party const& party);

bool party_contains(NPC_ID id);

// The traveler leads the party and never leaves it: only the others can be dismissed.
constexpr bool party_can_dismiss(PartyMember const& member) {
    return member.id != NPC_ALDEN;
}

// Removes a companion from the party and keeps their level and perk ranks for when they rejoin. Their
// equipment returns to the party. Returns false, changing nothing, for the traveler, for an unknown
// companion and for an index past the party.
bool party_dismiss(uint8_t index);
// Adds a companion at full HP and AP with zero XP and any retained level and perks. Returns
// false, changing nothing, if the companion cannot join or if the party is full.
bool party_recruit(NPC_ID id);
// Whether every companion's saved record is empty or describes a possible member who is away.
bool companion_records_valid();
// Rejects duplicate identities, HP or AP above the member's maximum, invalid classes, and a full
// party without changing state. Successful NPC recruitment shows a blocking announcement and plays
// a jingle.
bool party_add(PartyMember member);

// Records that a flag changed value, so quests that watch it are evaluated at the next settle.
void quest_flag_changed(FLAG flag);

// Scratch state for the custom logic of a small interior, such as the plates of a puzzle. It
// lasts for one visit: every teleport and new game clears it, and a save keeps it, so a load
// resumes the visit as it was. Battles, menus, dialog and cutscenes leave it alone. Content
// decides what the bits mean, and the logic of the interior that the player is in is their only
// reader. A fact that must outlast the visit, such as a solved puzzle, takes a world flag.
#ifndef RPG_TRANSIENT_BITS
#define RPG_TRANSIENT_BITS 64
#endif
using TransientBits = FlagSet<RPG_TRANSIENT_BITS>;

// The outdoor map's discovery grid is independent of terrain handler chunks. Changing its
// dimensions or the outdoor map dimensions requires auditing the saved bit order and size.
#ifndef RPG_EXPLORE_CHUNK_WIDTH
#define RPG_EXPLORE_CHUNK_WIDTH 8
#endif
#ifndef RPG_EXPLORE_CHUNK_HEIGHT
#define RPG_EXPLORE_CHUNK_HEIGHT 8
#endif
static_assert(RPG_EXPLORE_CHUNK_WIDTH > 0 && RPG_EXPLORE_CHUNK_WIDTH <= UINT8_MAX &&
              RPG_EXPLORE_CHUNK_HEIGHT > 0 && RPG_EXPLORE_CHUNK_HEIGHT <= UINT8_MAX);
inline constexpr uint8_t EXPLORE_CHUNK_WIDTH = RPG_EXPLORE_CHUNK_WIDTH;
inline constexpr uint8_t EXPLORE_CHUNK_HEIGHT = RPG_EXPLORE_CHUNK_HEIGHT;
static_assert(OUTDOOR_WIDTH % EXPLORE_CHUNK_WIDTH == 0 &&
              OUTDOOR_HEIGHT % EXPLORE_CHUNK_HEIGHT == 0,
              "explore chunks must evenly divide the outdoor map");
inline constexpr uint8_t EXPLORE_COLUMNS = OUTDOOR_WIDTH / EXPLORE_CHUNK_WIDTH;
inline constexpr uint8_t EXPLORE_ROWS = OUTDOOR_HEIGHT / EXPLORE_CHUNK_HEIGHT;
inline constexpr uint16_t EXPLORE_CHUNK_COUNT = (uint16_t)EXPLORE_COLUMNS * EXPLORE_ROWS;
using ExploredChunks = FlagSet<EXPLORE_CHUNK_COUNT>;

constexpr uint16_t explore_chunk_index(uint8_t column, uint8_t row) {
    return (uint16_t)row * EXPLORE_COLUMNS + column;
}

struct Game {
    // The live object is AVM's saved prefix. Bump the version when its byte layout changes.
    uint8_t save_version;
    Actor player;
    uint16_t rng, gold, ticks;
    WorldFlags flags;
    uint16_t practice_timer;
    uint8_t area, level;
    Party party;
    Supplies supplies;
    MapDimensions dimensions; // Active area dimensions, cached on entry or teleport.
    TilePos previous_player_tile;
    bool can_interact;
    NpcPool npcs;
    AudioOptions options;
    // The tracked quest, or QUEST_NONE. Only an active quest is tracked; see quest.h.
    QUEST_ID selected_quest;
    // The player's own marker on the outdoor map: one more than its tile's row-major index, or
    // zero without one. It takes the tracked quest's place, so the two are never both set.
    uint16_t custom_marker;
    // The state of the current area visit. See TransientBits.
    TransientBits transient_bits;
    ExploredChunks explored;

    bool get_flag(FLAG flag) const {
        return flags.get_flag(flag);
    }

    // Mutators notify quests only when they change a flag, so no-op writes cost nothing.
    void set_flag(FLAG flag) {
        if(flags.set_flag(flag))
            quest_flag_changed(flag);
    }

    void clear_flag(FLAG flag) {
        if(flags.clear_flag(flag))
            quest_flag_changed(flag);
    }

    void toggle_flag(FLAG flag) {
        if(flags.toggle_flag(flag))
            quest_flag_changed(flag);
    }

    bool player_is_on_tile(TilePos tile) const;

    template <TilePos POS> bool player_is_on_tile() const {
        return POS.area == area && dimensions.pixel_bounds(player.x, player.y) &&
               ((player.x + FOOT_CENTER_X) >> TILE_SHIFT) == POS.x &&
               ((player.y + FOOT_CENTER_Y) >> TILE_SHIFT) == POS.y;
    }

    bool player_is_in_region(TileRegion region) const;

    void discover_player_chunks();
};

extern Game game;
extern bool save_exists;

inline constexpr uint16_t SAVE_BYTES = sizeof(Game);

struct Area {
    uint8_t width, height;
    uint8_t chunk_columns, chunk_rows;
    uint8_t const PROGMEM* tiles;
    PixelPos spawn;
};

static_assert(sizeof(Area::width) == 1 && sizeof(Area::height) == 1 &&
                  sizeof(Area::chunk_columns) == 1 && sizeof(Area::chunk_rows) == 1,
              "8-bit logical and chunk-grid dimensions");
static_assert(sizeof(Actor::x) == 2 && sizeof(Actor::y) == 2 && sizeof(Camera::x) == 2 &&
                  sizeof(Camera::y) == 2,
              "16-bit actor and camera pixels");

Area const PROGMEM* world_area(uint8_t id);
#if !defined(RPG_AVM) || defined(RPG_FIXTURE_MAPS)
// Tests substitute a map for an area. The replacement keeps the generated dimensions, which size
// the chunk tables. A null area restores the generated map.
void world_area_override(uint8_t id, Area const PROGMEM* area);
#endif
void reload_tile_window(TileCache& cache, uint8_t const PROGMEM* tiles, MapDimensions dimensions,
                        Camera camera);
// Any collision at all makes a tile solid for NPCs, navigation and cached reads.
bool tile_solid(uint8_t tile);
// Sixteen triangles: four per 8x8 quadrant (top-left, top-right, bottom-left,
// bottom-right), each nibble ordered north, east, south, west. Player movement only.
uint16_t tile_collision(uint8_t tile);
// The AMBIENT_CLASS of a tile in the active area's tileset.
uint8_t tile_ambient(uint8_t tile);
#ifndef RPG_AVM
// Host tests read the classes of tilesets that no area draws with.
uint8_t tileset_tile_ambient(uint8_t tileset, uint8_t tile);
#endif
bool collision_pixel_solid(uint16_t mask, uint8_t x, uint8_t y);
#ifndef RPG_AVM
// Host tests substitute masks for tiles that the shipped tileset does not use.
void tile_collision_override(uint8_t tile, uint16_t mask);
void tile_collision_reset();
#endif
bool tile_portal(uint8_t tile);
// Wrong-area and out-of-window reads return the solid TILE_OUTSIDE sentinel.
uint8_t cached_tile(TilePos p);
uint8_t cached_tile(uint8_t x, uint8_t y);
bool terrain_clear(uint16_t x, uint16_t y);
// One pixel of a step, from a footprint already known clear: checks only the tiles it enters.
bool terrain_step_clear(uint16_t x, uint16_t y, DIRECTION dir);
// Player foot box against collision masks. Full tiles block the whole box.
bool player_terrain_clear(uint16_t x, uint16_t y);
// The same for the player where they stand, remembered until they move or the terrain changes.
bool player_stands_clear();
// Records that the player stands clear of terrain, as a checked step leaves them.
void player_remember_clear();
// Bit i is set when terrain fills pixel i of the line that a one-pixel step in dir to (x, y)
// newly covers: the right or left column of the foot box there for east and west steps, and the
// bottom or top row for south and north steps. (x, y) must lie within the map.
uint8_t player_step_edge(uint16_t x, uint16_t y, DIRECTION dir);
void reload_tile_cache();
// Exploration takes back the runtime workspace after a battle: it rebuilds the camera and tile window
// from the world assets and persistent flags, and invalidates every cached collision answer.
void world_reclaim_workspace();
bool update_visible_world(uint8_t pressed = 0, bool simulate = true);
// Whether that update holds the traveler still for the frame (hold_player, chunk.h).
bool player_held();
// Places the player in an area and resets its NPCs. The visible world is stale until
// update_visible_world runs. Returns false, placing nothing, for an unknown area.
bool world_place(uint8_t area, uint16_t x, uint16_t y, DIRECTION facing);
// The same for a loaded game, which keeps its saved position and NPC pool.
bool world_resume();
// world_place followed by update_visible_world.
void world_enter(uint8_t area, uint16_t x, uint16_t y, DIRECTION facing);
uint16_t rng_next();
// Starts a new game at the outdoor spawn. The visible world is stale until
// update_visible_world runs.
void game_start();
// game_start followed by update_visible_world.
void game_new();

// A counter sets this during dispatch to the stock of its shop (SHOP_STOCK_* in shop.h), and zero
// means no shop. Exploration clears it before opening the modal.
extern uint8_t shop_requested;

// Content hooks of the story, defined in src/logic/story.cpp.
// Runs after the dialog stage of every simulated frame; it may show blocking dialog.
void story_update();
// The player must choose the traveler's classes before exploration continues.
bool story_class_choice_due();
void story_choose_classes(MOVEMENT_CLASS movement, ATTACK_CLASS attack);
// The pause items that the story has not unlocked yet, one bit per PAUSE_ITEM.
uint16_t story_locked_menu_items();

// The scripted scenes. src/logic/cutscenes.h declares their scripts.
enum CUTSCENE : uint8_t {
    CUTSCENE_NONE,
    CUTSCENE_OPENING,
    CUTSCENE_MINE_MARK,
    CUTSCENE_RUIN_SLIME,
    CUTSCENE_RUBBING, // Alden copies a burned mark, wherever the traveler stands on it.
    CUTSCENE_FORGING, // Ulf forges the fang at the smithy's anvil.
    CUTSCENE_BRIDGE,
    CUTSCENE_CROSSING,
    CUTSCENE_GIANT,
    CUTSCENE_MADNESS,
    CUTSCENE_KING_SLIME,
    CUTSCENE_BREAKOUT,
    CUTSCENE_SLIME_AGAIN,    // Malrec tries for a dragon at Venlor.
    CUTSCENE_COPIES_TAKEN,   // Anselm takes the copies from his desk to the abbot.
    CUTSCENE_CHAINS_DESCENT, // The cage carries the traveler down the quarry lift.
    CUTSCENE_CHAINS_REUNION, // Marit is freed, and rides up to her brother.
    CUTSCENE_MIRROR,         // The girl in the glass steps out of the old house's mirror.
    CUTSCENE_MOON_HUNT,      // Wolves circle a trader's wagon on the south road.
    CUTSCENE_FORD,           // Pulling the rod out of the stones brings up a snake and a slime.
    CUTSCENE_FORD_BITE,      // Something drags Hamlin's rod away upstream.
    CUTSCENE_FORD_WITNESS,   // Piers shows where the rod stuck.
    CUTSCENE_BRIAR,          // A spider drops from the orchard's branches.
    CUTSCENE_BELL,          // A knight's ghost rises from the oldest grave, and his guard with him.
    CUTSCENE_BELL_FAREWELL, // The ghost salutes the traveler and fades.
    CUTSCENE_KNIGHT,        // The armor in the gatehouse armory steps out, bows and draws.
    CUTSCENE_KNIGHT_DOWN,   // The armor's visor lifts to a wisp of blue fire, and it falls quiet.
    CUTSCENE_HOUR,          // The bakery is stopped mid-word, and an imp runs out with a hourglass.
    CUTSCENE_HOUR_FIGHT,    // The wall of clocks is shaken, and the imp and its cousin fall out.
    CUTSCENE_HOUR_RESTORED, // The hour is out: Hesper finishes her word and the oven starts.
    CUTSCENE_SHIP, // Fog closes in on the headland shore, and a ghost captain's crew comes out.
    CUTSCENE_SHIP_FAREWELL,
    CUTSCENE_RAT_RAMPAGE,
    CUTSCENE_SEAL_ARRIVAL,
    CUTSCENE_CROSSING_AFTER,
    CUTSCENE_FAMILIAR_ESCAPE, // Malrec's rat sneezes and bolts from his place of custody.
    CUTSCENE_FAMILIAR_NEST,   // The rat calls two giant rats in Eliza's bedroom.
    CUTSCENE_FAMILIAR_AFTER,  // The rat falls asleep on its nest.
    CUTSCENE_PRACTICE,        // Malrec practices, and the creatures that were beaten return.
    CUTSCENE_ROSE_HOUSE,      // A scarecrow sits at the weaver's loom.
    CUTSCENE_ROSE_FIELD,      // Pettifer trades himself and Agnes for three wolves.
    CUTSCENE_ROSE_ACT,        // The vanishing act, as it was played thirty years ago.
    CUTSCENE_ROSE_AGNES,      // Agnes is found, and taken again.
    CUTSCENE_ROSE_FINALE,     // Agnes takes her name back before the town.
    CUTSCENE_ROSE_AFTER,      // Pettifer is led away, and Agnes leaves the hat.
    CUTSCENE_BERTRAM_TALE,    // Sir Bertram tells the inn about the terror of the tarn.
    CUTSCENE_BERTRAM_FALL,    // How he really fared at the site of the cave the scene plays in.
    CUTSCENE_BERTRAM_LUNCH,   // Linnet takes her hood down on the shore.
    CUTSCENE_BERTRAM_VERSE,   // The beast knocks him out of his coat.
    CUTSCENE_BERTRAM_STORY,   // He hits it with his own plaque.
    CUTSCENE_BERTRAM_TRUTH,   // He tells the inn what happened.
    CUTSCENE_BURGLAR_VISIT,   // Somebody brings Voss a boot in the night.
    CUTSCENE_BURGLAR_WATCH,   // Bess walks past three people who are watching for a burglar.
    CUTSCENE_BURGLAR_DINNER,  // A sack of meat lands beside Bess's handcart.
    CUTSCENE_BURGLAR_CART,    // She asks the traveler to tea.
    CUTSCENE_BURGLAR_FLOOD,   // Who emptied the strongroom in the flood winter.
    CUTSCENE_BURGLAR_PAID,    // Osbert pays for his burglar, and puts his hood up.
    CUTSCENE_BURGLAR_CAUGHT,  // Voss comes for him.
    CUTSCENE_BURGLAR_ROUNDS   // Osbert gives everything back, door by door.
};
// The cutscene that must play before exploration goes on, or CUTSCENE_NONE. It is asked after a
// title screen or a load, while the screen is black, and after each exploration frame.
CUTSCENE story_cutscene_due();
// A cutscene has played, or been skipped, and the world is whole again: the story records it. This
// is where a scene's facts are set, because the scene itself leaves the saved game alone.
void story_cutscene_played(CUTSCENE scene);
// Plays a cutscene, and does nothing for CUTSCENE_NONE. The screen must be black, and the cutscene
// leaves it black. It borrows the runtime workspace and restores the player's view, so the caller
// prepares the world afterwards. Call it from a shallow frame, never from a handler or from
// story_update: a cutscene stacks its script and dialog on top of its caller.
void cutscene_play(CUTSCENE scene);
// While a cutscene plays, draws its scene as dialog's background, with `covered` rows under the
// panel, and returns true. Otherwise it draws nothing and returns false.
bool cutscene_render_background(uint8_t covered);

// Returns true when the update teleported the player, so the area changed.
bool game_update(uint8_t held, uint8_t pressed = 0);
bool actor_move(Actor* actor, DIRECTION dir, uint8_t pixels);
void discover_player_position();
// Player walking speed, in pixels per frame.
inline constexpr uint8_t PLAYER_PIXELS_PER_FRAME = 1;
// A blocked step is passed by sidestepping this many pixels or fewer.
inline constexpr uint8_t CORNER_ASSIST_PIXELS = 6;
// Maximum change in the rendered directional camera offset per axis in one exploration frame.
inline constexpr int8_t CAMERA_OFFSET_STEP = 1;
// Frame the player and the current look-ahead in the uncovered viewport, clamped to the map.
Camera game_camera(uint8_t view_height = 64);
void render_battle_result(bool victory, uint8_t gold_gained);
void render_duel_result(bool won, bool bout);
void render_battle_offer(uint8_t attack, uint8_t attack_rows, bool swap, uint8_t choice,
                         bool at_bottom);
void render_level_up_notice(char const PROGMEM* title, LevelUpNotice notice);

// Block until acknowledged with A or B, then return true.
bool dialog_show(char const PROGMEM* words);
// Show the speaker's name in a left-aligned panel above the dialog. An ID with a portrait also
// shows it in a tab above the panel's left end, with the name beside it.
// NPC_NONE and unknown IDs use the unnamed overlay.
bool dialog_show(NPC_ID id, char const PROGMEM* words);
// Announce a successful recruitment with a jingle; called by party_add after updating the party.
void party_joined(NPC_ID id);
// Wrap/page the question, then return A = yes or B = no. NPC_NONE and unknown IDs use the unnamed
// overlay, as dialog_show does.
bool dialog_ask(char const PROGMEM* question);
bool dialog_ask(NPC_ID id, char const PROGMEM* question);
// Show 2–255 single-line options. Return the zero-based choice, or 255 for B when allowed.
uint8_t dialog_options_ex(char const PROGMEM* const PROGMEM* options, uint8_t count,
                          bool allow_back = true);
// The same, with the speaker's name and portrait above the options, as dialog_show draws them.
uint8_t dialog_options_ex(NPC_ID speaker, char const PROGMEM* const PROGMEM* options, uint8_t count,
                          bool allow_back);

namespace dialog_detail {

template<unsigned Size>
struct DialogLabel {
    char text[Size];

    constexpr DialogLabel(char const (&label)[Size]) : text{} {
        for(unsigned i = 0; i < Size; ++i)
            text[i] = label[i];
    }
};

template<DialogLabel Label, typename Indices = std::make_index_sequence<sizeof(Label.text)>>
struct DialogLabelStorage;

template<DialogLabel Label, std::size_t... I>
struct DialogLabelStorage<Label, std::index_sequence<I...>> {
    static constexpr char PROGMEM TEXT[] = {Label.text[I]...};
};

template<bool AllowBack, DialogLabel... Labels>
uint8_t choose() {
    static_assert(sizeof...(Labels) >= 2 && sizeof...(Labels) <= 255);
    static constexpr char const PROGMEM* const PROGMEM OPTIONS[] = {
        DialogLabelStorage<Labels>::TEXT...,
    };
    return dialog_options_ex(OPTIONS, sizeof...(Labels), AllowBack);
}

} // namespace dialog_detail

template<dialog_detail::DialogLabel... Labels>
uint8_t dialog_options() {
    return dialog_detail::choose<true, Labels...>();
}

template<dialog_detail::DialogLabel... Labels>
uint8_t dialog_options_noback() {
    return dialog_detail::choose<false, Labels...>();
}

inline constexpr uint8_t DIALOG_OPTION_ROWS = 3;
void render_dialog_options(char const PROGMEM* const* rows, uint8_t count, uint8_t selected,
                           uint8_t baseline, bool above, bool below, bool allow_back);
// A question's A "Yes" and B "No" buttons, right-aligned on `baseline` like the option footer.
void render_dialog_answers(int16_t baseline);
// The leftmost column that those buttons cover.
uint8_t dialog_answers_left();
// Validate the loaded live object before using saved world or quest state.
bool save_valid();
// Validate the save and rebuild the player's transient state.
bool save_restore();
// Rendering may shrink the world viewport without changing Game or reloading tiles.
void rpg_render_world(uint8_t covered = 0);
// Draws and presents exploration, clearing the buffer for the next frame.
void rpg_present_exploration();
// The terrain of the area in game.area with the effects that lie on it, from the tile window, for
// a view `height` rows tall; and the birds that fly over an outdoor area. Cutscenes draw their
// scenes with these and add their own actors in between.
void rpg_render_terrain(Camera camera, uint8_t height);
void rpg_render_sky(Camera camera);
// Shared by the ford in exploration and the boat prop in its scene.
void render_boat(int16_t x, int16_t y);
// While a battle runs, draws its board as dialog's background and returns true. Otherwise it draws
// nothing and returns false.
bool battle_render_background();
extern bool dialog_panel_open;
// Non-dialog screens close the retained panel before taking over. Blocks through the animation.
void dialog_close();
// Eight 20 ms steps per half, using flash-resident ordered-dither erase masks.
inline constexpr uint8_t FADE_STEPS = 8;
// Black coverage over the picture, without presenting it: none at step 0, all at FADE_STEPS.
void draw_fade(uint8_t step);
void show_fade(uint8_t step);
void fade_to_black();
// Fades the world out, unless it already has: a screen that follows another at once begins from
// black, so a battle that starts after a scene, or a scene after a battle, fades nothing twice.
void fade_world_out();
// Requires the destination cache, tiles and actors to be ready. Consumes transition button presses.
// A caller that knows a scene or a battle follows at once leaves the world hidden instead, and
// that screen begins from black. The exploration loop reveals a world that nothing took.
void fade_world_in();
// Whether the world has faded out and not yet faded back in, and a note that the screen is black
// and the world not on it, as a scene leaves it.
bool world_hidden();
void world_hide();
// One frame of the title screen. `ticks` counts frames and wraps at TITLE_CYCLE.
void render_title(uint16_t ticks, uint8_t fade = 0);
void render_pre_title(uint8_t step);

enum PAUSE_ITEM : uint8_t {
    PAUSE_RESUME,
    PAUSE_SAVE,
    PAUSE_PARTY,
    PAUSE_SUPPLIES,
    PAUSE_JOURNAL,
    PAUSE_MAP,
    PAUSE_JUKEBOX,
    PAUSE_AUDIO,
    PAUSE_PASS,
    PAUSE_LOAD,
    PAUSE_NEW_GAME,
    PAUSE_ITEM_COUNT
};

enum MENU_EXIT : uint8_t {
    MENU_RESUME,
    MENU_LOAD,
    MENU_AUDIO,
    MENU_JUKEBOX,
    MENU_PARTY,
    MENU_SUPPLIES,
    MENU_JOURNAL,
    MENU_MAP,
    MENU_PASS,
    MENU_NEW_GAME
};

constexpr bool menu_opens_screen(MENU_EXIT action) {
    return action >= MENU_AUDIO && action <= MENU_MAP;
}

enum PLAY_EXIT : uint8_t {
    PLAY_CONTINUE,
    PLAY_GAME_OVER,
    PLAY_LOAD,
    PLAY_NEW_GAME,
    PLAY_DUEL_LOST // A duel lost: the world goes on. Only battle_show returns it.
};

constexpr PLAY_EXIT menu_play_exit(MENU_EXIT action) {
    return action == MENU_LOAD       ? PLAY_LOAD
           : action == MENU_NEW_GAME ? PLAY_NEW_GAME
                                     : PLAY_CONTINUE;
}

enum OPTION_ITEM : uint8_t { OPTION_ENABLE, OPTION_MUSIC, OPTION_SFX, OPTION_ITEM_COUNT };

inline constexpr uint8_t AUDIO_WIDTH = 88;

struct BattleScreen;
void render_battle(BattleScreen const& screen);
struct PauseMenuView;
uint8_t menu_width(PauseMenuView const& view);
void render_menu(uint8_t revealed, uint8_t width, PauseMenuView const& view, MENU_EXIT action,
                 BattleScreen const* battle = nullptr);
void render_confirmation(char const PROGMEM* title, bool can_cancel = true);
void render_cutscene_skip();
// The lines of a caption: where each starts in the words, and its left edge on the screen. The last
// start is the end of the words.
inline constexpr uint8_t CAPTION_LINES = 4;

struct CaptionLayout {
    uint8_t starts[CAPTION_LINES + 1];
    uint8_t left[CAPTION_LINES];
    uint8_t count;
};

// Wraps words into lines of about the same length, each centered. It measures them several times,
// which takes much of a frame, so a caption is laid out once.
void layout_cutscene_caption(char const PROGMEM* words, CaptionLayout& layout);
void render_cutscene_caption(char const PROGMEM* words, CaptionLayout const& layout);
void render_formation_banner(int16_t x, bool at_bottom, char const PROGMEM* action, bool selected);
void render_audio(uint8_t revealed, OPTION_ITEM selection, bool closing,
                  BattleScreen const* battle = nullptr);
uint8_t option_level(OPTION_ITEM item);
void option_toggle_audio();
void option_adjust(OPTION_ITEM item, bool increase);
inline constexpr uint8_t PARTY_WIDTH = 128;
struct PartyUi;
// Draws the Party panel for the page in `ui`, sliding in or out at `revealed` pixels.
void render_party(uint8_t revealed, bool closing, PartyUi const& ui);
// Measures the open detail page's description, so its scroll limits are known. Call it when a
// press opens a detail page.
void party_layout(PartyUi& ui);
struct JournalView;
// Fills the detail view's wrapped summary for a quest, after its name has been chosen.
void journal_open(JournalView& view, QUEST_ID id);
// Measures the positions of the detail view's text. It runs when the view opens and when tracking
// changes, so the frame draws without measuring.
void render_journal(uint8_t revealed, bool closing, JournalView const& view);

void input_sync();
uint8_t input_held();
uint8_t input_pressed();
// Like input_pressed, for a menu that reads once a frame: a held Up or Down is reported again
// after a short delay, and then at a steady rate. input_menu_repeated says that the last call
// reported such a repeat, so a menu can skip the sound of a cursor that is stopped at an edge.
uint8_t input_menu_pressed();
bool input_menu_repeated();
void input_wait_release(uint8_t mask = BTN_ALL);
uint8_t input_wait_press(uint8_t mask = BTN_ALL);
void input_wait_frame();

void title_screen();
void pre_title_screen();
PLAY_EXIT explore();
// Prepares the world behind a black screen and fades it in with the area's song.
void reveal_exploration();
// Return to the caller before opening Audio/Party or performing an action, keeping modal frames
// shallow.
MENU_EXIT menu_screen(BattleScreen const* battle = nullptr, PAUSE_ITEM initial = PAUSE_RESUME);
void audio_screen(BattleScreen const* battle = nullptr);
void party_screen();
void journal_screen();
// Shows the waiting quest panels, then the level-up notice that their rewards earned.
void show_quest_updates();
void map_screen();
void class_choice_screen();
struct WorldMapView;
void render_world_map(WorldMapView const& view, uint8_t ticks, bool markers = true);
void transition_world_map(WorldMapView const& view, uint8_t ticks, bool closing);
// The Map screen's popup (world_map.h). Its three rows are those of a placed marker.
void render_map_popup(uint8_t rows, uint8_t choice, bool at_bottom);
// The Map screen's tiles: the overview of the outdoor map, one for each explore chunk, row by row,
// then the fog tiles. The fog table gives the fog tile of each pattern of charted neighbors,
// counted from the plain one.
extern uint8_t const PROGMEM WORLD_MAP_SPRITE[];
extern uint8_t const PROGMEM WORLD_MAP_FOG_TILES[];
void game_save();
bool game_load();

extern uint8_t const PROGMEM TILE_SPRITES[];
// The sprite sheet of a tileset. Each area draws with the tileset from area_tileset(). After the
// atlas frames it holds the compact wind variants.
uint8_t const PROGMEM* tileset_sprites(uint8_t tileset);
// The sheet that draws a tileset's atlas frames in one phase of the tile cycle. Phase 0 is
// tileset_sprites(). Selecting the sheet is the whole cost of the animation.
uint8_t const PROGMEM* tileset_phase_sprites(uint8_t tileset, uint8_t phase);
// The overlay's frames in one phase of the tile cycle, overlay16.png and its phase layers: 16x16
// plus-mask frames that overlay.h names.
uint8_t const PROGMEM* overlay_phase_sprites(uint8_t phase);
extern uint8_t const PROGMEM ACTOR_SPRITES[];
extern uint8_t const PROGMEM BOSS_SPRITES[];
extern uint8_t const PROGMEM BREATH_SPRITES[];
// Static NPC images, npc_static.png: 16x16 plus-mask frames that npc_static.tsx names.
extern uint8_t const PROGMEM NPC_STATIC_SPRITES[];
// 32x32 NPC faces, two frames per NPC_ID: frame NPC_ID * 2 is the mouth closed, +1 the mouth open.
extern uint8_t const PROGMEM FACE_SPRITES[];
// One byte per NPC_ID: nonzero when the ID has a portrait. An all-black row of faces32.png has
// none.
extern uint16_t const PROGMEM FACE_ROW_COUNT;
extern uint8_t const PROGMEM FACE_PRESENT[];
// 7x7 dialog prompt indicators: the A button filled and outlined (0, 1), and a down arrow
// high and low (2, 3).
inline constexpr uint8_t PROMPT_FRAME_COUNT = 4;
inline constexpr uint8_t PROMPT_SIZE = 7;
// A waiting indicator changes between its two frames this often.
inline constexpr uint8_t PROMPT_BLINK_FRAMES = 25;
extern uint8_t const PROGMEM PROMPT_SPRITES[];
// The ambient creatures and effects, ambient16.png: 16x16 plus-mask frames that ambient.h names.
extern uint8_t const PROGMEM AMBIENT_SPRITES[];
// The tracked objective arrow, quest_arrows9.png, in NW, N, NE, W, E, SW, S, SE order.
inline constexpr uint8_t QUEST_ARROW_SIZE = 9, QUEST_ARROW_FRAMES = 8;
extern uint8_t const PROGMEM QUEST_ARROW_SPRITES[];
// The title screen: the whole 128x64 background picture, the game's name as one plus-mask
// sprite, and title16.png's 16x16 plus-mask frames that title.h names.
extern uint8_t const PROGMEM TITLE_SCENE[];
extern uint8_t const PROGMEM TITLE_LOGO[];
extern uint8_t const PROGMEM TITLE_SPRITES[];
// The title's foreground layers, plus-mask sprites drawn over the background. A pine is a sheet
// of bands eight rows high, top band first; the rock is one frame.
extern uint8_t const PROGMEM TITLE_PINE_SMALL[];
extern uint8_t const PROGMEM TITLE_PINE_LEFT[];
extern uint8_t const PROGMEM TITLE_PINE_RIGHT[];
extern uint8_t const PROGMEM TITLE_ROCK[];
// The battle cursor: 22x22 plus-mask frames, one per dash phase. The generated sheet asserts the
// count.
inline constexpr uint8_t CURSOR_FRAME_COUNT = 4;
extern uint8_t const PROGMEM CURSOR_SPRITES[];
// The battle destination markers in battle_targets16.png. Frames 0 to 3 are the movement diamond,
// and frames 4 to 7 are the attack brackets. A marker shows its base plus the cursor's phase, so
// every marker pulses with the cursor. The generated sheet asserts the layout.
inline constexpr uint8_t BATTLE_TARGET_FRAMES = 4;
inline constexpr uint8_t BATTLE_TARGET_MOVE = 0;
inline constexpr uint8_t BATTLE_TARGET_ATTACK = 4;
static_assert(BATTLE_TARGET_FRAMES == CURSOR_FRAME_COUNT, "markers pulse with the cursor's phases");

constexpr uint8_t battle_target_frame(uint8_t base, uint8_t phase) {
    return (uint8_t)(base + phase % BATTLE_TARGET_FRAMES);
}

extern uint8_t const PROGMEM BATTLE_TARGET_SPRITES[];
// The archer's arrow in flight, battle_arrows16.png: one 16x16 plus-mask frame per DIRECTION, so a
// direction is its own frame index. The generated sheet asserts the count.
inline constexpr uint8_t BATTLE_ARROW_FRAMES = 4;
extern uint8_t const PROGMEM BATTLE_ARROW_SPRITES[];
// Contact frames in attack-class order, followed by projectile, focus, and burst frames.
inline constexpr uint8_t BATTLE_FX_FRAMES = ATTACK_CLASS_COUNT + 5;
extern uint8_t const PROGMEM BATTLE_FX[];
// The damage indicators, battle_damage16.png: centered 16x16 plus-mask frames for 1 to 99 HP lost.
// The last burst represents all losses of 99 HP or more.
inline constexpr uint8_t BATTLE_DAMAGE_FRAMES = 99;

constexpr uint8_t battle_damage_frame(uint8_t lost) {
    return (uint8_t)((lost > BATTLE_DAMAGE_FRAMES ? BATTLE_DAMAGE_FRAMES : lost) - 1);
}

extern uint8_t const PROGMEM BATTLE_DAMAGE_SPRITES[];

#endif
