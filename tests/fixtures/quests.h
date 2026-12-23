#pragma once

#include "quest.h"

// Engine tests run without the game's quests, whose state shares flags with the fixture enemies.
// These stand in for them and never start.
template <QUEST_ID ID> struct FixtureQuest {
    static QUEST_STATUS status() {
        return QUEST_NOT_STARTED;
    }

    static auto title() {
        return F("Fixture quest");
    }

    static auto summary() {
        return F("Never starts.");
    }
};

template <> struct Quest<QUEST_GO_HOME> : FixtureQuest<QUEST_GO_HOME> {};

template <> struct Quest<QUEST_GIANT_RAT> : FixtureQuest<QUEST_GIANT_RAT> {};

template <>
struct Quest<QUEST_TROUBLE_CLOSE_TO_HOME> : FixtureQuest<QUEST_TROUBLE_CLOSE_TO_HOME> {};

template <> struct Quest<QUEST_MISSING_WATCHMAN> : FixtureQuest<QUEST_MISSING_WATCHMAN> {};

template <> struct Quest<QUEST_CLEAR_THE_MINE> : FixtureQuest<QUEST_CLEAR_THE_MINE> {};

template <> struct Quest<QUEST_LOST_EXPLORER> : FixtureQuest<QUEST_LOST_EXPLORER> {};

template <> struct Quest<QUEST_COLD_IRON> : FixtureQuest<QUEST_COLD_IRON> {};

template <>
struct Quest<QUEST_BENEATH_STONEHAVEN> : FixtureQuest<QUEST_BENEATH_STONEHAVEN> {};
template <> struct Quest<QUEST_FALLEN_BROTHER> : FixtureQuest<QUEST_FALLEN_BROTHER> {};
template <> struct Quest<QUEST_FIFTH_SEAL> : FixtureQuest<QUEST_FIFTH_SEAL> {};
template <>
struct Quest<QUEST_HOLLOW_MOUNTAIN> : FixtureQuest<QUEST_HOLLOW_MOUNTAIN> {};
template <> struct Quest<QUEST_MADNESS> : FixtureQuest<QUEST_MADNESS> {};
template <> struct Quest<QUEST_LAST_CROSSING> : FixtureQuest<QUEST_LAST_CROSSING> {};
template <> struct Quest<QUEST_SHORTER_ROAD> : FixtureQuest<QUEST_SHORTER_ROAD> {};
template <> struct Quest<QUEST_RUBBINGS> : FixtureQuest<QUEST_RUBBINGS> {};

template <> struct Quest<QUEST_READER_OF_MARKS> : FixtureQuest<QUEST_READER_OF_MARKS> {};

template <> struct Quest<QUEST_CHAINS_BELOW> : FixtureQuest<QUEST_CHAINS_BELOW> {};

template <> struct Quest<QUEST_HUNGRY_MIRROR> : FixtureQuest<QUEST_HUNGRY_MIRROR> {};

template <> struct Quest<QUEST_MOON_HUNT> : FixtureQuest<QUEST_MOON_HUNT> {};

template <> struct Quest<QUEST_SERPENT_FORD> : FixtureQuest<QUEST_SERPENT_FORD> {};

template <> struct Quest<QUEST_BRIAR_QUEEN> : FixtureQuest<QUEST_BRIAR_QUEEN> {};

template <> struct Quest<QUEST_BELL_DEAD> : FixtureQuest<QUEST_BELL_DEAD> {};

template <> struct Quest<QUEST_BLACK_KNIGHT> : FixtureQuest<QUEST_BLACK_KNIGHT> {};

template <> struct Quest<QUEST_STOLEN_HOUR> : FixtureQuest<QUEST_STOLEN_HOUR> {};

template <> struct Quest<QUEST_GHOST_SHIP> : FixtureQuest<QUEST_GHOST_SHIP> {};

template <> struct Quest<QUEST_VANISHING_ACT> : FixtureQuest<QUEST_VANISHING_ACT> {};

template <> struct Quest<QUEST_UNBEATABLE> : FixtureQuest<QUEST_UNBEATABLE> {};

template <> struct Quest<QUEST_BACKWARD_BURGLAR> : FixtureQuest<QUEST_BACKWARD_BURGLAR> {};
template <> struct Quest<QUEST_FAMILIAR> : FixtureQuest<QUEST_FAMILIAR> {};
