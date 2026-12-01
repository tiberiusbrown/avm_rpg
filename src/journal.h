#ifndef JOURNAL_H
#define JOURNAL_H

#include "rpg.h"
#include "quest.h"
#include "text_wrap.h"

// The Journal is one full-width panel. Its list has JOURNAL_ROWS entries, and its detail view shows
// JOURNAL_DETAIL_LINES lines of a summary that was wrapped once when the quest opened.
inline constexpr uint8_t JOURNAL_WIDTH = 128;
inline constexpr uint8_t JOURNAL_ROWS = 4;
inline constexpr uint8_t JOURNAL_DETAIL_LINES = 4;
inline constexpr uint8_t JOURNAL_TEXT_WIDTH = 110;
// Summaries longer than this many lines are truncated. Native tests check the shipped summaries.
inline constexpr uint8_t JOURNAL_SUMMARY_LINES = 10;

struct JournalView {
    QuestJournal& quests;
    uint8_t selection = 0; // highlighted row among listed quests
    uint8_t first = 0;     // first visible quest row
    QUEST_ID visible[JOURNAL_ROWS]{};
    QUEST_ID open = QUEST_NONE;
    uint8_t scroll = 0; // first visible summary line
    uint8_t line_count = 0;
    uint8_t starts[JOURNAL_SUMMARY_LINES + 1]{};
};

// The Journal's summaries wrap at JOURNAL_TEXT_WIDTH. See text_wrap.
template <typename RangeWidth>
uint8_t journal_wrap(char const PROGMEM* text, RangeWidth range_width, uint8_t* starts,
                     uint8_t capacity) {
    return text_wrap(text, JOURNAL_TEXT_WIDTH, range_width, starts, capacity);
}

#endif
