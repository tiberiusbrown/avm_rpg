#include "rpg.h"
#include "companions.h"
#include "hazard.h"
#include "map_positions.h"
#include "npc.h"
#include "quest.h"
#include "runtime_workspace.h"

#include <string.h>

Game game{};

bool save_exists;

bool party_contains(NPC_ID id) {
    for(uint8_t i = 0; i < game.party.count; ++i)
        if(game.party.members[i].id == id)
            return true;
    return false;
}

bool party_add(PartyMember member) {
    for(uint8_t stored : member.equipment)
        if(stored)
            return false;
    if(game.party.count >= PARTY_CAPACITY || member.id == NPC_NONE || member.id >= NPC_ID_LIMIT ||
       !party_progress_valid(member) || member.movement_class >= MOVEMENT_CLASS_COUNT ||
       member.attack_class >= ATTACK_CLASS_COUNT || member.hp > party_hp_ceiling(member) ||
       member.ap > party_ap_ceiling(member) || party_contains(member.id))
        return false;
    game.party.members[game.party.count++] = member;
    companion_join();
    npc_recruit(member.id);
    if(member.id != NPC_ALDEN)
        party_joined(member.id);
    return true;
}

namespace {
// The characters who can join the party and be dismissed from it, with their fixed classes.
struct Companion {
    NPC_ID id;
    MOVEMENT_CLASS movement;
    ATTACK_CLASS attack;
    FLAG record;
};

constexpr Companion PROGMEM COMPANIONS[] = {
    {NPC_GARRICK, MOVEMENT_CHARGE, ATTACK_REACH, FLAG_GARRICK_RECORD_FIRST},
    {NPC_BRENNA, MOVEMENT_VAULT, ATTACK_IMPACT, FLAG_BRENNA_RECORD_FIRST},
    {NPC_JORY, MOVEMENT_LEAP, ATTACK_SHOOT, FLAG_JORY_RECORD_FIRST},
    {NPC_MATTHIAS, MOVEMENT_STEP, ATTACK_BLAST, FLAG_MATTHIAS_RECORD_FIRST},
    {NPC_TAMSIN, MOVEMENT_VAULT, ATTACK_ARC, FLAG_TAMSIN_RECORD_FIRST},
    {NPC_VOSS, MOVEMENT_GLIDE, ATTACK_RECOIL, FLAG_VOSS_RECORD_FIRST},
    {NPC_ISOLDE, MOVEMENT_CHARGE, ATTACK_FLANK, FLAG_ISOLDE_RECORD_FIRST},
    {NPC_TESSA, MOVEMENT_LEAP, ATTACK_REND, FLAG_TESSA_RECORD_FIRST},
    {NPC_CUTHBERT, MOVEMENT_GLIDE, ATTACK_DRAIN, FLAG_CUTHBERT_RECORD_FIRST},
    {NPC_MAUD, MOVEMENT_STEP, ATTACK_STRIKE, FLAG_MAUD_RECORD_FIRST},
};

bool companion_find(NPC_ID id, Companion& out) {
    for(auto const& entry : COMPANIONS) {
        memcpy_P(&out, &entry, sizeof(out));
        if(out.id == id)
            return true;
    }
    return false;
}

constexpr uint8_t COMPANION_LEVEL_MASK = 0x0f, COMPANION_RANK_MASK = 0x3f;
constexpr uint8_t COMPANION_RANK_SHIFT = 4, COMPANION_EXPERIENCE_SHIFT = 10;

// A first hire's level: two below the traveler's, no lower than 1 and no higher than 5. The perk
// choices that level has earned are derived, so they start unspent.
uint8_t companion_first_level() {
    uint8_t level = game.party.members[0].level;
    if(level > 7)
        level = 7;
    return level > 3 ? (uint8_t)(level - 2) : 1;
}

// A first hire joins at the first-hire level, and a companion who was dismissed returns exactly as
// they left, whatever the traveler's level has since become. Either way they arrive at full HP and
// AP.
PartyMember companion_member(Companion const& companion, uint16_t record) {
    PartyMember member = party_new_member(companion.id, companion.movement, companion.attack);
    if(record) {
        member.level = (uint8_t)(record & COMPANION_LEVEL_MASK);
        member.perk_ranks = (uint8_t)((record >> COMPANION_RANK_SHIFT) & COMPANION_RANK_MASK);
        member.experience = (uint8_t)(record >> COMPANION_EXPERIENCE_SHIFT);
    } else {
        member.level = companion_first_level();
    }
    member.hp = party_max_hp(member);
    return member;
}
} // namespace

