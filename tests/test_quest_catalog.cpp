// Runtime checks of the quest machinery against a 200-quest catalog: flag subscriptions, cascades,
// bounded settling, conversation delivery, tracking, markers, consistency and a long Journal. The
// synthetic quests live in quest_catalog_registry.h, and this file reads their probe arrays.
#include "rpg.h"
#include "chunk.h"
#include "logic/npc_logic.h"
#include "cast.h"
#include "quest.h"
#include "quest_catalog_registry.h"
#include "runtime_workspace.h"
#include "story_stub.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;
#define CHECK(value)                                                                               \
    do {                                                                                           \
        ++checks;                                                                                  \
        if(!(value)) {                                                                             \
            fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #value);                        \
            exit(1);                                                                               \
        }                                                                                          \
    } while(0)

// Conversations are not under test here, so the dialog stubs only make the NPC library link.
bool dialog_show(char const PROGMEM*) {
    return true;
}

bool dialog_show(NPC_ID id, char const PROGMEM* words) {
    (void)id;
    return dialog_show(words);
}

bool dialog_ask(char const PROGMEM*) {
    return false;
}

bool dialog_ask(NPC_ID id, char const PROGMEM* question) {
    (void)id;
    return dialog_ask(question);
}

static QUEST_ID Q(uint8_t id) {
    return (QUEST_ID)id;
}

static void fresh() {
    game_new();
    quest_reset();
    memset(test_status, 0, sizeof(test_status));
    memset(test_talks, 0, sizeof(test_talks));
    memset(test_evaluations, 0, sizeof(test_evaluations));
    memset(test_starts, 0, sizeof(test_starts));
    memset(test_completions, 0, sizeof(test_completions));
}

static void catalog_shape() {
    static_assert(QUEST_ID_LIMIT == 201, "this build registers two hundred quests");
    CHECK(quest_status(QUEST_NONE) == QUEST_NOT_STARTED);
    CHECK(quest_status(Q(QUEST_ID_LIMIT)) == QUEST_NOT_STARTED);
    CHECK(!quest_start(Q(QUEST_ID_LIMIT)) && !quest_select(Q(200)));
    CHECK(!quest_listed(QUEST_NONE) && !quest_listed(Q(200)));
}

static void flag_subscriptions() {
    fresh();
    unsigned before = quest_evaluations;
    // The watchers are inactive, so the change is seen but no quest progresses.
    game.set_flag(QUEST_FLAG_GATE);
    quest_settle();
    CHECK(test_evaluations[2] == 0 && test_evaluations[11] == 0);
    CHECK(quest_evaluations == before);

    // Settling cleared the notification, so an active quest sees nothing until the next change.
    test_status[2] = QUEST_ACTIVE;
    quest_settle();
    CHECK(quest_evaluations == before);

    // Setting a flag that is already set is no change, so nothing is notified.
    game.set_flag(QUEST_FLAG_GATE);
    quest_settle();
    CHECK(quest_evaluations == before);

    // A real change reaches each subscriber once, and coalesces with a second change in the frame.
    game.clear_flag(QUEST_FLAG_GATE);
    game.set_flag(QUEST_FLAG_GATE);
    test_status[11] = QUEST_ACTIVE;
    quest_settle();
    CHECK(test_evaluations[2] == 1 && test_evaluations[11] == 1);
    CHECK(test_evaluations[3] == 0);

    // A flag that no quest watches notifies nothing, and invalid flag values are ignored.
    unsigned evaluations = quest_evaluations;
    game.set_flag(QUEST_FLAG_CHEST);
    game.toggle_flag(QUEST_FLAG_UNWATCHED);
    game.set_flag((FLAG)200);
    quest_settle();
    CHECK(quest_evaluations == evaluations);
}

static void cascade() {
    fresh();
    test_status[2] = test_status[3] = QUEST_ACTIVE;
    unsigned first = test_evaluations[2], second = test_evaluations[3];
    game.set_flag(QUEST_FLAG_GATE);
    quest_settle();
    // The gate's evaluation sets the nook, which schedules quest 3 in the next pass, deterministically.
    CHECK(test_evaluations[2] == first + 1 && test_evaluations[3] == second + 1);
    CHECK(game.get_flag(QUEST_FLAG_NOOK) && game.get_flag(QUEST_FLAG_BRIDGE));
    unsigned work = quest_evaluations;
    quest_settle();
    CHECK(quest_evaluations == work);
}

static void bounded_cycle() {
    fresh();
    test_status[10] = QUEST_ACTIVE;
    unsigned before = test_evaluations[10];
    game.set_flag(QUEST_FLAG_ORB);
    quest_settle();
    // Four passes per settle bound the frame. The last toggle still pends, so the work continues.
    CHECK(test_evaluations[10] - before == 4);
    quest_settle();
    CHECK(test_evaluations[10] - before == 8);
    // A reset discards the transient notification, which ends the cycle.
    quest_reset();
    quest_settle();
    CHECK(test_evaluations[10] - before == 8);
}

