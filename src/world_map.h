#ifndef WORLD_MAP_H
#define WORLD_MAP_H

#include "rpg.h"
#include "world_assets.h"

inline constexpr int16_t MAP_SUBPIXELS = 16;
inline constexpr uint8_t MAP_DISPLAY_WIDTH = 128, MAP_DISPLAY_HEIGHT = 64;
inline constexpr uint16_t WORLD_MAP_WIDTH = OUTDOOR_WIDTH * WORLD_MAP_SCALE;
inline constexpr uint16_t WORLD_MAP_HEIGHT = OUTDOOR_HEIGHT * WORLD_MAP_SCALE;

// The map pixel at the middle of a tile. WORLD_MAP_SPRITE draws WORLD_MAP_SCALE pixels per tile.
constexpr int16_t world_map_pixel(int16_t tile) {
    return (int16_t)(tile * WORLD_MAP_SCALE + (WORLD_MAP_SCALE - 1) / 2);
}

struct MapAxis {
    int16_t position;
    int8_t direction = 0;
    uint8_t velocity = 0;
};

struct WorldMapView {
    MapAxis x, y;
    int16_t camera_x, camera_y;
};

constexpr int16_t map_pixel(MapAxis const& axis) {
    return (axis.position + MAP_SUBPIXELS / 2) / MAP_SUBPIXELS;
}

constexpr int16_t map_clamp(int16_t value, int16_t maximum) {
    return value < 0 ? 0 : value > maximum ? maximum : value;
}

constexpr int16_t map_camera_limit(uint16_t size, uint8_t screen) {
    return size > screen ? size - screen : 0;
}

constexpr WorldMapView open_world_map(int16_t x, int16_t y, uint16_t width, uint16_t height) {
    x = map_clamp(x, width - 1);
    y = map_clamp(y, height - 1);
    return {{(int16_t)(x * MAP_SUBPIXELS)},
            {(int16_t)(y * MAP_SUBPIXELS)},
            map_clamp(x - MAP_DISPLAY_WIDTH / 2, map_camera_limit(width, MAP_DISPLAY_WIDTH)),
            map_clamp(y - MAP_DISPLAY_HEIGHT / 2, map_camera_limit(height, MAP_DISPLAY_HEIGHT))};
}

inline void map_move_axis(MapAxis& axis, int8_t direction, uint8_t maximum, uint16_t size) {
    if(!direction) {
        axis.position = map_pixel(axis) * MAP_SUBPIXELS;
        axis.velocity = 0;
    } else {
        // Immediate precise tap; a held direction then accelerates over sixteen frames.
        bool fresh = direction != axis.direction;
        axis.velocity = fresh ? 0 : axis.velocity + 1 > maximum ? maximum : axis.velocity + 1;
        axis.position = map_clamp(axis.position + direction * (fresh ? maximum : axis.velocity),
                                  (size - 1) * MAP_SUBPIXELS);
    }
    axis.direction = direction;
}

constexpr int16_t map_follow(int16_t camera, int16_t cursor, uint16_t size, uint8_t screen) {
    constexpr int16_t MARGIN = 12;
    if(cursor < camera + MARGIN)
        camera = cursor - MARGIN;
    else if(cursor > camera + screen - 1 - MARGIN)
        camera = cursor - screen + 1 + MARGIN;
    return map_clamp(camera, map_camera_limit(size, screen));
}

// A tile's position on the map display, and whether that position lies on the 128x64 display. The
// player and quest markers share this mapping.
inline bool map_tile_on_screen(TilePos tile, WorldMapView const& view, int16_t& x, int16_t& y) {
    x = (int16_t)(world_map_pixel(tile.x) - view.camera_x);
    y = (int16_t)(world_map_pixel(tile.y) - view.camera_y);
    return x >= 0 && x < MAP_DISPLAY_WIDTH && y >= 0 && y < MAP_DISPLAY_HEIGHT;
}

// The popup that A opens over the Map screen. Without the player's marker its rows offer to place
// one or to cancel; with one, to move it to the cursor, to delete it, or to cancel.
struct MapPopup {
    uint8_t rows = 0; // Zero while closed.
    uint8_t choice = 0;
};

// What closing the popup asks for. Placing also moves a marker that exists.
enum MAP_CHOICE : uint8_t { MAP_NO_CHOICE, MAP_PLACE, MAP_DELETE, MAP_CANCEL };

constexpr MapPopup open_map_popup(bool marked) {
    return {(uint8_t)(marked ? 3 : 2), 0};
}

// Applies a frame's presses to the open popup. UP and DOWN move the highlight and wrap. A picks the
// highlighted row and B cancels, and either closes the popup.
inline MAP_CHOICE map_popup_press(MapPopup& popup, uint8_t pressed) {
    uint8_t const last = popup.rows - 1;
    if(pressed & (BTN_A | BTN_B)) {
        MAP_CHOICE chosen = MAP_CANCEL;
        if(!(pressed & BTN_B) && popup.choice != last)
            chosen = popup.choice ? MAP_DELETE : MAP_PLACE;
        popup = {};
        return chosen;
    }
    if(pressed & BTN_UP)
        popup.choice = popup.choice ? popup.choice - 1 : last;
    else if(pressed & BTN_DOWN)
        popup.choice = popup.choice == last ? 0 : popup.choice + 1;
    return MAP_NO_CHOICE;
}

// width and height are the map's size in map pixels.
inline void update_world_map(WorldMapView& view, uint8_t held, uint16_t width, uint16_t height) {
    int8_t dx = !!(held & BTN_RIGHT) - !!(held & BTN_LEFT);
    int8_t dy = !!(held & BTN_DOWN) - !!(held & BTN_UP);
    // Each axis accelerates independently to one pixel/frame.
    map_move_axis(view.x, dx, MAP_SUBPIXELS, width);
    map_move_axis(view.y, dy, MAP_SUBPIXELS, height);
    view.camera_x = map_follow(view.camera_x, map_pixel(view.x), width, MAP_DISPLAY_WIDTH);
    view.camera_y = map_follow(view.camera_y, map_pixel(view.y), height, MAP_DISPLAY_HEIGHT);
}

#endif