// Out of line, with their records of a member, so that conversations and screens keep small frames.
RPG_NOINLINE bool party_dismiss(uint8_t index) {
    if(index >= game.party.count)
        return false;
    PartyMember const& member = game.party.members[index];
    Companion companion;
    if(!party_can_dismiss(member) || !companion_find(member.id, companion))
        return false;
    game.flags.write_bits(companion.record, COMPANION_RECORD_BITS,
                          (uint16_t)(member.level | (member.perk_ranks << COMPANION_RANK_SHIFT) |
                                     (member.experience << COMPANION_EXPERIENCE_SHIFT)));
    companion_remove((uint8_t)(index - 1));
    --game.party.count;
    for(uint8_t i = index; i < game.party.count; ++i)
        game.party.members[i] = game.party.members[i + 1];
    game.party.members[game.party.count] = {};
    return true;
}

namespace {
// Fills the next party slot with a companion who is away and clears their record. Their record was
// checked when the game was saved or loaded, or is empty. Out of line, so that its locals have left
// the stack before the announcement draws.
RPG_NOINLINE bool companion_enlist(NPC_ID id) {
    Companion companion;
    if(game.party.count >= PARTY_CAPACITY || party_contains(id) || !companion_find(id, companion) ||
       (id == NPC_BRENNA && !game.get_flag(FLAG_MINE_QUEST_REPORTED)) ||
       (id == NPC_JORY && !game.get_flag(FLAG_EXPLORER_THANKED)) ||
       (id == NPC_TAMSIN && !game.get_flag(FLAG_BRIDGE_BUILT)) ||
       (id == NPC_MATTHIAS && !game.get_flag(FLAG_FALLEN_NOTEBOOK)) ||
       (id == NPC_VOSS && !game.get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN))) ||
       (id == NPC_ISOLDE &&
        !(game.get_flag(FLAG_MOON_REPORTED) && game.get_flag(FLAG_WATCHMAN_REPORTED))) ||
       (id == NPC_TESSA && !game.get_flag(FLAG_BRIAR_CLEAR)) ||
       (id == NPC_CUTHBERT && !game.get_flag(FLAG_BELL_CLEAR)) ||
       (id == NPC_MAUD && !game.get_flag(FLAG_KNIGHT_REPORTED)))
        return false;
    game.party.members[game.party.count++] =
        companion_member(companion, game.flags.read_bits(companion.record, COMPANION_RECORD_BITS));
    companion_join();
    npc_recruit(id);
    game.flags.write_bits(companion.record, COMPANION_RECORD_BITS, 0);
    return true;
}
} // namespace

bool party_recruit(NPC_ID id) {
    if(!companion_enlist(id))
        return false;
    party_joined(id);
    return true;
}

bool companion_records_valid() {
    for(auto const& entry : COMPANIONS) {
        Companion companion;
        memcpy_P(&companion, &entry, sizeof(companion));
        uint16_t const record = game.flags.read_bits(companion.record, COMPANION_RECORD_BITS);
        if(!record)
            continue;
        if(party_contains(companion.id) || !party_progress_valid(companion_member(companion, record)))
            return false;
    }
    return true;
}

uint8_t shop_requested;