static void conversations() {
    fresh();
    quest_emit(NpcTalked<NPC_WANDERER>{});
    quest_emit(NpcTalked<NPC_WANDERER>{});
    CHECK(test_talks[4] == 2 && test_talks[5] == 0);
    // An NPC with no subscribers reaches no handler.
    quest_emit(NpcTalked<NPC_ARCHER>{});
    CHECK(test_talks[4] == 2 && test_talks[5] == 0);

    test_status[5] = QUEST_ACTIVE;
    CHECK(quest_select(Q(5)) && quest_selected() == Q(5));
    quest_emit(NpcTalked<NPC_VILLAGER>{});
    CHECK(test_talks[5] == 1 && test_completions[5] == 1 && test_status[5] == QUEST_COMPLETED);
    // Completion clears tracking, and the selection is not given to another quest.
    CHECK(quest_selected() == QUEST_NONE);
    // A repeated conversation delivers again but completes nothing new.
    quest_emit(NpcTalked<NPC_VILLAGER>{});
    CHECK(test_talks[5] == 2 && test_completions[5] == 1);
    // The shipping quest does not subscribe to the synthetic conversation.
    CHECK(quest_status(QUEST_GO_HOME) == QUEST_NOT_STARTED);
}

static void starts() {
    fresh();
    // A quest without start() cannot be started, and it stays unchanged.
    CHECK(!quest_start(Q(7)));
    CHECK(quest_status(Q(7)) == QUEST_NOT_STARTED && quest_selected() == QUEST_NONE);
    CHECK(quest_start(Q(8)) && test_starts[8] == 1);
    CHECK(quest_status(Q(8)) == QUEST_ACTIVE && quest_selected() == QUEST_NONE);
    CHECK(quest_select(Q(8)));
    // Starting again is idempotent, and it does not run start() again.
    CHECK(!quest_start(Q(8)) && test_starts[8] == 1);
    // A later start keeps the tracked quest.
    CHECK(quest_start(QUEST_GO_HOME) && quest_selected() == Q(8));
    CHECK(quest_select(QUEST_GO_HOME) && quest_selected() == QUEST_GO_HOME);
}

static void long_journal() {
    fresh();
    QuestJournal journal;
    auto refresh = [&] {
        QuestJournal::Build build;
        while(!build.step(journal)) {
        }
    };
    auto entry = [&](uint8_t row) {
        QUEST_ID id;
        journal.rows(row, &id, 1);
        return id;
    };
    refresh();
    CHECK(journal.count == 0 && entry(0) == QUEST_NONE);

    for(uint8_t id = 2; id < QUEST_ID_LIMIT; ++id)
        test_status[id] = (QUEST_STATUS)(id % 4);
    CHECK(!quest_listed(QUEST_GO_HOME));

    auto check_order = [&](QUEST_ID tracked) {
        uint8_t row = 0;
        if(tracked != QUEST_NONE)
            CHECK(entry(row++) == tracked);
        for(uint8_t status = QUEST_ACTIVE; status <= QUEST_FAILED; ++status) {
            for(uint8_t id = QUEST_ID_LIMIT - 1; id > QUEST_NONE; --id) {
                if(Q(id) != tracked && quest_status(Q(id)) == status)
                    CHECK(entry(row++) == Q(id));
            }
        }
        CHECK(journal.count == row && entry(row) == QUEST_NONE);
    };

    refresh();
    check_order(QUEST_NONE);
    CHECK(quest_select(Q(9)) && quest_selected() == Q(9));
    CHECK(!quest_select(Q(10)) && !quest_select(Q(11)));
    refresh();
    check_order(Q(9));

    // Replace the tracked quest and restore the selected quest to its ordered row.
    CHECK(quest_select(Q(5)));
    check_order(Q(5));
    quest_deselect();
    CHECK(entry(journal.active_row(Q(5))) == Q(5));
    check_order(QUEST_NONE);

    // The last row works with all 200 quests listed and can be promoted without copying rows.
    CHECK(quest_start(QUEST_GO_HOME));
    for(uint8_t id = 2; id < QUEST_ID_LIMIT; ++id)
        test_status[id] = QUEST_ACTIVE;
    refresh();
    CHECK(journal.count == 200 && entry(199) == QUEST_GO_HOME);
    check_order(QUEST_NONE);
    CHECK(quest_select(QUEST_GO_HOME));
    check_order(QUEST_GO_HOME);

    // A rebuilt sparse window crosses both group boundaries and skips long gaps in the bitsets.
    fresh();
    test_status[200] = test_status[6] = QUEST_ACTIVE;
    test_status[130] = QUEST_COMPLETED;
    test_status[5] = QUEST_FAILED;
    refresh();
    CHECK(journal.count == 4 && journal.active_row(Q(6)) == 1);
    QUEST_ID visible[4];
    journal.rows(1, visible, 4);
    CHECK(visible[0] == Q(6) && visible[1] == Q(130) && visible[2] == Q(5) &&
          visible[3] == QUEST_NONE);
    CHECK(journal.status(Q(200)) == QUEST_ACTIVE && journal.status(Q(130)) == QUEST_COMPLETED &&
          journal.status(Q(5)) == QUEST_FAILED && journal.status(Q(199)) == QUEST_NOT_STARTED);
}

