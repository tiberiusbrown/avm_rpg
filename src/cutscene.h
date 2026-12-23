#ifndef CUTSCENE_H
#define CUTSCENE_H

#include "cutscene_stage.h"
#include "music_catalog.h"
#include "sfx.h"

inline constexpr uint8_t DRAGON_ROW = 253, GIANT_ROW = 254, KING_SLIME_ROW = 255;
// Props that a scene draws by hand in place of an actors16 row. A lift cage hangs from its chain
// over a floor plate that fits two travelers side by side, and a pile of chain lies on the floor
// beside an open padlock.
inline constexpr uint8_t CHAIN_PILE_ROW = 251, CAGE_ROW = 252;
// A rowing boat, seen from above.
inline constexpr uint8_t BOAT_ROW = 250;
// A bell, seen from the front, that hangs in the air where a scene puts it. It swings while its
// facing is east, and hangs still otherwise.
inline constexpr uint8_t BELL_ROW = 249;

inline constexpr uint8_t BOULDER_ROW = 248, SPLIT_ROW = 247;
// WRECK_ROW (cutscene_stage.h) is a house tile of ruin laid flat on the floor, which the actor's
// facing picks. It lies under every other actor, whatever its slot.
inline constexpr DIRECTION WRECK_DEBRIS = NORTH, WRECK_POT = EAST;
inline constexpr uint8_t DARK_ROW = 245, CHANNEL_ROW = 244, CRATE_ROW = 243, LOG_LEFT_ROW = 242,
                         LOG_RIGHT_ROW = 241;
// A fishing rod, which bends while its facing is east, and its float.
inline constexpr uint8_t ROD_ROW = 240, FLOAT_ROW = 239;
// A showman's scarecrow, and his painted cabinet, which is open while its facing is east.
inline constexpr uint8_t SCARECROW_ROW = 238, CABINET_ROW = 237;
// A silk rose, lying on the floor.
inline constexpr uint8_t SILK_ROSE_ROW = 236;
// A dungeon door standing open, over a shut one.
inline constexpr uint8_t OPEN_DOOR_ROW = 235;

// An image of the static sheet (NPC_STATIC_IMAGE, npc.h) as a prop: anything that lies about in a
// scene and that has no row of its own above.
constexpr uint8_t cutscene_static_row(uint8_t image) {
    return (uint8_t)(128 + image);
}

// The shared cutscene player. A cutscene is a script in src/logic: a function that calls these in
// order, listed in cutscenes.h and started by cutscene_play when the story says it is due.
//
// Calls that take time run frames themselves, and everything else takes effect on the next frame,
// so a script reads as its scene plays. While frames run, the camera pans, actors arrive and walk,
// and effects animate. During the animation B shows the skip prompt, and a fresh B press skips
// while that prompt is active.
// A script returns false as soon as a timed call reports a skip. A script speaks by calling the
// beats of its dialog script (dialog.h). The scene stands still while dialog waits for the player,
// and the panel closes before the next frame.
//
// A script starts with a black screen and ends with one: it sets a scene, fades in, plays and
// fades out. Positions are map markers, or offsets from them.

// Shows an area, centered on a tile, with no actors and no effects. A script calls this first, and
// again behind a black screen to change scenes.
void cutscene_set_scene(TilePos focus);

// Moves a camera at rest by whole pixels. A focus is a tile's center, so a room that is a whole
// number of tiles tall only fits the view with this.
void cutscene_shift_camera(int8_t dx, int8_t dy);

// Lays a two-by-two block of ground over the terrain of the scene: four consecutive frames of the
// overlay, from `first_frame`, in reading order. The world draws these from its handlers, which a
// scene does not run. The block lies under the actors, and a second call replaces the first.
void cutscene_decal(TilePos top_left, uint8_t first_frame);

// Puts the traveler where the scene will end, so that play goes on from its last picture. A script
// calls this first, before anything can be skipped. Without it he stays where the scene found him.
void cutscene_leave_player(TilePos at, DIRECTION facing);

// ---- Time ----

[[nodiscard]] bool cutscene_wait(uint16_t frames);
// Runs frames until the camera is at rest.
[[nodiscard]] bool cutscene_wait_camera();
// Runs frames until no actor is arriving or walking.
[[nodiscard]] bool cutscene_wait_actors();

// ---- Camera ----

// Starts to pan the camera until a tile is centered, taking `frames` frames. Returns at once.
void cutscene_pan(TilePos focus, uint16_t frames);

// ---- Actors ----

// A free actor slot. Runs frames until an actor leaves when every slot is taken. A skip returns
// CUTSCENE_ACTORS.
[[nodiscard]] uint8_t cutscene_free_actor();
// The actors in the scene.
uint8_t cutscene_actor_count();
// Whether no actor stands on a tile or overlaps it.
bool cutscene_clear(TilePos at);
// Puts an actor in a slot, with the sound of its arrival.
void cutscene_place(uint8_t actor, uint8_t sprite_row, TilePos at, DIRECTION facing,
                    CUTSCENE_ARRIVAL arrival = CUTSCENE_ARRIVE_NOW);
// Sends an actor to a tile, one pixel every `pace` frames, once it has arrived. Returns at once.
void cutscene_walk(uint8_t actor, TilePos to, uint8_t pace,
                   CUTSCENE_WALK walk = CUTSCENE_WALK_STAY);
void cutscene_face(uint8_t actor, DIRECTION facing);
void cutscene_remove(uint8_t actor);

// ---- Effects ----

// Starts an effect on a tile in one of the effect slots, replacing what it held. A zero duration
// lasts until cutscene_stop_effect, except for bursts and flashes, which end by themselves.
void cutscene_effect(uint8_t effect, CUTSCENE_EFFECT_KIND kind, TilePos at, uint8_t duration = 0);
void cutscene_stop_effect(uint8_t effect);

// ---- Presentation ----

// Fades the running scene in or out through black, holding each of the eight steps for
// `step_frames` frames.
[[nodiscard]] bool cutscene_fade_in(uint8_t step_frames);
[[nodiscard]] bool cutscene_fade_out(uint8_t step_frames);
// Shows words in the middle of a black screen, such as when a flashback happens, until the player
// presses A on the button in the bottom right corner. Long words wrap into even lines, each
// centered. It begins and ends on black and clears the scene, so a script calls it before
// cutscene_set_scene. Every flashback opens with one. The words are a `# caption_...` text of the
// dialog script.
[[nodiscard]] bool cutscene_caption(char const PROGMEM* words);
// Shows the blinking A button of dialog in the bottom right corner, over a scene that goes on
// running, until the player presses A. A script loops over short waits meanwhile.
void cutscene_show_prompt();
// True once the player has pressed A on that button.
bool cutscene_continued();

#endif