void game_start() {
    shop_requested = 0;
    AudioOptions options = game.options;
    memset(&game, 0, sizeof(game));
    // The cleared version is how the device tests see a new game begin. Without the barrier, the
    // compiler drops the zero for the byte that the version store overwrites next.
    asm volatile("" ::: "memory");
    game.options = options;

    game.save_version = SAVE_VERSION;
    game.rng = 0xbabe;
    quest_reset();
    // The traveler occupies the first slot from the start. Recruitment is for NPCs.
    game.party.members[0] = party_new_member(NPC_ALDEN, MOVEMENT_STEP, ATTACK_STRIKE);
    game.party.count = 1;
    game.level = 1;

    // The story opens with the traveler waking from a nap, facing the player.
    Area const PROGMEM* area = world_area(AREA_OUTDOOR);
    world_place(AREA_OUTDOOR, area->spawn.x, area->spawn.y, SOUTH);
}

// Out of line: a probe that starts a game from its setup would otherwise carry the world update's
// whole frame in its own, on top of whatever deep path it measures.
RPG_NOINLINE void game_new() {
    game_start();
    update_visible_world(0, false);
}

static DIRECTION direction(uint8_t held) {
    bool vup = (held & BTN_UP) != 0, vdown = (held & BTN_DOWN) != 0;
    bool left = (held & BTN_LEFT) != 0, right = (held & BTN_RIGHT) != 0;

    if(vup != vdown)
        return vup ? NORTH : SOUTH;
    if(left != right)
        return right ? EAST : WEST;
    return STILL;
}

// The pixel one step from (x, y) in dir. False at the top or left edge.
static bool next_pixel(uint16_t x, uint16_t y, DIRECTION dir, uint16_t& nx, uint16_t& ny) {
    nx = x;
    ny = y;
    if(dir == NORTH) {
        if(!y)
            return false;
        --ny;
    }
    if(dir == SOUTH)
        ++ny;
    if(dir == WEST) {
        if(!x)
            return false;
        --nx;
    }
    if(dir == EAST)
        ++nx;
    return true;
}

// The pixels of the foot box's newly covered line where terrain blocks the player's one-pixel
// step in dir to (x, y). From a clear position nothing else can block, since the rest of the box
// was there before. A player whom terrain has closed on, until the next frame's repair, may only
// step wholly clear, and otherwise every pixel counts as blocked. Out of line: movement is inlined
// into the exploration loop, whose frame every deep path stands on.
RPG_NOINLINE static uint8_t player_blocked_line(uint16_t x, uint16_t y, DIRECTION dir,
                                                bool from_clear) {
    if(!game.dimensions.pixel_bounds(x, y))
        return 0xFF;
    if(!from_clear)
        return player_terrain_clear(x, y) ? 0 : 0xFF;
    return player_step_edge(x, y, dir);
}

// Moves the player to a position that a step check has found clear.
static void place_checked(uint16_t x, uint16_t y) {
    game.player.x = x;
    game.player.y = y;
    player_remember_clear();
}

static_assert(FOOT_WIDTH == 8 && FOOT_HEIGHT == 8 && CORNER_ASSIST_PIXELS < FOOT_WIDTH,
              "sidestep shifts stay within the eight-pixel edge");

