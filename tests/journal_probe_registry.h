#ifndef JOURNAL_PROBE_REGISTRY_H
#define JOURNAL_PROBE_REGISTRY_H

#include "quest_registry.h"

// Fill the Journal while retaining the shipping quests and screen. These quests have live status
// predicates so opening the list still exercises program-memory dispatch and saved flag reads.
template <QUEST_ID ID>
    requires(ID >= NUM_QUESTS)
struct Quest<ID> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_LASER_VAULT_SOLVED)) {
            if(ID == (QUEST_ID)199 || ID == (QUEST_ID)(NUM_QUESTS + 1))
                return QUEST_ACTIVE;
            return ID == (QUEST_ID)NUM_QUESTS ? QUEST_FAILED : QUEST_NOT_STARTED;
        }
        if(game.get_flag(FLAG_WATCHMAN_REPORTED) && ID % 4 == 0)
            return QUEST_FAILED;
        if(game.get_flag(FLAG_TROUBLE_REPORTED) && ID % 2 == 0)
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_HOME_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() { return F("Catalog Quest"); }
    static auto summary() { return F("A synthetic quest used to measure the full Journal."); }
};

#endif
