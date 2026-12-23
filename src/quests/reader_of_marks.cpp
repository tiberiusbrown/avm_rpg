#include "quests/reader_of_marks.h"

#include "dialog.h"
#include "logic/story.h"
#include "npc.h"

static constexpr uint8_t READER_EXPERIENCE = 15, READER_GOLD = 25;

// Bram asks the traveler to go and ask in Stonehaven. The request follows the report of The
// Missing Watchman, in the same conversation. A traveler who found Edda by another way first has
// nothing left to ask.
RPG_NOINLINE void reader_of_marks_begin() {
    if(game.get_flag(FLAG_READER_REPORTED))
        return;
    dialog::reader_of_marks::start();
    quest_start(QUEST_READER_OF_MARKS);
}

// Pell knows Odile through her letters. The other neighbors send Alden straight to Edda.
RPG_NOINLINE static void neighbor(NPC_ID id) {
    switch(id) {
        case NPC_JOSS:
            dialog::reader_of_marks::joss();
            break;
        case NPC_HESPER:
            dialog::reader_of_marks::hesper();
            break;
        case NPC_LOWEN:
            dialog::reader_of_marks::lowen();
            break;
        case NPC_PELL:
            dialog::reader_of_marks::pell();
            break;
        case NPC_DARA:
            dialog::reader_of_marks::dara();
            break;
        default:
            dialog::reader_of_marks::corin();
    }
    if(reader_of_marks_asking())
        game.set_flag(id == NPC_PELL ? FLAG_READER_ODILE : FLAG_READER_EDDA);
}

RPG_NOINLINE bool reader_of_marks_talk(NPC_ID id) {
    if(id >= NPC_JOSS && id <= NPC_CORIN) {
        neighbor(id);
        return true;
    }
    // Odile, asked about the marks, names the Archive and its keeper.
    if(id == NPC_ODILE && reader_of_marks_asking()) {
        dialog::reader_of_marks::odile();
        game.set_flag(FLAG_READER_EDDA);
        return true;
    }
    return false;
}

RPG_NOINLINE void reader_of_marks_read_notice() {
    dialog_show(dialog::reader_of_marks::notice());
    if(reader_of_marks_asking())
        game.set_flag(FLAG_READER_EDDA);
    rose_rumor(NPC_NONE);
    burglar_rumor(NPC_NONE);
}

// Edda is the end of the search, and she greets the traveler first. A traveler who comes straight
// to her, with nobody having asked, finishes the quest in the same conversation. Once she has
// taken up Rubbings, nothing is left of the first meeting.
RPG_NOINLINE void reader_of_marks_met_edda() {
    if(game.get_flag(FLAG_READER_REPORTED) || game.get_flag(FLAG_RUBBINGS_STARTED))
        return;
    dialog::rubbings::greeting();
    if(!game.get_flag(FLAG_READER_STARTED))
        quest_start(QUEST_READER_OF_MARKS);
    game.set_flag(FLAG_READER_REPORTED);
    quest_award_reward(QUEST_READER_OF_MARKS, READER_EXPERIENCE, READER_GOLD);
    story_show_rewards();
}