// For each blocked edge, the first and last blocked pixels determine the minimum shifts
// toward the start and end. Store the shortest valid shift in the low byte, with north or
// west first on a tie. The high byte holds the other shift. Zero means no candidate.
static constexpr auto SIDESTEP_OFFSETS PROGMEM = [] {
    struct Offsets {
        uint16_t by_edge[1u << FOOT_WIDTH];
    } offsets{};
    for(uint16_t edge = 1; edge < (1u << FOOT_WIDTH); ++edge) {
        uint8_t toward_start = 0, toward_end = 0;
        for(uint8_t pixel = 0; pixel < FOOT_WIDTH; ++pixel) {
            if(!(edge & (1u << pixel)))
                continue;
            if(!toward_end)
                toward_start = FOOT_WIDTH - pixel;
            toward_end = pixel + 1;
        }
        uint8_t start = toward_start <= CORNER_ASSIST_PIXELS ? (uint8_t)-toward_start : 0;
        uint8_t end = toward_end <= CORNER_ASSIST_PIXELS ? toward_end : 0;
        uint8_t first = toward_start <= toward_end ? start : end;
        uint8_t second = toward_start <= toward_end ? end : start;
        offsets.by_edge[edge] = (uint16_t)((uint16_t)second << 8 | first);
    }
    return offsets;
}();

// A step that terrain blocks sidesteps by up to CORNER_ASSIST_PIXELS toward a clear position, as
// a one-pixel move in that direction. Walking on from there takes it past a corner a few pixels
// deep. Deeper overlaps stay blocked.
//
// `ahead` is the blocked line of the forward step to (x, y). The position `shift` pixels aside of
// that one covers everything that a smaller shift newly covers aside, so each side needs only its
// smallest admissible shift checked: if that fails, every larger one does.
__attribute__((noinline)) static bool sidestep_corner(DIRECTION dir, uint16_t x, uint16_t y,
                                                      uint8_t ahead) {
    // Every pixel ahead is blocked, so no sidestep up to the assist distance clears it.
    if(ahead == 0xFF)
        return false;
    bool horizontal = dir == EAST || dir == WEST;
    // A single blocked pixel at either end needs only the signed offset +1 or -1.
    uint16_t offsets =
        ahead == 1 ? 1 : ahead == 0x80 ? UINT8_MAX : SIDESTEP_OFFSETS.by_edge[ahead];
    for(; offsets; offsets >>= 8) {
        int16_t offset = (int8_t)offsets;
        if(!player_terrain_clear(horizontal ? x : (uint16_t)(x + offset),
                                 horizontal ? (uint16_t)(y + offset) : y))
            continue;
        DIRECTION sidestep = horizontal ? (offset > 0 ? SOUTH : NORTH) : (offset > 0 ? EAST : WEST);
        uint16_t sx, sy;
        if(!next_pixel(game.player.x, game.player.y, sidestep, sx, sy) ||
           player_blocked_line(sx, sy, sidestep, true) ||
           !npc_player_clear(sx, sy, sidestep, false))
            continue;
        place_checked(sx, sy);
        return true;
    }
    // The checks above remembered other positions; the player still stands clear where they were.
    player_remember_clear();
    return false;
}

static bool player_move(DIRECTION dir, uint8_t pixels, bool reveal_each_step) {
    bool moved = false;
    bool from_clear = player_stands_clear();
    while(pixels--) {
        uint16_t x, y;
        if(!next_pixel(game.player.x, game.player.y, dir, x, y))
            break;
        uint8_t ahead = player_blocked_line(x, y, dir, from_clear);
        if(!ahead) {
            if(!npc_player_clear(x, y, dir)) {
                npc_player_bumped(x, y);
                break;
            }
            place_checked(x, y);
        } else if(!sidestep_corner(dir, x, y, ahead))
            break;
        if(reveal_each_step)
            game.discover_player_chunks();
        moved = from_clear = true;
    }
    return moved;
}

bool actor_move(Actor* a, DIRECTION dir, uint8_t pixels) {
    bool moved = false;

    a->walking = 0;
    if(dir == STILL)
        return false;

    a->facing = dir;

    if(a == &game.player) {
        moved = player_move(dir, pixels, true);
    } else {
        // Any other actor treats a tile with collision as solid, and never sidesteps.
        uint16_t x, y;
        while(pixels-- && next_pixel(a->x, a->y, dir, x, y) && terrain_clear(x, y)) {
            a->x = x;
            a->y = y;
            moved = true;
        }
    }

    a->walking = (uint8_t)moved;
    return moved;
}

