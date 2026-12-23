#ifndef QUEST_H
#define QUEST_H

#include "rpg.h"
#include "quest_ids.h"

#include <type_traits>

// An update that waits for its panel. Packed, so that host copies differ from the guest's only in
// the width of the pointer.
#pragma pack(push, 1)

struct QuestNotice {
    QUEST_ID quest;
    bool started;                  // Otherwise a completion notice.
    char const PROGMEM* objective; // The first goal of a quest that started.
    uint8_t experience, gold;      // The reward of a quest that completed.
};

#pragma pack(pop)

// Panels that can wait at once. Updates beyond these are not announced; they still happen.
inline constexpr uint8_t QUEST_NOTICE_CAPACITY = 3;
// One bit per QUEST_ID, indexed by the ID itself so that ID 0 is never used.
inline constexpr uint8_t QUEST_BYTES = (QUEST_ID_LIMIT + 7) / 8;

// The quest state that is not saved. It lives in the exploration share of the runtime workspace.
struct QuestWorkspace {
    QuestNotice notices[QUEST_NOTICE_CAPACITY]; // The oldest first.
    uint8_t notice_count;
    LevelUpNotice level_ups;
    uint8_t pending[QUEST_BYTES]; // The quests due for evaluation.
    // The room that the traveler was last in, and its way out, so that the arrow does not search
    // all rooms on every frame. An area with a single exit is one room. A width of 0 means no room.
    uint8_t room_area, room_x, room_y, room_width, room_height;
    uint8_t exit_x, exit_y;

    bool in_room(uint8_t x, uint8_t y) const {
        return (uint8_t)(x - room_x) < room_width && (uint8_t)(y - room_y) < room_height;
    }
};

// Derived by each quest from game state on every query. No generic status is stored.
enum QUEST_STATUS : uint8_t { QUEST_NOT_STARTED, QUEST_ACTIVE, QUEST_COMPLETED, QUEST_FAILED };

// Event subscriptions. A FlagChanged subscription marks its quest for evaluate() at the next
// settle, when a flag actually changes. An NpcTalked subscription calls on(NpcTalked<ID>) once for
// each processed conversation, at the dialog's safe point.
template <FLAG FLAG_ID> struct FlagChanged {
    static_assert(FLAG_ID > FLAG_RESERVED && FLAG_ID < FLAG_COUNT, "invalid flag subscription");
    static constexpr bool is_event = true;
    static constexpr bool flag_event = true;
    static constexpr uint16_t key = FLAG_ID;
};

template <NPC_ID ID> struct NpcTalked {
    static_assert(ID > NPC_NONE && ID < NPC_ID_LIMIT, "invalid NPC identity for conversation event");
    static constexpr bool is_event = true;
    static constexpr bool flag_event = false;
    static constexpr uint16_t key = ID;
};

// Naming a member of the event type instantiates it, so its own checks run during validation.
template <typename> inline constexpr bool is_quest_event = false;
template <FLAG FLAG_ID> inline constexpr bool is_quest_event<FlagChanged<FLAG_ID>> = FlagChanged<FLAG_ID>::is_event;
template <NPC_ID ID> inline constexpr bool is_quest_event<NpcTalked<ID>> = NpcTalked<ID>::is_event;

template <typename...> inline constexpr bool all_unique = true;
template <typename FIRST, typename... REST>
inline constexpr bool all_unique<FIRST, REST...> =
    ((!std::is_same_v<FIRST, REST>) && ...) && all_unique<REST...>;

template <typename... EVENTS> struct Watch {
    static_assert((is_quest_event<EVENTS> && ...),
                  "unsupported event subscription; use FlagChanged or NpcTalked");
    static_assert(all_unique<EVENTS...>, "duplicate event subscription");

    static constexpr bool watches_flag(FLAG flag) {
        return ((EVENTS::flag_event && EVENTS::key == flag) || ...);
    }
};

// Each quest specializes Quest<ID> in its own header under src/quests. The primary template is
// never defined. A definition provides these members, with the signatures shown:
//   static QUEST_STATUS status();              required, derived from game state
//   static char const PROGMEM* title();        required, the Journal name
//   static char const PROGMEM* summary();      required, progress text for the current status
//   static char const PROGMEM* objective();    optional, nullptr when there is no goal
//   static bool marker(uint8_t area, TilePos& out);  optional map marker for the objective
//   static void start();                       optional, records the start fact
//   static bool consistent();                  optional save validation of quest state
//   static void evaluate();                    optional, for FlagChanged subscriptions
//   static void on(NpcTalked<ID>);             one per NpcTalked subscription
// Subscriptions are declared as `using Watches = Watch<...>;`. Quests without one never receive
// events. Queries are read-only; only start(), handlers and evaluate() may change game state.
template <QUEST_ID ID> struct Quest;

