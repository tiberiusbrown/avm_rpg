#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

#include <avm.h>

// Brother Anselm has read the copies and will not leave them on his desk. He asks the traveler to
// walk with him, leads the way out of the scriptorium and across the abbey's court to Abbot Oswin
// at the door of the church, and gives the abbot the copies. The two brothers speak around the one
// thing that they both fear, and send the traveler away with a promise of silence. The abbot goes
// into the church with Anselm, and the traveler is left in the court.

namespace {

constexpr uint8_t ALDEN = 0, ALDEN_ROW = 0, ANSELM = 1, OSWIN = 2, MONK_ROW = 36;
// Frames for each pixel, in the room and out in the court.
constexpr uint8_t ROOM_PACE = 2, COURT_PACE = 1;
constexpr uint8_t TILE_PIXELS = 16;

constexpr TilePos at(TilePos base, int8_t dx, int8_t dy) {
    return {base.area, (uint8_t)(base.x + dx), (uint8_t)(base.y + dy)};
}

// The abbot waits in the court before the church door, and the two come out of the scriptorium
// onto the grass below its door. Anselm stops beside the abbot, and the traveler behind him, all
// three in one row, where the dialog view lifts them clear of the panel.
constexpr TilePos CHURCH = positions::ChurchDoor;
constexpr TilePos ABBOT = at(CHURCH, 0, 2);
constexpr TilePos MEETING = at(CHURCH, 1, 2);
constexpr TilePos COURT_DOOR = at(positions::ScriptoriumDoor, 0, 1);

// The road from the scriptorium's door to the abbot: along the grass below the scriptorium, up to
// the road, west along it to the path, down the path to the court, and across the court. Each
// corner is where the leader turns.
constexpr TilePos ROAD_CORNER = at(positions::ScriptoriumDoor, -5, 1);
constexpr TilePos ROAD_TURN = at(positions::ScriptoriumDoor, -5, -2);
constexpr TilePos PATH_TOP = at(CHURCH, 5, 0);
constexpr TilePos PATH_FOOT = at(CHURCH, 5, 2);

RPG_NOINLINE int8_t sign(int16_t value) {
    return value > 0 ? 1 : value < 0 ? -1 : 0;
}

// Anselm walks a straight leg to `to`, and the traveler follows a tile behind him, both arriving
// together. The camera goes with them.
RPG_NOINLINE bool lead(TilePos from, TilePos to) {
    int16_t const across = (int16_t)to.x - from.x, down = (int16_t)to.y - from.y;
    uint16_t const tiles = (uint16_t)((across < 0 ? -across : across) + (down < 0 ? -down : down));
    // After a vertical leg the follower turns the corner before it, as the leader did.
    cutscene_walk(ANSELM, to, COURT_PACE);
    cutscene_walk(ALDEN, at(to, (int8_t)-sign(across), (int8_t)-sign(down)), COURT_PACE,
                  across ? CUTSCENE_WALK_DOWN_FIRST : CUTSCENE_WALK_STAY);
    cutscene_pan(to, tiles * TILE_PIXELS * COURT_PACE);
    return cutscene_wait_actors() && cutscene_wait_camera();
}

// In the scriptorium: Anselm gathers the copies, asks the traveler to come and goes out of the
// door with the traveler a few steps behind.
bool leave_scriptorium() {
    constexpr TilePos DESK = positions::AnselmDesk;

    cutscene_set_scene(DESK);
    // The monk sits where he always does, and the traveler stands before him.
    cutscene_place(ANSELM, MONK_ROW, DESK, SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, at(DESK, 0, 1), NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(30))
        return false;

    dialog::rubbings::copies_taken();

    // Out by the door, past the traveler's side. The traveler goes when he has passed.
    cutscene_walk(ANSELM, positions::ScriptoriumExit, ROOM_PACE, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait(56))
        return false;
    cutscene_walk(ALDEN, positions::ScriptoriumExit, ROOM_PACE, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_DOOR_OPEN);
    return cutscene_wait(40) && cutscene_fade_out(5);
}

// Out in the court, the two cross it to the abbot, who waits where he always does.
bool cross_the_court() {
    cutscene_set_scene(COURT_DOOR);
    cutscene_place(ANSELM, MONK_ROW, COURT_DOOR, WEST);
    cutscene_place(ALDEN, ALDEN_ROW, at(COURT_DOOR, 1, 0), WEST);
    cutscene_place(OSWIN, MONK_ROW, ABBOT, EAST);
    sfx_play(SFX_DOOR_CLOSE);
    if(!cutscene_fade_in(5) || !cutscene_wait(20))
        return false;

    return lead(COURT_DOOR, ROAD_CORNER) && lead(ROAD_CORNER, ROAD_TURN) &&
           lead(ROAD_TURN, PATH_TOP) && lead(PATH_TOP, PATH_FOOT) && lead(PATH_FOOT, MEETING);
}

// The abbot reads the copies, the brothers speak, and the abbot sends the traveler off.
bool give_the_copies() {
    if(!cutscene_wait(24))
        return false;
    dialog::rubbings::copies_arrive();

    // The abbot takes the sheets and reads them, one by one.
    if(!cutscene_wait(70))
        return false;
    dialog::rubbings::copies_read();
    if(!cutscene_wait(30))
        return false;
    dialog::rubbings::copies_charge();

    // The two brothers go into the church, the abbot first, and the traveler watches them go.
    cutscene_walk(OSWIN, CHURCH, ROOM_PACE, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait(40))
        return false;
    cutscene_walk(ANSELM, CHURCH, ROOM_PACE, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_DOOR_CLOSE);
    return cutscene_wait(60) && cutscene_fade_out(5);
}

} // namespace

bool cutscene_copies_taken() {
    return leave_scriptorium() && cross_the_court() && give_the_copies();
}