static constexpr uint8_t CAMERA_OFFSET_SHIFT = 6;
static constexpr int16_t CAMERA_SUBPIXELS = 1 << CAMERA_OFFSET_SHIFT;

static int16_t camera_pixels(int16_t offset) {
    return (int16_t)((offset + CAMERA_SUBPIXELS / 2) >> CAMERA_OFFSET_SHIFT);
}

Camera game_camera(uint8_t view_height) {
    int16_t x = (int16_t)game.player.x - (128 - TILE) / 2 + camera_pixels(camera_follow.x.offset);
    int16_t y = (int16_t)game.player.y - ((int16_t)view_height - TILE) / 2 +
                camera_pixels(camera_follow.y.offset);
    int16_t mx = (int16_t)game.dimensions.width_tiles * TILE - 128;
    int16_t my = (int16_t)game.dimensions.height_tiles * TILE - view_height;
    Camera c;

    if(mx < 0)
        mx = 0;
    if(my < 0)
        my = 0;

    if(x < 0)
        x = 0;
    if(y < 0)
        y = 0;

    if(x > mx)
        x = mx;
    if(y > my)
        y = my;

    c.x = (uint16_t)x;
    c.y = (uint16_t)y;
    return c;
}

static constexpr int16_t CAMERA_LEAD_X = TILE * CAMERA_SUBPIXELS;
static constexpr int16_t CAMERA_LEAD_Y = (TILE / 2) * CAMERA_SUBPIXELS;
static constexpr uint8_t CAMERA_HOLD_FRAMES = 36;
static constexpr int8_t CAMERA_LEAD_SPEED = 24, CAMERA_RETURN_SPEED = 16;
static constexpr int8_t CAMERA_ACCELERATION = 3;
// A camera that goes with something other than the traveler, and its way back.
static constexpr int8_t CAMERA_WATCH_SPEED = 2 * CAMERA_SUBPIXELS - 1,
                        CAMERA_WATCH_ACCELERATION = 10,
                        CAMERA_REJOIN_SPEED = CAMERA_OFFSET_STEP * CAMERA_SUBPIXELS;
static_assert(2 <= PLAYER_PIXELS_PER_FRAME + CAMERA_OFFSET_STEP,
              "a watching camera, over a traveler who stands still, keeps to the admission margin");
// CameraFollow::steps while the camera watches.
static constexpr uint8_t CAMERA_WATCHES = UINT8_MAX;
static_assert(CAMERA_LEAD_SPEED <= CAMERA_OFFSET_STEP * CAMERA_SUBPIXELS);
static_assert(CAMERA_HOLD_FRAMES * CAMERA_ACCELERATION >= CAMERA_LEAD_SPEED);

// Offsets and velocities use 1/64-pixel units. Slow to one eighth of the remaining distance
// near the target and round the speed away from zero so the offset settles exactly.
static void ease_camera_offset(CameraAxis& axis, int16_t target, int8_t speed_limit,
                               int8_t acceleration = CAMERA_ACCELERATION) {
    int16_t const remaining = target - axis.offset;
    if(!remaining && !axis.velocity)
        return;

    int16_t desired = (remaining < 0 ? remaining : remaining + 7) >> 3;
    if(desired > speed_limit)
        desired = speed_limit;
    else if(desired < -speed_limit)
        desired = -speed_limit;

    int8_t speed = axis.velocity;
    if(desired > speed + acceleration)
        speed += acceleration;
    else if(desired < speed - acceleration)
        speed -= acceleration;
    else
        speed = (int8_t)desired;

    if((remaining >= 0 && speed >= remaining) || (remaining <= 0 && speed <= remaining)) {
        axis.offset = target;
        axis.velocity = 0;
    } else {
        axis.offset += speed;
        axis.velocity = speed;
    }
}

