#ifndef CUTSCENE_STAGE_H
#define CUTSCENE_STAGE_H

#include "rpg.h"

// The moving parts of a cutscene scene: the camera, the actors and the magic effects, advanced one
// frame at a time. Nothing here draws or blocks, so host tests run it. cutscene.cpp shows it.
//
// The stage borrows the runtime workspace while a cutscene plays, so it adds no static RAM.

inline constexpr uint8_t CUTSCENE_ACTORS = 10;
inline constexpr uint8_t CUTSCENE_EFFECTS = 6;
// Frames that an arrival takes. An actor starts to walk once it has arrived.
inline constexpr uint8_t CUTSCENE_ARRIVAL_FRAMES = 32;
// The viewport, which the dialog panel covers from below.
inline constexpr uint8_t CUTSCENE_VIEW_WIDTH = 128, CUTSCENE_VIEW_HEIGHT = 64;

// The sprite row of ruin on the floor. It is not part of the cast, which is drawn by depth: the
// scene draws it first, under everyone.
inline constexpr uint8_t WRECK_ROW = 246;

// How an actor enters a scene. Each style hides the actor until its effect covers the entrance.
enum CUTSCENE_ARRIVAL : uint8_t {
    CUTSCENE_ARRIVE_NOW,       // simply there
    CUTSCENE_ARRIVE_FLASH,     // a burst of light
    CUTSCENE_ARRIVE_BLINK,     // flickers into being
    CUTSCENE_ARRIVE_SMOKE,     // steps out of a cloud
    CUTSCENE_ARRIVE_LIGHTNING, // struck into the world by a bolt
    CUTSCENE_ARRIVE_VORTEX,    // motes spiral in and gather
    CUTSCENE_ARRIVAL_COUNT
};

// How a walk goes. Combine the bits.
enum CUTSCENE_WALK : uint8_t {
    CUTSCENE_WALK_STAY = 0,       // across, then up or down, and stay there
    CUTSCENE_WALK_LEAVE = 1,      // leave the scene on arriving
    CUTSCENE_WALK_DOWN_FIRST = 2, // walk the vertical leg first, up or down
    CUTSCENE_WALK_SLIDE = 4,      // forced motion keeps the actor facing the impact
};

constexpr CUTSCENE_WALK operator|(CUTSCENE_WALK left, CUTSCENE_WALK right) {
    return (CUTSCENE_WALK)((uint8_t)left | (uint8_t)right);
}

// Bits of CutsceneActor::flags. The walk bits are CUTSCENE_WALK shifted by two.
inline constexpr uint8_t CUTSCENE_ACTOR_PRESENT = 1;
inline constexpr uint8_t CUTSCENE_ACTOR_WALKING = 2;
inline constexpr uint8_t CUTSCENE_ACTOR_WALK_SHIFT = 2;

struct CutsceneActor {
    uint16_t x, y;          // the sprite's top-left corner, in map pixels
    uint8_t goal_x, goal_y; // the destination tile of a walk
    uint8_t row;            // the actors16 sprite row
    DIRECTION facing;
    uint8_t flags;          // CUTSCENE_ACTOR_* bits; zero marks a free slot
    uint8_t pace;           // frames for each pixel walked
    CUTSCENE_ARRIVAL arrival;
    uint8_t age;            // frames since placement, up to CUTSCENE_ARRIVAL_FRAMES
};

enum CUTSCENE_EFFECT_KIND : uint8_t {
    CUTSCENE_EFFECT_NONE,    // a free slot
    CUTSCENE_EFFECT_CASCADE, // sparkles that flash and fall around a point
    CUTSCENE_EFFECT_SWIRL,   // comets of motes that orbit a point
    CUTSCENE_EFFECT_BURST,   // one expanding burst of light
    CUTSCENE_EFFECT_FLASH,   // the whole screen turns white
};

struct CutsceneEffect {
    uint16_t x, y; // the center, in map pixels
    CUTSCENE_EFFECT_KIND kind;
    uint8_t age;      // frames since the start, up to 255
    uint8_t duration; // frames that it lasts, or zero until it is stopped
};

// A camera move that eases out of rest and into it. `age` reaches `frames` when it ends.
struct CutscenePan {
    Camera from, to;
    uint16_t age, frames;
};