// The public API takes runtime IDs, and the compiled dispatch reaches only defined quests.
// QUEST_NONE and out-of-range IDs are never quests: queries answer as not started, and mutators
// refuse.
QUEST_STATUS quest_status(QUEST_ID id);
// Starts a not-started quest that defines start(). A started, completed or failed quest is left
// unchanged. Its start notice offers tracking.
bool quest_start(QUEST_ID id);
// Offers tracking for an already-active quest, such as a successor activated by a report flag.
// Call once at the relevant story transition, after any completion reward.
void quest_announce_start(QUEST_ID id);
char const PROGMEM* quest_title(QUEST_ID id);
char const PROGMEM* quest_summary(QUEST_ID id);
char const PROGMEM* quest_objective(QUEST_ID id);
// The quest's marker for an area, valid only while the quest is active and the position is in
// bounds for that area.
bool quest_marker(QUEST_ID id, uint8_t area, TilePos& out);

// Copy a fixed marker as immediate coordinates, with no stored map position.
template <TilePos POS> bool quest_fixed_marker(uint8_t area, TilePos& out) {
    if(area != POS.area)
        return false;
    out.area = POS.area;
    out.x = POS.x;
    out.y = POS.y;
    return true;
}

// Tracking is separate from status and from the Journal's highlight. Only an active quest can be
// tracked, and at most one quest is tracked at a time.
QUEST_ID quest_selected();
bool quest_select(QUEST_ID id);
void quest_deselect();
// The map carries one marker: the player's own, or else the tracked quest's. The player's marks a
// tile of the outdoor map. Placing it stops tracking and leaves the quest active; tracking a quest
// removes it.
void place_custom_marker(uint8_t x, uint8_t y);
void remove_custom_marker();
// The map's marker in an area. It is false when neither marker is in it.
bool quest_map_marker(uint8_t area, TilePos& out);
// The map's marker in the player's area, or the exit toward a marker in another one.
bool quest_exploration_marker(TilePos& out);

bool quest_listed(QUEST_ID id);

// Two status bits per quest for the paused Journal, with the tracked quest promoted at lookup.
struct QuestJournal {
    uint8_t count;

    struct Build {
        // Returns true when all quest statuses have been cached.
        bool step(QuestJournal& journal);

    private:
        uint8_t scanned = 0;
    };

    QUEST_STATUS status(QUEST_ID id) const;
    void rows(uint8_t first, QUEST_ID* output, uint8_t capacity) const;
    uint8_t active_row(QUEST_ID id) const;

private:
    static constexpr uint8_t STATUS_BYTES = (QUEST_ID_LIMIT - 1 + 7) / 8;
    uint8_t low[STATUS_BYTES];
    uint8_t high[STATUS_BYTES];
    uint8_t counts[4];

    uint8_t group_bits(uint8_t group, uint8_t byte) const;
};

// Records that a flag's value changed. Called by Game when a mutation changes a flag. Evaluation
// waits for quest_settle.
void quest_flag_changed(FLAG flag);
// Delivers a conversation to its subscribers at once, and keeps the tracked quest valid.
void quest_npc_talked(NPC_ID id);
template <NPC_ID ID> void quest_emit(NpcTalked<ID>) {
    quest_npc_talked(ID);
}
// Evaluates the pending quests in bounded passes. Anything left over stays pending for the next
// settle, and the tracked quest is cleared if it is no longer active.
void quest_settle();

// Grants XP, credits as much gold as the wallet can hold, and queues the quest's completion
// notice. Call once, after a successful completion transition.
void quest_award_reward(QUEST_ID quest, uint8_t experience, uint8_t gold);
bool quest_take_notice(QuestNotice& out);
LevelUpNotice quest_take_level_ups();
void render_quest_notice(QuestNotice const& notice);
// Clears transient evaluations and notices on a new game or a loaded save.
void quest_reset();
// A battle or a cutscene borrows the workspace that holds the transient quest state, so the
// waiting notices show first, and it calls this afterwards, before any code that follows it runs.
// The state starts empty, and every quest that watches a flag is due for evaluation again, so no
// change is lost.
void quest_resume_after_battle();
// Saved quest state is valid when the selection names a defined ID and every quest is consistent.
bool quest_saved_state_valid();
// Clears a stale selection after a successful load.
void quest_restore();

#ifndef RPG_AVM
// Host-only probe: the number of evaluate() calls made by quest_settle.
extern unsigned quest_evaluations;
#endif

#endif