static void update_camera_axis(CameraAxis& axis, int16_t limit, int8_t direction, bool confirmed) {
    // Back from something that it watched.
    if(axis.offset > limit || axis.offset < -limit) {
        ease_camera_offset(axis, axis.offset > 0 ? limit : -limit, CAMERA_REJOIN_SPEED,
                           CAMERA_WATCH_ACCELERATION);
        return;
    }
    if(direction) {
        axis.hold = CAMERA_HOLD_FRAMES;
        if(confirmed) {
            ease_camera_offset(axis, direction > 0 ? limit : -limit, CAMERA_LEAD_SPEED);
            return;
        }
    } else if(axis.hold) {
        --axis.hold;
    } else {
        ease_camera_offset(axis, 0, CAMERA_RETURN_SPEED);
        return;
    }

    // Brake the old pan while held or while a new direction is being confirmed.
    if(axis.velocity)
        ease_camera_offset(axis, axis.velocity > 0 ? limit : -limit, 0);
}

void camera_watch(int8_t x, int8_t y) {
    ease_camera_offset(camera_follow.x, (int16_t)(x * CAMERA_SUBPIXELS), CAMERA_WATCH_SPEED,
                       CAMERA_WATCH_ACCELERATION);
    ease_camera_offset(camera_follow.y, (int16_t)(y * CAMERA_SUBPIXELS), CAMERA_WATCH_SPEED,
                       CAMERA_WATCH_ACCELERATION);
    camera_follow.steps = CAMERA_WATCHES;
}

static void update_camera_follow(DIRECTION forward) {
    if(camera_follow.steps == CAMERA_WATCHES) {
        camera_follow.steps = 0;
        return;
    }
    if(forward != camera_follow.direction) {
        camera_follow.direction = forward;
        camera_follow.steps = 0;
    }
    if(forward != STILL && camera_follow.steps < CAMERA_CONFIRM_STEPS)
        ++camera_follow.steps;

    bool confirmed = camera_follow.steps == CAMERA_CONFIRM_STEPS;
    int8_t x = (forward == EAST) - (forward == WEST);
    int8_t y = (forward == SOUTH) - (forward == NORTH);
    update_camera_axis(camera_follow.x, CAMERA_LEAD_X, x, confirmed);
    update_camera_axis(camera_follow.y, CAMERA_LEAD_Y, y, confirmed);
}

RPG_NOINLINE static void move_player_frame(DIRECTION dir) {
    npc_player_begin(dir);
    if(dir == STILL) {
        game.player.walking = 0;
        update_camera_follow(STILL);
        return;
    }
    bool horizontal = dir == EAST || dir == WEST;
    uint16_t before = horizontal ? game.player.x : game.player.y;
    game.player.facing = dir;
    game.player.walking = 0;
    bool const moved = player_move(dir, PLAYER_PIXELS_PER_FRAME, false);
    game.player.walking = moved;
    if(moved)
        discover_player_position();
    uint16_t after = horizontal ? game.player.x : game.player.y;
    // Facing also changes at a wall, and the corner assist can spend the step sideways.
    update_camera_follow(moved && before != after ? dir : STILL);
}

bool game_update(uint8_t held, uint8_t pressed) {
    bool did_teleport = update_visible_world(pressed);
    // A defeated traveler takes no step, and the clock holds the hazard that took them.
    if(player_defeated())
        return false;
    // A runs ordinary chunk logic, including blocking dialog, with movement paused.
    if((pressed & BTN_A) || (game.area == AREA_OUTDOOR && game.get_flag(FLAG_CUTSCENE_PENDING)))
        return did_teleport;
    RPG_PHASE(6);
    DIRECTION dir = player_held() ? STILL : direction(held);
    if(!did_teleport)
        move_player_frame(dir);
    else
        npc_player_begin(dir);
    RPG_PHASE(0);
    ++game.ticks;
    return did_teleport;
}
