#ifndef RUNTIME_WORKSPACE_H
#define RUNTIME_WORKSPACE_H

#include "battle_ai.h"
#include "companions.h"
#include "cutscene_stage.h"
#include "npc_types.h"
#include "overlay.h"
#include "quest.h"
#include "world_types.h"

#include <stddef.h>

// One block of guest RAM serves exploration, battle and cutscenes, and only one of them is active
// at a time.
// Exploration owns it normally. After the world fades out, battle takes it for its screen and AI.
// On return, exploration rebuilds its caches, quest notices, and companion routes. Companion sprites
// and their current steps live separately so they are available for fades and cutscene continuity.

// One entry of an NPC stage's admission list: the identity, its home, and its priority.
struct NpcCandidate {
    NPC_ID id;
    TilePos site;
    uint8_t priority;
};

// The foot position that last passed player_terrain_clear. Its answer holds only until a tile edit,
// a reload that discards edits, or a change of area or position.
struct FootCache {
    uint16_t x, y;
    uint8_t area;
    bool known;
    bool tiles_edited; // A tile edit since the last reload, which discards the edit.
};

// A function that runs one chunk's handlers for one stage.
using ChunkFunction = void (*)();

// The most chunks with a handler for one stage that any cache window can intersect. The window is
// 11x7 tiles and chunks are 8x4, so it touches at most nine chunks, and the authored handlers fill
// at most five of them. chunk_dispatch.cpp checks that they never fill more than this.
inline constexpr uint8_t CHUNK_PLAN_CAPACITY = 6;

// One stage's chunks within a window, in chunk order: each is the distance in the area's chunk
// table from the window's first chunk.
struct ChunkStageList {
    uint8_t count;
    uint8_t offset[CHUNK_PLAN_CAPACITY];
};

// The chunks of one cache window that have a handler, per stage. A walk reruns the same window
// every frame until the camera crosses a tile, so the window is resolved against the chunk tables
// once and each stage then visits its list. The lists hold nothing the chunk tables do not, so
// they can be dropped at any time: area 0 marks them as empty.
struct ChunkPlan {
    // The cache window the lists were built for: the area and the cache origin.
    uint8_t area, left, top;
    // The chunks that window intersects: the first one's column and row, and whether the window
    // reaches a third column and a third row. A different origin often intersects the same chunks.
    uint8_t chunk_left, chunk_top, extent;
    // The first of those chunks in the stages' chunk tables, which hold every area's chunks.
    uint16_t first;
    ChunkStageList stage[4];
};

struct CameraAxis {
    int16_t offset;
    int8_t velocity;
    uint8_t hold;
};

struct CameraFollow {
    CameraAxis x, y;
    DIRECTION direction;
    uint8_t steps;
};

inline constexpr uint8_t CAMERA_CONFIRM_STEPS = 4;

inline constexpr uint8_t COMPANION_SEARCH_LIMIT = 28;
inline constexpr uint8_t COMPANION_SEARCH_STRIDE = 16;

struct CompanionSearch {
    struct Grid {
        static constexpr uint8_t CELL_COUNT = CACHE_WIDTH * CACHE_HEIGHT;
        // Mark blocked tiles as visited too. Only traversable tiles have parents.
        FlagSet<CELL_COUNT> visited;
        uint8_t parents[(CELL_COUNT + 3) / 4];

        uint8_t parent_direction(uint8_t cell) const {
            return (uint8_t)((parents[cell >> 2] >> ((cell & 3) * 2)) & 3);
        }

        void set_parent(uint8_t cell, uint8_t direction) {
            // The grid starts clear, and the search reaches each tile only once.
            parents[cell >> 2] |= (uint8_t)(direction << ((cell & 3) * 2));
        }
    };

    TilePos want;
    uint8_t slot, origin_x, origin_y;
    uint8_t head, tail, direction, distance;
    Grid grid;
    uint8_t queue[COMPANION_SEARCH_LIMIT];
};

struct CompanionRoute {
    uint8_t length;
    uint8_t steps[COMPANION_SEARCH_LIMIT / 4];
};

struct CompanionRouting {
    CompanionSearch search;
    CompanionRoute routes[COMPANION_CAPACITY];
    CompanionExclusionMap exclusions;
    uint8_t last_cache_x, last_cache_y;
    bool cache_has_exclusion;

    void reset() {
        search.slot = 0;
        for(auto& route : routes)
            route.length = 0;
        last_cache_x = last_cache_y = UINT8_MAX;
    }
};

// Camera and tile window come first for the renderer and device tests. The following quest and
// companion caches use program pointers, which are wider on the host.
struct ExplorationWorkspace {
    Camera camera;
    TileCache cache;
    NpcCandidate candidates[NPC_CAPACITY];
    uint8_t candidate_count;
    FootCache foot;
    ChunkPlan plan;
    // The area whose tiles the window holds, or 0 when the window must be loaded. The window is
    // exactly the assets' tiles at its origin, until a tile edit or a battle changes it.
    uint8_t tile_area;
    // Whether the latest world update ended in the traveler's defeat; see hazard.h.
    bool defeat_struck;
    // The overlay of the latest tile pass.
    TileOverlay overlay;
    // The last exploration present cleared the framebuffer, and no world redraw has followed.
    bool exploration_buffer_clear;
    CameraFollow follow;
    QuestWorkspace quest;
    CompanionRouting companions;
};