static void markers() {
    fresh();
    TilePos marker;
    CHECK(!quest_marker(Q(6), AREA_OUTDOOR, marker));
    test_status[6] = QUEST_ACTIVE;
    CHECK(quest_marker(Q(6), AREA_OUTDOOR, marker) && marker == sites::SIGN);
    // The quest answers only for its own area, and the map shows only the tracked quest.
    CHECK(!quest_marker(Q(6), AREA_VILLAGE_INTERIORS, marker));
    CHECK(!quest_map_marker(AREA_OUTDOOR, marker));
    CHECK(quest_select(Q(6)) && quest_map_marker(AREA_OUTDOOR, marker) && marker == sites::SIGN);
    // A marker outside its map is refused, whatever the quest computed.
    test_status[9] = QUEST_ACTIVE;
    CHECK(!quest_marker(Q(9), AREA_OUTDOOR, marker));
    // Completion removes the marker and clears tracking after the settle.
    test_status[6] = QUEST_COMPLETED;
    quest_settle();
    CHECK(quest_selected() == QUEST_NONE && !quest_map_marker(AREA_OUTDOOR, marker));
}

static void consistency() {
    fresh();
    CHECK(quest_saved_state_valid());
    test_status[12] = QUEST_COMPLETED;
    CHECK(!quest_saved_state_valid());
    game.set_flag(QUEST_FLAG_CHEST);
    CHECK(quest_saved_state_valid());
    game.selected_quest = (QUEST_ID)QUEST_ID_LIMIT;
    CHECK(!quest_saved_state_valid());
    game.selected_quest = QUEST_NONE;

    // A tracked quest that completed without a settle is dropped by the restore.
    test_status[8] = QUEST_ACTIVE;
    CHECK(quest_select(Q(8)));
    test_status[8] = QUEST_COMPLETED;
    quest_restore();
    CHECK(quest_selected() == QUEST_NONE);
}

static void reset_discards_pending() {
    fresh();
    test_status[2] = QUEST_ACTIVE;
    game.set_flag(QUEST_FLAG_GATE);
    quest_reset();
    unsigned before = quest_evaluations;
    quest_settle();
    CHECK(quest_evaluations == before && test_evaluations[2] == 0);
}

// Three panels can wait. Later updates are not announced, but their rewards still apply.
static void notice_queue() {
    fresh();
    QuestNotice notice;
    CHECK(!quest_take_notice(notice));
    CHECK(quest_start(Q(8)) && quest_start(QUEST_GO_HOME));
    uint16_t gold = game.gold;
    uint8_t experience = game.party.members[0].experience;
    quest_award_reward(Q(5), 1, 2);
    quest_award_reward(Q(6), 1, 4);
    CHECK(game.gold == gold + 6 && game.party.members[0].experience == experience + 2);
    // The first three wait, oldest first; the fourth was dropped.
    CHECK(quest_take_notice(notice) && notice.quest == Q(8) && notice.started);
    CHECK(quest_take_notice(notice) && notice.quest == QUEST_GO_HOME && notice.started);
    CHECK(quest_take_notice(notice) && notice.quest == Q(5) && !notice.started &&
          notice.experience == 1 && notice.gold == 2);
    CHECK(!quest_take_notice(notice));
    // A taken notice frees its place.
    quest_award_reward(Q(6), 0, 1);
    CHECK(quest_take_notice(notice) && notice.quest == Q(6) && !quest_take_notice(notice));
}

// A battle overwrites the workspace. Afterwards nothing stale remains, a change that waited for
// evaluation is still seen, and victory code can queue a panel.
static void battle_handover() {
    fresh();
    test_status[2] = test_status[11] = QUEST_ACTIVE;
    game.set_flag(QUEST_FLAG_GATE);
    memset(&runtime_workspace, 0xA5, sizeof(runtime_workspace));
    quest_resume_after_battle();
    QuestNotice notice;
    CHECK(!quest_take_notice(notice) && !quest_take_level_ups().members);
    quest_award_reward(Q(5), 0, 1);
    unsigned before = quest_evaluations;
    quest_settle();
    CHECK(test_evaluations[2] == 1 && test_evaluations[11] == 1);
    // Every watcher is due again, and only the active two are evaluated.
    CHECK(quest_evaluations - before == 2 && test_evaluations[3] == 0);
    CHECK(quest_take_notice(notice) && notice.quest == Q(5));
}

static void quiet_frames() {
    fresh();
    test_status[2] = test_status[3] = QUEST_ACTIVE;
    unsigned before = quest_evaluations;
    for(int i = 0; i < 30; ++i)
        update_visible_world(0, false);
    // Ordinary frames with no flag change do no quest evaluation work.
    CHECK(quest_evaluations == before);
}

int main() {
    catalog_shape();
    flag_subscriptions();
    cascade();
    bounded_cycle();
    conversations();
    starts();
    long_journal();
    markers();
    consistency();
    reset_discards_pending();
    notice_queue();
    battle_handover();
    quiet_frames();
    printf("quest catalog checks passed: %u\n", checks);
    return 0;
}