// Camera and tile window come first, where exploration keeps them, so the world renderer draws a
// scene from the same window.
struct CutsceneStage {
    Camera camera; // the view's top-left corner, in map pixels
    TileCache cache;
    CutscenePan pan;
    uint16_t clock; // frames since the scene began
    CutsceneActor actors[CUTSCENE_ACTORS];
    CutsceneEffect effects[CUTSCENE_EFFECTS];
    // The A button that waits for the player: zero while hidden, and otherwise the frame of its
    // blink, from 1 to 2 * PROMPT_BLINK_FRAMES.
    uint8_t prompt;
    bool continued; // the player pressed A on the button
    // The view's tile when the tile window was last loaded, which is none after a reset.
    uint8_t window_x, window_y;
    // A block of ground that the overlay lays in the world and the terrain does not hold, such as
    // a burned mark: its top-left tile, and the first of four consecutive overlay frames in
    // reading order plus one. Zero shows none.
    uint8_t decal_x, decal_y, decal_frame;
};

#ifdef RPG_AVM
static_assert(sizeof(CutsceneActor) == 12 && sizeof(CutsceneEffect) == 7, "byte-sized stage");
#endif

// Frames of magic16.png, the 16x16 plus-mask magic effects, and of magic8.png, the 8x8 ones that
// a scene draws by the dozen. The generated sheets assert their counts.
enum MAGIC_FRAME : uint8_t {
    MAGIC_BURST = 0, // core, ring, wide ring, last sparks
    MAGIC_SMOKE = 4, // puff, cloud, breaking up, wisps
    MAGIC_BOLT = 8,  // three strokes that stack from top to bottom
    MAGIC_FRAME_COUNT = 11
};

enum SPARK_FRAME : uint8_t {
    SPARK_SPARKLE = 0, // point, cross, star, scattered
    SPARK_MOTE = 4,    // large, medium, small
    SPARK_FRAME_COUNT = 7
};

inline constexpr uint8_t SPARK_SIZE = 8;

extern uint8_t const PROGMEM MAGIC_SPRITES[];
extern uint8_t const PROGMEM SPARK_SPRITES[];

// A new scene with the camera at rest, no actors and no effects.
void stage_reset(CutsceneStage& stage, Camera camera);
// The camera that centers a tile, held inside the map.
Camera stage_focus(MapDimensions map, TilePos focus);
// The view while the dialog panel covers `covered` rows: the camera moves down, so that what
// stood in the middle of the view stays above the speaker's name. The rows that stay uncovered
// remain on the map.
Camera stage_dialog_view(Camera camera, uint8_t covered);
// Moves the camera from where it is to `to` over `frames` frames. Zero frames jumps there.
void stage_pan(CutsceneStage& stage, Camera to, uint16_t frames);
bool stage_panning(CutsceneStage const& stage);

// Puts an actor on a tile, replacing whatever the slot held.
void stage_place(CutsceneActor& actor, uint8_t row, TilePos at, DIRECTION facing,
                 CUTSCENE_ARRIVAL arrival);
// Sends a present actor to a tile, one pixel every `pace` frames. It walks through anything.
void stage_walk(CutsceneActor& actor, TilePos to, uint8_t pace, CUTSCENE_WALK walk);
// True while any actor is still arriving or walking.
bool stage_busy(CutsceneStage const& stage);
// The first free actor slot, or CUTSCENE_ACTORS when every slot is taken.
uint8_t stage_free_actor(CutsceneStage const& stage);
// The actors in the scene.
uint8_t stage_actor_count(CutsceneStage const& stage);
// Whether no actor stands on a tile or overlaps it.
bool stage_clear(CutsceneStage const& stage, TilePos at);
// Whether an actor shows yet in the cast, which is drawn by depth. An arrival hides its actor until
// the effect covers it, and ruin on the floor is never part of the cast.
bool stage_actor_visible(CutsceneActor const& actor);

// Starts an effect centered on a tile. A zero duration lasts until the effect is stopped, except
// for a burst or a flash, which have a natural length.
void stage_effect(CutsceneEffect& effect, CUTSCENE_EFFECT_KIND kind, TilePos at, uint8_t duration);

// Shows the A button, which blinks until the player presses A. A button that already shows is
// left as it is.
void stage_show_prompt(CutsceneStage& stage);
// The frame of PROMPT_SPRITES that a shown button wears: filled, then outlined.
uint8_t stage_prompt_frame(CutsceneStage const& stage);
// The player pressed A, which answers a shown button and hides it. Without one it does nothing.
void stage_press(CutsceneStage& stage);

// Advances the scene by one frame.
void stage_step(CutsceneStage& stage);

#endif