// Each ply keeps its alpha and the next and end indices of its ordered actions in the shared action
// stack. A ply's beta is its parent's alpha, negated.
struct SearchPly {
    int16_t alpha;
    uint8_t next, end;
};

struct BattleScreen {
    struct Cursor {
        uint8_t cell;
        int16_t x, y; // Rendered cursor in subpixel units.
        uint8_t phase, frames;
    };

    BattleState state;
    Cursor cursor;
    // One unit can draw at a pixel offset during a move or a lunge.
    uint8_t mover;
    int8_t mover_dx, mover_dy;
    uint8_t motion;
    uint8_t flashing; // One bit per unit.
    uint8_t damage[BATTLE_UNIT_CAPACITY];
    // The previous cells anchor the animation for forced movement and formation swaps.
    uint8_t origin[BATTLE_UNIT_CAPACITY];
    uint8_t slide;
    uint8_t actor, victim, attack;
    BATTLE_ATTACK_CHOICE choice;
    char attack_banner[40];
    uint8_t banner_width, banner_y;
    uint8_t ticks; // Walk and flash animations take turns using this clock.
    uint8_t offer_cell, offer_choice, offer_rows;
};

struct BattleWorkspace {
    // The children of ply k are built in ply_state[k], whether they are expanded or scored as leaves.
    BattleState ply_state[BATTLE_AI_DEPTH];
    SearchPly plies[BATTLE_AI_DEPTH];
    // Each ply's killer: the last move that cut a node off at that ply.
    uint8_t killers[BATTLE_AI_DEPTH];
    // Shared scratch for action lists. While the enemy's search runs it is the search's action stack;
    // between searches, battle_can_act, the battle screen's destination markers, and the greedy choice
    // list actions here briefly. No list here survives a call into another of those users.
    uint8_t action_scratch[BATTLE_ACTION_SCRATCH_CAPACITY];
    uint8_t order_rows[3 * BATTLE_ROWS];
    BattleScreen screen;
};

union RuntimeWorkspace {
    ExplorationWorkspace explore;
    BattleWorkspace battle;
    CutsceneStage cutscene;
};

extern RuntimeWorkspace runtime_workspace;

// Start the exploration member after another mode releases the union. Callers rebuild their caches.
void resume_exploration_workspace();

// Names for the members. A constexpr reference is an address constant, so each name costs no RAM and
// no loads beyond the member's own.
inline constexpr TileCache& cache = runtime_workspace.explore.cache;
inline constexpr Camera& camera = runtime_workspace.explore.camera;
inline constexpr CameraFollow& camera_follow = runtime_workspace.explore.follow;
inline constexpr NpcCandidate (&candidates)[NPC_CAPACITY] = runtime_workspace.explore.candidates;
inline constexpr uint8_t& candidate_count = runtime_workspace.explore.candidate_count;
inline constexpr FootCache& foot_cache = runtime_workspace.explore.foot;
inline constexpr ChunkPlan& chunk_plan = runtime_workspace.explore.plan;
inline constexpr uint8_t& tile_area = runtime_workspace.explore.tile_area;
inline constexpr bool& defeat_struck = runtime_workspace.explore.defeat_struck;
inline constexpr TileOverlay& tile_overlay = runtime_workspace.explore.overlay;
inline constexpr bool& exploration_buffer_clear = runtime_workspace.explore.exploration_buffer_clear;
inline constexpr QuestWorkspace& quest_workspace = runtime_workspace.explore.quest;
inline constexpr BattleState (&ply_state)[BATTLE_AI_DEPTH] = runtime_workspace.battle.ply_state;
inline constexpr SearchPly (&plies)[BATTLE_AI_DEPTH] = runtime_workspace.battle.plies;
inline constexpr uint8_t (&killers)[BATTLE_AI_DEPTH] = runtime_workspace.battle.killers;
inline constexpr uint8_t (&battle_action_scratch)[BATTLE_ACTION_SCRATCH_CAPACITY] =
    runtime_workspace.battle.action_scratch;

static_assert(offsetof(CutsceneStage, cache) ==
                  offsetof(ExplorationWorkspace, cache),
              "the world renderer draws a cutscene from the same tile window");
#ifdef RPG_AVM
static_assert(offsetof(BattleWorkspace, screen) == 270, "the battle search has a fixed capacity");
static_assert(sizeof(BattleScreen) == 118, "byte-sized battle screen state");
static_assert(sizeof(ChunkPlan) == 8 + 4 * (1 + CHUNK_PLAN_CAPACITY), "byte-sized plan entries");
static_assert(sizeof(QuestWorkspace) == 3 * 7 + 1 + 2 + QUEST_BYTES + 6, "byte-sized quest state");
static_assert(sizeof(ExplorationWorkspace) ==
                  132 + sizeof(ChunkPlan) + 3 + sizeof(TileOverlay) + sizeof(CameraFollow) +
                      sizeof(QuestWorkspace) + sizeof(CompanionRouting),
              "tile window, camera, admission, foot cache, chunk plan, defeat, overlay, "
              "framebuffer, follow offset, quest state, and companion routing");
static_assert(sizeof(CutsceneStage) <= sizeof(BattleWorkspace),
              "a cutscene must fit in the share that the battle search sizes");
#endif

#endif
