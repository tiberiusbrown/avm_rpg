// Generated from assets/dialog by tools/compile_dialog.py; do not edit.
#pragma once
#include <stdint.h>

#include "rpg.h"

// Each function shows the boxes of one beat in order, and blocks until the player has read
// them. A beat that ends in a yes or no question returns the answer, and one that ends in
// options returns the choice. A text function returns its words, in program memory.

// On the guest a beat is inlined into its caller, so it adds no call to the stack.
#ifdef RPG_AVM
#define DIALOG_BEAT __attribute__((always_inline))
#else
#define DIALOG_BEAT
#endif

namespace dialog {

namespace abandoned_house {

DIALOG_BEAT void stuck();

} // namespace abandoned_house

namespace abbey {

DIALOG_BEAT void oswin();
DIALOG_BEAT void perrin();
DIALOG_BEAT void hollis();
DIALOG_BEAT void wendel();
DIALOG_BEAT void colm();
DIALOG_BEAT void ambrose();
DIALOG_BEAT void linus();
DIALOG_BEAT void benet();
DIALOG_BEAT void simeon();
DIALOG_BEAT void matthias();
DIALOG_BEAT void odo();
DIALOG_BEAT void gilbert();
DIALOG_BEAT void hugh();
DIALOG_BEAT void fabian();
DIALOG_BEAT void anselm();
DIALOG_BEAT void bede();
DIALOG_BEAT void cuthbert();

} // namespace abbey

namespace bell_of_the_dead {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Bell of the Dead");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Somebody rings the abbey's old bell every midnight, and the abbey has no bell "
             "ringer. Brother Cuthbert has not slept in a week. The oldest grave in the "
             "graveyard is the place to start.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("A knight's ghost rang the bell because nobody came to his funeral: the invitation "
             "went to the wrong abbey. His late honor guard is beaten and the ghost has gone. "
             "Brother Cuthbert will want to hear that the bell is quiet.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("The knight in the oldest grave rang the abbey's bell at midnight because his "
             "funeral invitation went to the wrong abbey. I beat his honor guard when it arrived "
             "two hundred years late, and he saluted and left. Brother Cuthbert slept through "
             "the night and paid me for it.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_grave() {
    return F("Go to the oldest grave in the abbey's graveyard");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Tell Brother Cuthbert that the bell is quiet");
}
DIALOG_BEAT constexpr char const PROGMEM* mercy_blade() {
    return F("You received a Mercy Blade!");
}
DIALOG_BEAT void complaint();
DIALOG_BEAT bool ask();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT bool knock();
DIALOG_BEAT void knock_decline();
DIALOG_BEAT void rising();
DIALOG_BEAT void book();
DIALOG_BEAT void guard();
DIALOG_BEAT void farewell();
DIALOG_BEAT void ambrose_quiet();
DIALOG_BEAT void odo_quiet();
DIALOG_BEAT void reward();
DIALOG_BEAT void substitute();
DIALOG_BEAT void thanks();
DIALOG_BEAT bool recruit_offer();
DIALOG_BEAT void recruit_join();
DIALOG_BEAT void recruit_full();
DIALOG_BEAT void recruit_decline();
DIALOG_BEAT void wilfrid();
DIALOG_BEAT void wilfrid_cabinet();
DIALOG_BEAT void wilfrid_after();
DIALOG_BEAT void jerome();
DIALOG_BEAT bool pillow();
DIALOG_BEAT void pillow_lifted();
DIALOG_BEAT void pillow_left();
DIALOG_BEAT void fabian_boots();
DIALOG_BEAT bool pendant_offer();
DIALOG_BEAT void pendant_sold();
DIALOG_BEAT void pendant_short();
DIALOG_BEAT void pendant_declined();

} // namespace bell_of_the_dead

namespace beneath_stonehaven {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Beneath Stonehaven");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_request() {
    return F("Malrec is still looking for the fifth seal. Anselm sent me to Edda at the "
             "Stonehaven Archive for a map of all five.");
}
DIALOG_BEAT constexpr char const PROGMEM* ask_edda() {
    return F("Ask Edda for the map");
}
DIALOG_BEAT constexpr char const PROGMEM* start() {
    return F("Edda has unlocked the Archive vault. The map of the five seals should be in the "
             "long case behind the stacks.");
}
DIALOG_BEAT constexpr char const PROGMEM* missing() {
    return F("The case held a receipt. Iven signed for the map when the Archive roof leaked. He "
             "works in the tollkeeper's office, northeast of the Keep.");
}
DIALOG_BEAT constexpr char const PROGMEM* below() {
    return F("Iven gave me the key to the undercroft. The locked door is in the east wing of the "
             "Keep. The map is in the old storeroom beyond the gates and floor traps.");
}
DIALOG_BEAT constexpr char const PROGMEM* carrying() {
    return F("The map is dry, and the ink is clear. I should take it back to Edda at the Archive.");
}
DIALOG_BEAT constexpr char const PROGMEM* done() {
    return F("The fifth seal lies beneath the clearing by the old mine near home. Malrec already "
             "tried to reach it. Edda says Tamsin is working on a crossing north of Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* vault() {
    return F("Search the Archive vault");
}
DIALOG_BEAT constexpr char const PROGMEM* office() {
    return F("Find Iven at the toll office");
}
DIALOG_BEAT constexpr char const PROGMEM* armory() {
    return F("Enter the Keep's east armory");
}
DIALOG_BEAT constexpr char const PROGMEM* gates() {
    return F("Wedge both gates");
}
DIALOG_BEAT constexpr char const PROGMEM* creatures() {
    return F("Clear the storeroom");
}
DIALOG_BEAT constexpr char const PROGMEM* recover() {
    return F("Take the map from its case");
}
DIALOG_BEAT constexpr char const PROGMEM* return_map() {
    return F("Bring the map to Edda");
}
DIALOG_BEAT constexpr char const PROGMEM* locked() {
    return F("Locked.");
}
DIALOG_BEAT constexpr char const PROGMEM* instructions() {
    return F("When the bars rise, the stone lights up. Push it north. Cross the spikes just "
             "after they sink. If you lose a boot, see the quartermaster.");
}
DIALOG_BEAT void unlock();
DIALOG_BEAT void receipt();
DIALOG_BEAT void empty();
DIALOG_BEAT void lead();
DIALOG_BEAT void greeting();
DIALOG_BEAT void request();
DIALOG_BEAT void boots();
DIALOG_BEAT void key();
DIALOG_BEAT void waiting();
DIALOG_BEAT void returned();
DIALOG_BEAT void bars();
DIALOG_BEAT void guard();
DIALOG_BEAT void dry();
DIALOG_BEAT void reading();
DIALOG_BEAT void road();
DIALOG_BEAT void boast();
DIALOG_BEAT void dragon();
DIALOG_BEAT void slime();
DIALOG_BEAT void keep();

} // namespace beneath_stonehaven

namespace bram {

DIALOG_BEAT void blocked();
DIALOG_BEAT void rat_reply();

} // namespace bram

namespace briar_queen {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Briar Queen");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Something has been eating the apples of the orchard in the east meadow, and its "
             "ladder, and for an afternoon Tessa's brother-in-law. I said I would go in and have "
             "it out with whatever it is.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("A giant spider and a pair of mushrooms held Tessa's orchard. I drove them out of "
             "the trees. Tessa is waiting at the gate to say her piece.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I cleared a giant spider and two mushrooms out of Tessa's orchard in the east "
             "meadow. She gave me her rosette from the orchard show.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_orchard() {
    return F("Go into the orchard in the east meadow");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Speak with Tessa at the orchard gate");
}
DIALOG_BEAT constexpr char const PROGMEM* tessas_rosette() {
    return F("You received Tessa's Rosette!");
}
DIALOG_BEAT constexpr char const PROGMEM* wolf_fang() {
    return F("You received a Wolf Fang!");
}
DIALOG_BEAT bool rumor();
DIALOG_BEAT void rumor_accept();
DIALOG_BEAT void rumor_decline();
DIALOG_BEAT void rumor_waiting();
DIALOG_BEAT void fang();
DIALOG_BEAT void horn();
DIALOG_BEAT void complaint();
DIALOG_BEAT bool ask();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT void fall();
DIALOG_BEAT void mushrooms();
DIALOG_BEAT void reward();
DIALOG_BEAT void thanks();
DIALOG_BEAT bool armor_offer();
DIALOG_BEAT void armor_sold();
DIALOG_BEAT void armor_short();
DIALOG_BEAT void armor_declined();
DIALOG_BEAT bool recruit_offer();
DIALOG_BEAT void recruit_join();
DIALOG_BEAT void recruit_full();
DIALOG_BEAT void recruit_decline();

} // namespace briar_queen

namespace chains_below {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Chains Below");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Hale's sister Marit rode the quarry lift down an hour ago and has not come up. "
             "Hale hears her old signal from the shaft: three knocks, which mean \"come get me\". "
             "He has to work the winch, so I said I would ride the cage down.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("I beat the goblins below the quarry lift and freed Marit. Hale is waiting at the "
             "quarry to hear it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I rode the quarry lift down, beat the goblins who held Marit, and brought her up "
             "to her brother. Hale gave me a Riveted Apron.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_lift() {
    return F("Ride the quarry lift down");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Tell Hale that Marit is safe");
}
DIALOG_BEAT constexpr char const PROGMEM* hoist() {
    return F("A cage hangs on a chain over a dark shaft. Far below, something knocks three times.");
}
DIALOG_BEAT constexpr char const PROGMEM* hoist_empty() {
    return F("The cage hangs still over the shaft. Nothing knocks.");
}
DIALOG_BEAT constexpr char const PROGMEM* hoist_belt() {
    return F("A worn tether belt hangs from the winch hook. Hale won't be riding down again, so "
             "you take it. You found a Tether Belt!");
}
DIALOG_BEAT constexpr char const PROGMEM* riveted_apron() {
    return F("You received a Riveted Apron!");
}
DIALOG_BEAT bool offer();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT bool ride();
DIALOG_BEAT void descent_ready();
DIALOG_BEAT void descent_call();
DIALOG_BEAT void reunion_arrive();
DIALOG_BEAT void reunion_meet();
DIALOG_BEAT void reward();
DIALOG_BEAT void thanks();

} // namespace chains_below

namespace chests {

DIALOG_BEAT constexpr char const PROGMEM* barn_cellar() {
    return F("You found 15 G and a Barn Fork!");
}
DIALOG_BEAT constexpr char const PROGMEM* village_caves() {
    return F("You found 20 G and a Leather Jerkin!");
}
DIALOG_BEAT constexpr char const PROGMEM* runic_cave() {
    return F("You found 20 G and Stonebreaker!");
}
DIALOG_BEAT constexpr char const PROGMEM* crystal_cave() {
    return F("You found 35 G and Scout Sandals!");
}
DIALOG_BEAT constexpr char const PROGMEM* laser_vault() {
    return F("You found 25 G and a Moon Shard!");
}
DIALOG_BEAT constexpr char const PROGMEM* inscription_shrine() {
    return F("You found 30 G and an Ash Cloak!");
}
DIALOG_BEAT constexpr char const PROGMEM* south_road() {
    return F("You found 15 G and a Hunter's Blade!");
}
DIALOG_BEAT constexpr char const PROGMEM* mine_goblins() {
    return F("You found 25 G and a Mud Sling!");
}
DIALOG_BEAT constexpr char const PROGMEM* mine_goblins_guarded() {
    return F("The goblins' chest is guarded.");
}
DIALOG_BEAT constexpr char const PROGMEM* mine_lights_out() {
    return F("You found 30 G and a Guard Vest!");
}
DIALOG_BEAT constexpr char const PROGMEM* sunken_cell() {
    return F("You found 30 G and a Firststrike Sword!");
}
DIALOG_BEAT constexpr char const PROGMEM* plateau() {
    return F("A pair of lead boots sits in this chest. Whoever climbed up here with them gave up "
             "and left them. You found Lead Boots!");
}
DIALOG_BEAT constexpr char const PROGMEM* lakeshore() {
    return F("The sluice keeper's chest holds a notched tally stick for counting coins, and "
             "nothing else. You found a Sluice Tally!");
}
DIALOG_BEAT constexpr char const PROGMEM* quarry_far() {
    return F("Whoever cut this terrace left their biggest hammer behind. You found a Siege "
             "Hammer!");
}
DIALOG_BEAT constexpr char const PROGMEM* watchtower_locker() {
    return F("Garrick left the key in the lock. Inside lie his old brass knuckles. You found a "
             "Brass Knuckle!");
}
DIALOG_BEAT constexpr char const PROGMEM* watchtower_locker_shut() {
    return F("The locker is padlocked. GARRICK is scratched into the lid, and Garrick has the "
             "key.");
}
DIALOG_BEAT constexpr char const PROGMEM* miner_locker() {
    return F("Hale's padlock hangs open, and a note lies inside: \"For the lift. Pull hard.\" You "
             "found a Winch Hook!");
}
DIALOG_BEAT constexpr char const PROGMEM* miner_locker_shut() {
    return F("HALE is burned into the lid of this tool locker. It is padlocked.");
}
DIALOG_BEAT constexpr char const PROGMEM* river_cloak() {
    return F("Somebody tucked this chest into the reeds on the north bank, below the ford, and "
             "left a dry cloak in it. The river has been at the lid. You found a River Cloak!");
}

} // namespace chests

namespace clear_the_mine {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Clear the Mine");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I cleared the southern mine of the skeleton, the goblins, and the giant rats. "
             "Brenna's crew can work again.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_cleared() {
    return F("The southern mine is clear. Foreman Brenna should hear of it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Foreman Brenna's crew reopened the southern mine, and strange creatures drove them "
             "out. I said I would clear it.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Report to Brenna");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_clear() {
    return F("Clear the southern mine");
}
DIALOG_BEAT constexpr char const PROGMEM* lantern_wick() {
    return F("You received a Lantern Wick!");
}
DIALOG_BEAT bool offer();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT void already_clear();
DIALOG_BEAT void report();
DIALOG_BEAT void wick();
DIALOG_BEAT void thanks();
DIALOG_BEAT bool recruit_offer();
DIALOG_BEAT void recruit_full();
DIALOG_BEAT void recruit_join();
DIALOG_BEAT void recruit_decline();
DIALOG_BEAT void tobin();
DIALOG_BEAT void tobin_started();
DIALOG_BEAT void tobin_clear();
DIALOG_BEAT void hale();
DIALOG_BEAT void hale_wheel();
DIALOG_BEAT void hale_started();
DIALOG_BEAT void hale_clear();

} // namespace clear_the_mine

namespace cold_iron {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Cold Iron");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Ulf, the smith of Stonehaven, can forge nothing that holds against what is coming "
             "out of the ground. He needs cold iron ore, and the miners at the old quarry have "
             "some. Tobin keeps their ore sacks.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_ore() {
    return F("I have the cold iron ore from Tobin. Ulf is waiting at his forge in Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_forged() {
    return F("Ulf took the cold iron ore to his forge and hammered it into a fang. It is "
             "cooling, and he is waiting to put it in my hand.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I brought cold iron ore from the old quarry to Ulf, and he forged me an Iron Fang "
             "from it.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_ore() {
    return F("Ask Tobin for ore");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_forge() {
    return F("Take the ore to Ulf");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_fang() {
    return F("Take the fang from Ulf");
}
DIALOG_BEAT constexpr char const PROGMEM* iron_fang() {
    return F("You received an Iron Fang!");
}
DIALOG_BEAT constexpr char const PROGMEM* ore_received() {
    return F("You received Cold Iron Ore!");
}
DIALOG_BEAT bool offer();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT void from_tobin();
DIALOG_BEAT void forge();
DIALOG_BEAT void forged();
DIALOG_BEAT void thanks();
DIALOG_BEAT void farewell();
DIALOG_BEAT bool iron_mail();
DIALOG_BEAT void iron_mail_sold();
DIALOG_BEAT void iron_mail_short();

} // namespace cold_iron

namespace fallen_brother {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Fallen Brother");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_request() {
    return F("Anselm recognized the pen strokes on the four marks. I should ask Father Oswin "
             "about them at the abbey church door.");
}
DIALOG_BEAT constexpr char const PROGMEM* request() {
    return F("Talk to Father Oswin");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Malrec stole a book of summoning spells from the abbey. Brother Matthias studied "
             "with him. I'll find him between the pews in the church.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_stair() {
    return F("Matthias heard footsteps under the dormitory. Malrec slept in the last bed on the "
             "right. I should examine the floor beside it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_cellar() {
    return F("A hidden stair leads down from the east end of the dormitory. Malrec left his "
             "experiments running.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_book() {
    return F("Malrec drew an island castle and a fifth seal in his notebook. Anselm might know "
             "the castle. Matthias will want to see this, too.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("Malrec is hiding at Venlor. He's still looking for the fifth seal. Anselm sent me "
             "to Edda at the Stonehaven Archive for a map.");
}
DIALOG_BEAT constexpr char const PROGMEM* pews() {
    return F("Find Matthias in the church");
}
DIALOG_BEAT constexpr char const PROGMEM* scratches() {
    return F("Inspect the dormitory floor");
}
DIALOG_BEAT constexpr char const PROGMEM* mirrors() {
    return F("Light the lock in the cellar");
}
DIALOG_BEAT constexpr char const PROGMEM* desk() {
    return F("Read Malrec's notebook");
}
DIALOG_BEAT constexpr char const PROGMEM* report() {
    return F("Show Anselm the notebook");
}
DIALOG_BEAT constexpr char const PROGMEM* notes() {
    return F("Experiment 12. Can a slime live in a cage? Yes. Can it get out? Also yes. Turn the "
             "mirrors to light the desk lock.");
}
DIALOG_BEAT void oswin();
DIALOG_BEAT void reminder();
DIALOG_BEAT void clue();
DIALOG_BEAT void search();
DIALOG_BEAT void locked();
DIALOG_BEAT void notebook();
DIALOG_BEAT void found();
DIALOG_BEAT bool recruit();
DIALOG_BEAT void full();
DIALOG_BEAT void decline();
DIALOG_BEAT void join();
DIALOG_BEAT void anselm();
DIALOG_BEAT void next();
DIALOG_BEAT void archive();
DIALOG_BEAT void oswin_after();
DIALOG_BEAT void directions();

} // namespace fallen_brother

namespace fifth_seal {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Fifth Seal");
}
DIALOG_BEAT constexpr char const PROGMEM* home() {
    return F("The fifth seal is under the old mine west of home. Sella tends the lights there. "
             "I'll ask her by the village lake. For a shortcut home, follow the north road out "
             "of Stonehaven and help Tamsin build her bridge.");
}
DIALOG_BEAT constexpr char const PROGMEM* home_bridge() {
    return F("The fifth seal is under the old mine west of home. From the bridge, follow the "
             "road west and turn north at the fork. Sella tends the mine lights. I should ask "
             "her by the village lake.");
}
DIALOG_BEAT constexpr char const PROGMEM* lights() {
    return F("Sella says the miners hid a stair behind the right-hand torch at the old mine. The "
             "clearing is west of the village. Malrec may already be on his way.");
}
DIALOG_BEAT constexpr char const PROGMEM* found() {
    return F("The right torch was a handle. Sella showed me the stairs down to the deeper "
             "workings. Somewhere below us is the last seal.");
}
DIALOG_BEAT constexpr char const PROGMEM* lake() {
    return F("Find Sella by the village lake");
}
DIALOG_BEAT constexpr char const PROGMEM* torch() {
    return F("Try the old mine's right torch");
}
DIALOG_BEAT void rook();
DIALOG_BEAT void maren();
DIALOG_BEAT void eliza();
DIALOG_BEAT void willa();
DIALOG_BEAT void watch();
DIALOG_BEAT void hint();
DIALOG_BEAT void shortcut();
DIALOG_BEAT void latch();
DIALOG_BEAT void below();
DIALOG_BEAT constexpr char const PROGMEM* stair() {
    return F("A narrow stair descends into the old workings. A cold draft stirs the lamp below.");
}

} // namespace fifth_seal

namespace finds {

DIALOG_BEAT constexpr char const PROGMEM* barn_rack_found() {
    return F("A rack of old farm tools hangs behind a slumped sack. One is a long, thin spear "
             "for prodding rats. You found a Needle Spear!");
}
DIALOG_BEAT constexpr char const PROGMEM* barn_rack_empty() {
    return F("The rack holds only rusty hooks now.");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_pot_found() {
    return F("The camp's cookpot is too heavy to lift. Under its lid, wrapped in oilcloth, lies "
             "a saber with a crack down the blade. It hits hard, but it saps whoever swings it. "
             "You found a Cracked Saber!");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_pot_empty() {
    return F("The pot is cracked and empty.");
}
DIALOG_BEAT constexpr char const PROGMEM* hollow_log_found() {
    return F("A leather strap sticks out of the hollow trunk. Someone stashed a shield inside "
             "and never came back for it. You found an Oak Shield!");
}
DIALOG_BEAT constexpr char const PROGMEM* hollow_log_empty() {
    return F("The hollow trunk holds a few beetles and no more shields.");
}
DIALOG_BEAT constexpr char const PROGMEM* quarry_tools_found() {
    return F("The crew's old tool rack still holds pickaxes, shovels, and a jagged halberd that "
             "someone sharpened for the rats below. You found a Jagged Halberd!");
}
DIALOG_BEAT constexpr char const PROGMEM* quarry_tools_empty() {
    return F("Rusty pickaxes and shovels. The halberd's hook on the rack is bare.");
}
DIALOG_BEAT constexpr char const PROGMEM* ruin_niche_found() {
    return F("A loose stone in the broken wall hides a niche. A guard's plate lies inside, made "
             "to stand against a wall. You found Wallguard Armor!");
}
DIALOG_BEAT constexpr char const PROGMEM* ruin_niche_empty() {
    return F("The niche behind the loose stone is empty.");
}
DIALOG_BEAT constexpr char const PROGMEM* split_button_found() {
    return F("Under the three names, a split button holds the cuff shut by a single thread. It "
             "has been cut off and sewn back on more times than the names. You found a Split "
             "Button!");
}
DIALOG_BEAT constexpr char const PROGMEM* shared_cup_wait() {
    return F("A place is laid at the end of the table: a bowl, a spoon, and a cup, with nobody "
             "sitting there. Someone in the kitchen would know whose.");
}
DIALOG_BEAT constexpr char const PROGMEM* shared_cup_found() {
    return F("Gilbert nods at the empty place, and the cup beside the bowl is warm. There is "
             "always room at this table. You found a Shared Cup!");
}
DIALOG_BEAT constexpr char const PROGMEM* shared_cup_empty() {
    return F("The spare place is laid for the next traveler. The bowl is clean.");
}
DIALOG_BEAT constexpr char const PROGMEM* reed_armor_found() {
    return F("A coat of woven reeds lies folded on the bench, with a note: \"For whoever waves "
             "back.\" You found Reed Armor!");
}
DIALOG_BEAT constexpr char const PROGMEM* reed_armor_empty() {
    return F("The bench holds a bait tin and a note that says \"Taken. Thank you for waving.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* reed_armor_wait() {
    return F("The bench holds a bait tin and a note that says \"Back soon. Gone to wave at the "
             "river.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* thorn_pike_found() {
    return F("A long pole with a thorned iron head is wedged between the roots of this old "
             "trunk, beside a curtain of web. Someone braced it here and ran. You found a Thorn "
             "Pike!");
}
DIALOG_BEAT constexpr char const PROGMEM* thorn_pike_empty() {
    return F("The roots hold a few torn strands of web, and no more poles.");
}
DIALOG_BEAT constexpr char const PROGMEM* thorn_ring_found() {
    return F("A ring of hawthorn twigs hangs in the web in the hollow of the old tree, as if the "
             "spider had been keeping it. You found a Thorn Ring!");
}
DIALOG_BEAT constexpr char const PROGMEM* thorn_ring_empty() {
    return F("The hollow in the old tree is empty. A few dry strands of web stir in it.");
}
DIALOG_BEAT constexpr char const PROGMEM* thorn_ring_wait() {
    return F("The hollow of this old tree is thick with web, and something in the web is "
             "watching. Not yet.");
}
DIALOG_BEAT constexpr char const PROGMEM* woodcut_axe_found() {
    return F("A woodcutter's axe stands in the chopping block at the orchard's far edge, as if "
             "its owner meant to come back for it. You found a Woodcut Axe!");
}
DIALOG_BEAT constexpr char const PROGMEM* woodcut_axe_empty() {
    return F("The chopping block is scarred with cuts, and holds no more axes.");
}
DIALOG_BEAT constexpr char const PROGMEM* hopper_vest_found() {
    return F("Beside the gate, a rack of picking gear holds baskets, a short ladder, and a vest "
             "with a great many pockets. You found a Hopper Vest!");
}
DIALOG_BEAT constexpr char const PROGMEM* hopper_vest_empty() {
    return F("Baskets, a short ladder, and a hook for a vest that has gone.");
}
DIALOG_BEAT constexpr char const PROGMEM* ram_horn_found() {
    return F("A ram's horn lies in the grass by the upper meadow gate, where somebody dropped "
             "it. You found a Ram Horn!");
}
DIALOG_BEAT constexpr char const PROGMEM* ram_horn_empty() {
    return F("The grass by the gate is trampled flat where a horn used to lie.");
}
DIALOG_BEAT constexpr char const PROGMEM* grave_token_found() {
    return F("A small iron token lies on the oldest grave, stamped with a bell, where the "
             "knight's hand rested a moment ago. You found a Grave Token!");
}
DIALOG_BEAT constexpr char const PROGMEM* grave_token_empty() {
    return F("The oldest stone is quiet. A rusted sword lies across it, and a bell is carved at "
             "its head.");
}
DIALOG_BEAT constexpr char const PROGMEM* hare_boots_found() {
    return F("Behind the hives, under the low branches of the old oak, a pair of light boots "
             "stands tucked into the roots, as if somebody meant to run. You found Hare Boots!");
}
DIALOG_BEAT constexpr char const PROGMEM* hare_boots_empty() {
    return F("Dry leaves and an acorn cup lie in the roots of the oak, where a pair of boots "
             "stood.");
}
DIALOG_BEAT constexpr char const PROGMEM* field_robe_found() {
    return F("A parcel wrapped in oilcloth lies on the workshop bench, tied with a tag that says "
             "\"For the next dry traveler.\" You found a Field Robe!");
}
DIALOG_BEAT constexpr char const PROGMEM* field_robe_empty() {
    return F("The workshop bench holds a square of oilcloth and a loop of string.");
}
DIALOG_BEAT constexpr char const PROGMEM* siphon_tooth_found() {
    return F("Something small and pointed lies in the wet grass where the slime sat: a tooth, "
             "longer than a finger and cold to the touch. You found a Siphon Tooth!");
}

} // namespace finds

namespace giant_rat {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Eliza's Giant Rat");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I got rid of the giant rat in Eliza's home.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_defeated() {
    return F("The giant rat is gone. Eliza is waiting for me at my home.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_accepted() {
    return F("There's a giant rat inside Eliza's home. She asked me to get rid of it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Eliza has been looking for me. She needs my help.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_talk() {
    return F("Talk to Eliza");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_return() {
    return F("Go back to Eliza");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_home() {
    return F("Go to Eliza's home");
}
DIALOG_BEAT void greeting();
DIALOG_BEAT void plea();
DIALOG_BEAT void thanks();
DIALOG_BEAT void waiting();
DIALOG_BEAT void sighting();
DIALOG_BEAT void party_hint();
DIALOG_BEAT void report();
DIALOG_BEAT void advice();
DIALOG_BEAT void supplies_hint();
DIALOG_BEAT void grateful();

} // namespace giant_rat

namespace go_home {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Go Home");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I made it home.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_left_clearing() {
    return F("I'm out of the clearing. My home is in the village to the east.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_boulders() {
    return F("Boulders rolled into the way out while I slept. I have to push them aside to make "
             "an exit.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("I dozed off in the forest clearing west of the village. The way out is to the east.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_home() {
    return F("Go to your home");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_boulders() {
    return F("Push the boulders aside");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_leave() {
    return F("Leave the clearing");
}
DIALOG_BEAT void waking();
DIALOG_BEAT void which_way();
DIALOG_BEAT void journal_hint();
DIALOG_BEAT void boulders();

} // namespace go_home

namespace hollow_mountain {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Hollow Mountain");
}
DIALOG_BEAT constexpr char const PROGMEM* rails() {
    return F("Malrec's after the last seal. Sella's stair leads down to the old workings. The "
             "rails run east, straight into a wall of planks.");
}
DIALOG_BEAT constexpr char const PROGMEM* loaded() {
    return F("The points are set. A cart full of rocks ought to make a fine door.");
}
DIALOG_BEAT constexpr char const PROGMEM* water() {
    return F("The cart made short work of those boards. Somewhere near the flooded rails there's "
             "got to be a way to let the water out.");
}
DIALOG_BEAT constexpr char const PROGMEM* river() {
    return F("The rails come out of the water and turn west. Stones rise out of the river when "
             "the crystal flashes. I'll have to move before they sink.");
}
DIALOG_BEAT constexpr char const PROGMEM* chamber() {
    return F("The rail gate's open. It's a straight run south to Sella's stair. The seal is "
             "through the north tunnel.");
}
DIALOG_BEAT constexpr char const PROGMEM* pack() {
    return F("Malrec broke the last seal. A pack of monsters ran up the rails toward home! I've "
             "got the key to Venlor, but first I've got to warn Bram at the village bridge.");
}
DIALOG_BEAT constexpr char const PROGMEM* done() {
    return F("Bram's raising the alarm. Malrec got away, but I have the key to his keep at "
             "Venlor. And I finally got to see his face when he summoned a slime.");
}
DIALOG_BEAT constexpr char const PROGMEM* stairs() {
    return F("Descend the stair by Sella");
}
DIALOG_BEAT constexpr char const PROGMEM* points() {
    return F("Turn the switch by the cart");
}
DIALOG_BEAT constexpr char const PROGMEM* release() {
    return F("Release the loaded cart");
}
DIALOG_BEAT constexpr char const PROGMEM* drain() {
    return F("Drain the flooded rails");
}
DIALOG_BEAT constexpr char const PROGMEM* cross() {
    return F("Cross the river west");
}
DIALOG_BEAT constexpr char const PROGMEM* enter() {
    return F("Enter the north tunnel");
}
DIALOG_BEAT constexpr char const PROGMEM* warn() {
    return F("Warn Bram at the village bridge");
}
DIALOG_BEAT constexpr char const PROGMEM* siding() {
    return F("The rails curve into a stack of crates. Better set the points first.");
}
DIALOG_BEAT constexpr char const PROGMEM* click() {
    return F("The rails snap into place. The cart now points straight at the barricade.");
}
DIALOG_BEAT constexpr char const PROGMEM* sluice() {
    return F("Water rushes down a shaft. The rails north are clear.");
}
DIALOG_BEAT constexpr char const PROGMEM* barred() {
    return F("The gate opens from the other side.");
}
DIALOG_BEAT constexpr char const PROGMEM* shortcut() {
    return F("The gate slides up. South to the stair, north to the seal.");
}
DIALOG_BEAT void meeting();
DIALOG_BEAT void triumph();
DIALOG_BEAT void disappointment();
DIALOG_BEAT void key();
DIALOG_BEAT void escape();
DIALOG_BEAT void alarm();
DIALOG_BEAT void hurry();

} // namespace hollow_mountain

namespace hungry_mirror {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Hungry Mirror");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Petra says she waved at the girl in the old house's mirror, the girl waved back, "
             "and then her sandwich was gone. I said I would look at the glass.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_solved() {
    return F("I led the light across the mirror room to the girl in the glass. She gave back a "
             "sandwich with a bite out of it, said sorry, and faded. Petra is waiting to hear.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I got Petra's sandwich back from the girl in the old house's mirror. Petra "
             "wouldn't touch it, and gave me a Moonweave Robe instead.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_mirror() {
    return F("Look into the mirror in the old house");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Tell Petra about the girl in the glass");
}
DIALOG_BEAT constexpr char const PROGMEM* moonweave_robe() {
    return F("You received a Moonweave Robe!");
}
DIALOG_BEAT constexpr char const PROGMEM* glass() {
    return F("Your reflection waves. You wave back, and then feel a little foolish.");
}
DIALOG_BEAT constexpr char const PROGMEM* glass_quiet() {
    return F("The glass is only glass now. Your reflection waves, and keeps its hands to itself.");
}
DIALOG_BEAT constexpr char const PROGMEM* portrait() {
    return F("A framed portrait of a pale girl, looking well fed. A few crumbs have gathered "
             "beneath the frame.");
}
DIALOG_BEAT bool offer();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT void ripple();
DIALOG_BEAT void sandwich();
DIALOG_BEAT void reward();
DIALOG_BEAT void thanks();

} // namespace hungry_mirror

namespace inn {

DIALOG_BEAT bool offer();
DIALOG_BEAT void directions();
DIALOG_BEAT void declined();
DIALOG_BEAT void short_of_gold();
DIALOG_BEAT void reserved();
DIALOG_BEAT void unpaid();
DIALOG_BEAT void taken();
DIALOG_BEAT void rested();
DIALOG_BEAT void isolde();
DIALOG_BEAT void isolde_open();
DIALOG_BEAT void fenn();
DIALOG_BEAT void fenn_coat();
DIALOG_BEAT void odile();

} // namespace inn

namespace inscription_shrine {

DIALOG_BEAT void lantern();

} // namespace inscription_shrine

namespace last_crossing {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Last Crossing");
}
DIALOG_BEAT constexpr char const PROGMEM* lane() {
    return F("Bram's ringing the bell. Eliza's taking families in and Corwin's making beds at "
             "the inn. There's a giant bat in the lane by the barn. Nobody's seen Rook since it "
             "came down.");
}
DIALOG_BEAT constexpr char const PROGMEM* barn() {
    return F("The lane's clear. Rook ran into the barn when the bat swooped down. I'd better "
             "look behind the crates.");
}
DIALOG_BEAT constexpr char const PROGMEM* bridge() {
    return F("Rook's safe at the inn. More monsters are coming up the south road from the ruin. "
             "Bram's on the south bank. I can ask him who's covering the inn and the pond before "
             "we take our stand.");
}
DIALOG_BEAT constexpr char const PROGMEM* giant() {
    return F("We held the bridge, but there's something much bigger coming up the road. I should "
             "patch everyone up and ask Bram if Pell can reach us in time. He'll need Tamsin's "
             "bridge.");
}
DIALOG_BEAT constexpr char const PROGMEM* archive() {
    return F("The bridge held! Edda's come all the way from Stonehaven with Malrec's notebook. "
             "She's waiting on the north bank.");
}
DIALOG_BEAT constexpr char const PROGMEM* done() {
    return F("Every monster Malrec summons comes through the same circle. Break it and he's "
             "finished. I've got the key to Venlor's keep. The castle is on the island in the "
             "northeast.");
}
DIALOG_BEAT constexpr char const PROGMEM* fight() {
    return F("Clear the lane by the barn");
}
DIALOG_BEAT constexpr char const PROGMEM* rescue() {
    return F("Find Rook behind the barn crates");
}
DIALOG_BEAT constexpr char const PROGMEM* meet() {
    return F("Meet Bram on the south bank");
}
DIALOG_BEAT constexpr char const PROGMEM* stand() {
    return F("Return to Bram for the giant");
}
DIALOG_BEAT constexpr char const PROGMEM* edda() {
    return F("Meet Edda on the north bank");
}
DIALOG_BEAT void orders();
DIALOG_BEAT void find();
DIALOG_BEAT void shelter();
DIALOG_BEAT void beds();
DIALOG_BEAT void hidden();
DIALOG_BEAT void found();
DIALOG_BEAT void safe();
DIALOG_BEAT void thanks();
DIALOG_BEAT void pledge();
DIALOG_BEAT void inn_open();
DIALOG_BEAT void inn_guarded();
DIALOG_BEAT void pond_open();
DIALOG_BEAT void pond_guarded();
DIALOG_BEAT void duel();
DIALOG_BEAT void relief();
DIALOG_BEAT void smith_offer();
DIALOG_BEAT void smith_ready();
DIALOG_BEAT bool defend();
DIALOG_BEAT void east_open();
DIALOG_BEAT void east_guarded();
DIALOG_BEAT void wait();
DIALOG_BEAT void pell();
DIALOG_BEAT void miners();
DIALOG_BEAT void pond();
DIALOG_BEAT void watch();
DIALOG_BEAT void charge();
DIALOG_BEAT void rumble();
DIALOG_BEAT void supplies();
DIALOG_BEAT void aid();
DIALOG_BEAT bool ready();
DIALOG_BEAT void late();
DIALOG_BEAT void held();
DIALOG_BEAT void bank();
DIALOG_BEAT void quiet();
DIALOG_BEAT void notebook();

} // namespace last_crossing

namespace lost_explorer {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Lost Explorer");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Nessa's friend Jory crossed the southern bridge before the creatures appeared, and "
             "never came back. He spoke of fallen stones south of the river.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_freed() {
    return F("I opened the cell that Jory was shut in, under the fallen stones.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_found() {
    return F("Jory is out of the cell and safe. Nessa should hear of it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I found Jory shut in a cell under the fallen stones and let him out. Nessa knows "
             "that he is safe.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_find() {
    return F("Find Jory");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_speak() {
    return F("Speak with Jory");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Tell Nessa");
}
DIALOG_BEAT void barn();
DIALOG_BEAT void call();
DIALOG_BEAT void returned();
DIALOG_BEAT void request();
DIALOG_BEAT void waiting();
DIALOG_BEAT void report();
DIALOG_BEAT void farewell();
DIALOG_BEAT void bars();
DIALOG_BEAT void freed();
DIALOG_BEAT void thanks();
DIALOG_BEAT bool offer();
DIALOG_BEAT void full();
DIALOG_BEAT void join();
DIALOG_BEAT void decline();
DIALOG_BEAT void leaving();
DIALOG_BEAT void home();

} // namespace lost_explorer

namespace madness {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Malrec's Madness");
}
DIALOG_BEAT constexpr char const PROGMEM* journey() {
    return F("I've got the key. Venlor is on the island in the northeast. Take the north fork "
             "between Stonehaven and the village crossing. Follow the road over the timber "
             "bridge. Malrec's circle is somewhere inside.");
}
DIALOG_BEAT constexpr char const PROGMEM* idols() {
    return F("Three statues of Malrec. One throne. Press A to turn each statue toward the "
             "throne. Even his own statues have to admire him.");
}
DIALOG_BEAT constexpr char const PROGMEM* dinner() {
    return F("The door beyond the throne has opened. Giant rats have taken over the banquet "
             "hall. Clear the hall to reach the cells.");
}
DIALOG_BEAT constexpr char const PROGMEM* cells() {
    return F("The rats have gone. Head north past the library and treasury. The prisoners have "
             "broken out of the cells.");
}
DIALOG_BEAT constexpr char const PROGMEM* chamber() {
    return F("The door beyond the cells leads to Malrec. Face the middle of the circle and press "
             "A. I can leave to rest between fights.");
}
DIALOG_BEAT constexpr char const PROGMEM* more() {
    return F("Malrec's got another page of monsters. Face the center of the circle when I'm "
             "ready for the next lot.");
}
DIALOG_BEAT constexpr char const PROGMEM* duel() {
    return F("Malrec's fighting me himself. He can vanish, throw spells, and summon help. Face "
             "the center of the circle when I'm ready.");
}
DIALOG_BEAT constexpr char const PROGMEM* last() {
    return F("Malrec's down. He's reaching for the book again. Somehow I don't like the look of "
             "that page. Face Malrec and press A to stop him.");
}
DIALOG_BEAT constexpr char const PROGMEM* break_it() {
    return F("The dragon's gone. I need to break the circle before Malrec can summon anything "
             "else. Press A facing its center.");
}
DIALOG_BEAT constexpr char const PROGMEM* home() {
    return F("The book is going back to the abbey. The brothers can mend the seals. There's only "
             "one place I want to go. Home.");
}
DIALOG_BEAT constexpr char const PROGMEM* done() {
    return F("The circle is broken. Malrec won't be summoning any more monsters. The ones "
             "already here are still out there. But first, pie.");
}
DIALOG_BEAT constexpr char const PROGMEM* enter() {
    return F("Unlock Venlor's keep");
}
DIALOG_BEAT constexpr char const PROGMEM* turn() {
    return F("Turn statues toward the throne");
}
DIALOG_BEAT constexpr char const PROGMEM* feast() {
    return F("Clear the banquet hall");
}
DIALOG_BEAT constexpr char const PROGMEM* escapees() {
    return F("Clear the cells");
}
DIALOG_BEAT constexpr char const PROGMEM* confront() {
    return F("Find Malrec's circle");
}
DIALOG_BEAT constexpr char const PROGMEM* second() {
    return F("Face the next summons");
}
DIALOG_BEAT constexpr char const PROGMEM* wizard() {
    return F("Defeat Malrec");
}
DIALOG_BEAT constexpr char const PROGMEM* beast() {
    return F("Stop Malrec's last spell");
}
DIALOG_BEAT constexpr char const PROGMEM* smash() {
    return F("Break the summoning circle");
}
DIALOG_BEAT constexpr char const PROGMEM* return_home() {
    return F("Go to your home");
}
DIALOG_BEAT constexpr char const PROGMEM* locked() {
    return F("The keep is locked. Someone has scratched a large M into the brass.");
}
DIALOG_BEAT constexpr char const PROGMEM* wait() {
    return F("I have the key, but the village needs me. I'd better find out how to stop the "
             "spells before I go in.");
}
DIALOG_BEAT constexpr char const PROGMEM* sign() {
    return F("VENLOR\nFuture capital of the world.\nNo visitors.");
}
DIALOG_BEAT constexpr char const PROGMEM* plaque() {
    return F("By royal decree, all eyes upon the throne. Turn each likeness a quarter turn with "
             "A. No touching the throne.");
}
DIALOG_BEAT constexpr char const PROGMEM* book() {
    return F("The Life of Malrec, by Malrec. Volume I ends with his coronation. The next eleven "
             "volumes are blank.");
}
DIALOG_BEAT constexpr char const PROGMEM* label() {
    return F("DRAGONS\nKeep door shut at all times.");
}
DIALOG_BEAT constexpr char const PROGMEM* animals() {
    return F("Prisoners who have eaten their keepers will receive no supper.");
}
DIALOG_BEAT constexpr char const PROGMEM* shut() {
    return F("Something is holding the bars down. There are rats all over the banquet table.");
}
DIALOG_BEAT constexpr char const PROGMEM* empty() {
    return F("The crown is still here. It's nailed to the cushion.");
}
DIALOG_BEAT constexpr char const PROGMEM* board() {
    return F("Village, six miles. Someone's crossed it out and written \"Half a pair of soles.\"");
}
DIALOG_BEAT void treasure();
DIALOG_BEAT void aligned();
DIALOG_BEAT void opened();
DIALOG_BEAT void cleared();
DIALOG_BEAT void missing();
DIALOG_BEAT void challenge();
DIALOG_BEAT void again();
DIALOG_BEAT void myself();
DIALOG_BEAT void underline();
DIALOG_BEAT void triumph();
DIALOG_BEAT void wrong_way();
DIALOG_BEAT void angry();
DIALOG_BEAT void pause();
DIALOG_BEAT void fallen();
DIALOG_BEAT void victory();
DIALOG_BEAT void quiet();
enum class SENTENCE : uint8_t { ABBEY, KEEP };
DIALOG_BEAT SENTENCE sentence();
DIALOG_BEAT void abbey();
DIALOG_BEAT void prison();
DIALOG_BEAT void chores();
DIALOG_BEAT void complaint();
DIALOG_BEAT void pie();
DIALOG_BEAT void after();

} // namespace madness

namespace missing_watchman {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Missing Watchman");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("Garrick is safe. Monuments like the ruin stand across the region; someone in "
             "Stonehaven may know more.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_ruin() {
    return F("The ruin bears a mark like the one by the mine. Garrick went to Bram, and I should "
             "join them.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_leading() {
    return F("Garrick is showing me a ruin where he saw creatures appear out of thin air.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Garrick went to the old watchtower down the south road and hasn't come back.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_cleared() {
    return F("The creatures around the watchtower are gone. I should tell Garrick.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_pinned() {
    return F("Garrick is hurt in the watchtower, pinned down by the creatures around it.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_return() {
    return F("Return to Bram");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_follow() {
    return F("Follow Garrick");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_find() {
    return F("Find Garrick");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_tell() {
    return F("Tell Garrick it's safe");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_drive_off() {
    return F("Drive off the creatures");
}
DIALOG_BEAT void send();
DIALOG_BEAT void bridge_open();
DIALOG_BEAT void waiting();
DIALOG_BEAT void found();
DIALOG_BEAT void found_clear();
DIALOG_BEAT void still_there();
DIALOG_BEAT void cleared();
DIALOG_BEAT void cleared_unmet();
DIALOG_BEAT void lead();
DIALOG_BEAT void walking();
DIALOG_BEAT void flash();
DIALOG_BEAT void slime();
DIALOG_BEAT void ruins();
DIALOG_BEAT void at_bridge();
DIALOG_BEAT void report();
DIALOG_BEAT void report_leave();
DIALOG_BEAT void home();
DIALOG_BEAT void carried_home();
DIALOG_BEAT bool offer();
DIALOG_BEAT void join();
DIALOG_BEAT void decline();
DIALOG_BEAT void farewell();
DIALOG_BEAT void rest();
DIALOG_BEAT void rested();

} // namespace missing_watchman

namespace moon_hunt {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Moon Hunt");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("A hunting horn keeps sounding down the south road. Isolde says it's a merchant "
             "shouting prices at something with teeth. I said I would follow the torn pennants "
             "and see.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("I beat the wolves that circled the trader's wagon on the south road. Dunn climbed "
             "down from the roof, and is waiting beside the wagon to say his piece.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I drove the wolves off Dunn's wagon on the south road. He tipped me, and sent a "
             "carrier on to the inn. His carriers' hall in Stonehaven is open now.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_road() {
    return F("Follow the torn pennants down the south road");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Speak with Dunn at his wagon");
}
DIALOG_BEAT constexpr char const PROGMEM* pathfinders_knife() {
    return F("You received a Pathfinder's Knife!");
}
DIALOG_BEAT constexpr char const PROGMEM* survivors_ribbon() {
    return F("You received a Survivor's Ribbon!");
}
DIALOG_BEAT constexpr char const PROGMEM* padded_shawl() {
    return F("You received a Padded Shawl!");
}
DIALOG_BEAT constexpr char const PROGMEM* pack_totem() {
    return F("You received a Pack Totem!");
}
DIALOG_BEAT bool ask();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT void prices();
DIALOG_BEAT void thanks();
DIALOG_BEAT void knife();
DIALOG_BEAT void knife_again();
DIALOG_BEAT void shawl();
DIALOG_BEAT void ribbon();
DIALOG_BEAT void ribbon_again();
DIALOG_BEAT void hall();
DIALOG_BEAT void totem();
DIALOG_BEAT bool boots();
DIALOG_BEAT void boots_sold();
DIALOG_BEAT void boots_short();
DIALOG_BEAT void boots_declined();
DIALOG_BEAT void hall_again();
DIALOG_BEAT bool recruit_offer();
DIALOG_BEAT void recruit_full();
DIALOG_BEAT void recruit_join();
DIALOG_BEAT void recruit_decline();
DIALOG_BEAT void fenn_travels();
DIALOG_BEAT void unmarked_stop();

} // namespace moon_hunt

namespace opening {

DIALOG_BEAT void hour();
DIALOG_BEAT void boast();
DIALOG_BEAT void come_forth();
DIALOG_BEAT void dragon();
DIALOG_BEAT void rat();

} // namespace opening

namespace reader_of_marks {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Reader of Marks");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Bram wants to know who can make sense of the burned marks. Stonehaven lies "
             "southeast, at the end of the south road, and someone there may know.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_odile() {
    return F("A neighbor in Stonehaven says that Odile, who lodges at the village inn, reads old "
             "writing and may know what the marks mean.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_edda() {
    return F("Edda, the archivist of Stonehaven, keeps the Register of Wards in the Archive, on "
             "the east bank. She may be able to read the marks.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("Edda keeps the Register of Wards in Stonehaven's Archive, and will judge the marks "
             "if I bring her copies.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_stonehaven() {
    return F("Ask in Stonehaven about the marks");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_odile() {
    return F("Ask Odile at the village inn");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_edda() {
    return F("Find Edda at the Archive");
}
DIALOG_BEAT constexpr char const PROGMEM* notice() {
    return F("Burned marks have been found on the east road and in the meadow north of town. "
             "Touch nothing, and keep stock away.\nThose who can read the old wards: ask at the "
             "Archive, east of the river. Edda keeps the Register of Wards.");
}
DIALOG_BEAT void start();
DIALOG_BEAT void odile();
DIALOG_BEAT void joss();
DIALOG_BEAT void hesper();
DIALOG_BEAT void lowen();
DIALOG_BEAT void pell();
DIALOG_BEAT void dara();
DIALOG_BEAT void corin();

} // namespace reader_of_marks

namespace rubbings {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Rubbings");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Edda, the archivist of Stonehaven, cannot judge the burned marks from a "
             "description. She gave me paper and charcoal to copy four of them: by the ruin, by "
             "the great oak in the lowlands, on the quarry's terrace, and in the meadow north of "
             "town.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_shown() {
    return F("Edda laid the four copies against her register of wards, and every ring in them is "
             "broken. She says the hand is a scribe's, and sent me to Brother Anselm in the "
             "abbey's scriptorium.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("Brother Anselm recognized the hand that broke the seals. He suspects someone "
             "called Malrec.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_copy() {
    return F("Copy the four marks");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_edda() {
    return F("Show Edda the copies");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_anselm() {
    return F("Take the copies to Anselm");
}
DIALOG_BEAT void greeting();
DIALOG_BEAT bool offer();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT void reading();
DIALOG_BEAT void farewell();
DIALOG_BEAT void rub_east();
DIALOG_BEAT void rub_oak();
DIALOG_BEAT void rub_quarry();
DIALOG_BEAT void rub_ruins();
DIALOG_BEAT void rubbed_all();
DIALOG_BEAT void anselm_reads();
DIALOG_BEAT void anselm_asks();
DIALOG_BEAT void anselm_thanks();
DIALOG_BEAT void copies_taken();
DIALOG_BEAT void copies_arrive();
DIALOG_BEAT void copies_read();
DIALOG_BEAT void copies_charge();
DIALOG_BEAT void anselm_after();

} // namespace rubbings

namespace serpent_ford {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Serpent of the Ford");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("A man has stood on a rock in the river past the bridge for an hour, waving. Hamlin "
             "thought he was being friendly. His boat is spinning in the reeds. I said I would "
             "find out what he wants.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("A snake and a slime had the ferryman Piers cornered on his rock. I drove them off, "
             "and he says he was never in danger. Hamlin is waiting to hear.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I got the ferryman Piers off his rock in the river, away from a snake and a slime. "
             "He says he was never in danger, only between customers. Hamlin gave me a Ferry "
             "Bead.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_rock() {
    return F("Go out to the man on the rock past the bridge");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Tell Hamlin that the ferryman is safe");
}
DIALOG_BEAT constexpr char const PROGMEM* ferry_bead() {
    return F("You received a Ferry Bead!");
}
DIALOG_BEAT bool ask();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT void report();
DIALOG_BEAT void thanks();
DIALOG_BEAT void rock();
DIALOG_BEAT bool ready();
DIALOG_BEAT void ready_declined();
DIALOG_BEAT void warning();
DIALOG_BEAT void after();
DIALOG_BEAT void rescued();
DIALOG_BEAT void bench();

} // namespace serpent_ford

namespace shop {

DIALOG_BEAT void welcome();
DIALOG_BEAT bool bandages();
DIALOG_BEAT void bandages_sold();
DIALOG_BEAT void bandages_short();

} // namespace shop

namespace shorter_road {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("A Shorter Road");
}
DIALOG_BEAT constexpr char const PROGMEM* offer() {
    return F("Tamsin is building a bridge home. Follow the north road out of Stonehaven, then "
             "follow the bend west. From the village, take the east fork below Bram and ring the "
             "bell.");
}
DIALOG_BEAT constexpr char const PROGMEM* timber() {
    return F("Two giant beetles have taken over the timber stack just east of Tamsin. I need to "
             "clear them out before we can move the runners.");
}
DIALOG_BEAT constexpr char const PROGMEM* yard() {
    return F("Push the two logs toward the gap between them. Stand behind each and press A until "
             "both ends sit on the white marks. The lever by the river resets both.");
}
DIALOG_BEAT constexpr char const PROGMEM* ready() {
    return F("Both runners are in place. Tamsin can row me across with the hauling line. I can "
             "ring the bell on the west bank to call her back.");
}
DIALOG_BEAT constexpr char const PROGMEM* line() {
    return F("Take the line around the stone post on the west bank. Then turn the windlass "
             "beside it to draw the bridge across.");
}
DIALOG_BEAT constexpr char const PROGMEM* hauling() {
    return F("One pull on the windlass for each section of deck. Tamsin is waiting to pin the "
             "last plank.");
}
DIALOG_BEAT constexpr char const PROGMEM* across() {
    return F("The deck is across! Tamsin wants a word on the village side.");
}
DIALOG_BEAT constexpr char const PROGMEM* done() {
    return F("The bridge is open both ways. The road west joins the village road just south of "
             "Bram. Tamsin keeps her tools at the boatwright's in Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* find() {
    return F("Find Tamsin north of Stonehaven");
}
DIALOG_BEAT constexpr char const PROGMEM* clear() {
    return F("Clear the timber stack");
}
DIALOG_BEAT constexpr char const PROGMEM* push() {
    return F("Push both logs onto the marks");
}
DIALOG_BEAT constexpr char const PROGMEM* boat() {
    return F("Take Tamsin's boat");
}
DIALOG_BEAT constexpr char const PROGMEM* post() {
    return F("Loop the line around the post");
}
DIALOG_BEAT constexpr char const PROGMEM* pull() {
    return F("Turn the windlass");
}
DIALOG_BEAT constexpr char const PROGMEM* finish() {
    return F("Meet Tamsin on the west bank");
}
DIALOG_BEAT constexpr char const PROGMEM* north_sign() {
    return F("South to Stonehaven. Follow the bend west to the fork. North there for Venlor, "
             "straight on for the village bridge.");
}
DIALOG_BEAT constexpr char const PROGMEM* west_sign() {
    return F("East: Stonehaven and Venlor. North: village.");
}
DIALOG_BEAT constexpr char const PROGMEM* east_sign() {
    return F("West to the village. Follow the road east to Stonehaven. For Venlor, turn north at "
             "the fork.");
}
DIALOG_BEAT constexpr char const PROGMEM* plans() {
    return F("Bridge works. Ask Tamsin by the east landing. No swimming. That means you, Pell.");
}
DIALOG_BEAT void pell();
DIALOG_BEAT bool offer_job();
DIALOG_BEAT bool bell();
DIALOG_BEAT void decline();
DIALOG_BEAT void bugs();
DIALOG_BEAT void early();
DIALOG_BEAT void instructions();
DIALOG_BEAT void wrong();
DIALOG_BEAT void first();
DIALOG_BEAT void second();
DIALOG_BEAT constexpr char const PROGMEM* reset() {
    return F("The runners roll back to the ends of the yard.");
}
DIALOG_BEAT constexpr char const PROGMEM* fixed() {
    return F("The runners are pinned in place.");
}
DIALOG_BEAT bool ride();
DIALOG_BEAT void punt();
DIALOG_BEAT bool return_west();
DIALOG_BEAT bool return_east();
DIALOG_BEAT void wait();
DIALOG_BEAT constexpr char const PROGMEM* bare() {
    return F("A deep groove runs around the stone. It looks just wide enough for a rope.");
}
DIALOG_BEAT constexpr char const PROGMEM* loop() {
    return F("The line sits snugly in the groove. The windlass is just to the left.");
}
DIALOG_BEAT constexpr char const PROGMEM* loose() {
    return F("There's no tension. The line needs to go around the stone post first.");
}
DIALOG_BEAT constexpr char const PROGMEM* one() {
    return F("The first section slides out over the water.");
}
DIALOG_BEAT constexpr char const PROGMEM* two() {
    return F("One more turn. The far end is almost within reach.");
}
DIALOG_BEAT void last();
DIALOG_BEAT void inspect();
DIALOG_BEAT bool recruit();
DIALOG_BEAT bool again();
DIALOG_BEAT void full();
DIALOG_BEAT void stay();
DIALOG_BEAT void join();

} // namespace shorter_road

namespace signs {

DIALOG_BEAT constexpr char const PROGMEM* venlor_fork() {
    return F("North to Venlor. West to the village crossing. East to Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* alden_home() {
    return F("Alden's home.");
}
DIALOG_BEAT constexpr char const PROGMEM* eliza_home() {
    return F("Eliza's home.");
}
DIALOG_BEAT constexpr char const PROGMEM* bram_home() {
    return F("Bram's home.");
}
DIALOG_BEAT constexpr char const PROGMEM* shop() {
    return F("Shop.");
}
DIALOG_BEAT constexpr char const PROGMEM* inn() {
    return F("Inn.");
}
DIALOG_BEAT constexpr char const PROGMEM* garrick_home() {
    return F("Garrick's home.");
}
DIALOG_BEAT constexpr char const PROGMEM* abandoned_house() {
    return F("An old house. No one has lived here in years.");
}
DIALOG_BEAT constexpr char const PROGMEM* storehouse() {
    return F("A storehouse.");
}
DIALOG_BEAT constexpr char const PROGMEM* locked_door() {
    return F("The door is locked.");
}
DIALOG_BEAT constexpr char const PROGMEM* baker_closed() {
    return F("The baker's. Closed. Out of flour, and the baker is in a mood.");
}
DIALOG_BEAT constexpr char const PROGMEM* clockmaker_closed() {
    return F("Back in an hour. The notice has said so since spring.");
}
DIALOG_BEAT constexpr char const PROGMEM* carriers_hall_closed() {
    return F("Carriers' Hall. No parcels today. Ask the ferryman about the post.");
}
DIALOG_BEAT constexpr char const PROGMEM* gatehouse_closed() {
    return F("Gatehouse. Closed. Travelers see the tollkeeper.");
}
DIALOG_BEAT constexpr char const PROGMEM* ferryman_closed() {
    return F("Gone to the river. Back when the river is.");
}
DIALOG_BEAT constexpr char const PROGMEM* stonehaven_inn_closed() {
    return F("Inn. No rooms tonight. Try the inn in the village.");
}
DIALOG_BEAT constexpr char const PROGMEM* no_answer() {
    return F("No one answers.");
}
DIALOG_BEAT constexpr char const PROGMEM* south_road_fork() {
    return F("West: Watchtower.\nNorth: Village.\nSouth: Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* watchtower() {
    return F("Village watchtower.");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_remains() {
    return F("An abandoned camp. A watchman's boot prints lead south. Someone small walked "
             "beside him.");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_footprints() {
    return F("Tiny bare feet beside a pair of boots. Two quick steps for every one of his.");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_bootprints() {
    return F("The little footprints stop here. The boots sink twice as deep all the way to the "
             "stump.");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_horse() {
    return F("A little wooden horse stands on the stump. A child's mitten keeps it warm.");
}
DIALOG_BEAT constexpr char const PROGMEM* mending_box() {
    return F("A cuff hangs out of Corwin's mending box. Three names, one sewn over the next. "
             "Under them all, the initials F. B.");
}
DIALOG_BEAT constexpr char const PROGMEM* crooked_cart() {
    return F("Level rails. Uneven wheels. The big one bears a miller's stamp. A rut runs back to "
             "the hoist.");
}
DIALOG_BEAT constexpr char const PROGMEM* ruin_pillar() {
    return F("Weathered carvings circle the old stone.");
}
DIALOG_BEAT constexpr char const PROGMEM* southmost_road_fork() {
    return F("West: Old Mine.\nNorth: Village.\nEast: Stonehaven.\nSouth: Abbey.");
}
DIALOG_BEAT constexpr char const PROGMEM* barn_cellar_plaque() {
    return F("Watch the tracks. Let the blades pass before you cross.");
}
DIALOG_BEAT constexpr char const PROGMEM* laser_vault_plaque() {
    return F("Turn the mirrors until the light finds its crystal.");
}
DIALOG_BEAT constexpr char const PROGMEM* laser_vault_fixed_mirror() {
    return F("This mirror is set fast in stone.");
}
DIALOG_BEAT constexpr char const PROGMEM* shrine_entrance_plaque() {
    return F("Some words show only by their own light.");
}
DIALOG_BEAT constexpr char const PROGMEM* shrine_seals_plaque() {
    return F("Wake the four seals in the order that the old hand wrote.");
}
DIALOG_BEAT constexpr char const PROGMEM* jory_home() {
    return F("Jory's house.");
}
DIALOG_BEAT constexpr char const PROGMEM* stonehaven_gate() {
    return F("Stonehaven.\nEast bank: Archive.\nSouth of the Keep: Hall and shops.");
}
DIALOG_BEAT constexpr char const PROGMEM* archive() {
    return F("Archive.");
}
DIALOG_BEAT constexpr char const PROGMEM* town_hall() {
    return F("Town Hall.");
}
DIALOG_BEAT constexpr char const PROGMEM* smithy() {
    return F("Smithy.");
}
DIALOG_BEAT constexpr char const PROGMEM* apothecary() {
    return F("Apothecary.");
}
DIALOG_BEAT constexpr char const PROGMEM* sunken_hall_plaque() {
    return F("Set each stone upon a seal.");
}
DIALOG_BEAT constexpr char const PROGMEM* sunken_splitter() {
    return F("A pane of smoked glass. Light both passes through it and glances off it.");
}
DIALOG_BEAT constexpr char const PROGMEM* sunken_inscription() {
    return F("Surround the center.");
}
DIALOG_BEAT constexpr char const PROGMEM* shrine_pedestal_empty() {
    return F("The pedestal is empty.");
}
DIALOG_BEAT constexpr char const PROGMEM* mirror_room_plaque() {
    return F("Both crystals must burn at once. Each plate answers every step onto it, and the "
             "blocks in the light's way follow the plates. The smoked glass at the near end "
             "sends a share of the light aside.");
}

} // namespace signs

namespace stonehaven {

DIALOG_BEAT void nim();
DIALOG_BEAT void alys();
DIALOG_BEAT void orrin();

} // namespace stonehaven

namespace trouble_close_to_home {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Trouble Close to Home");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I drove off the creatures by the old mine and told Bram about the strange mark "
             "they left.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_marking() {
    return F("There's a strange mark burned into the ground by the old mine. Bram should know.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_defeated() {
    return F("The creatures by the old mine are gone. I should look around the clearing.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Creatures were seen by the old mine, in the clearing southwest of the village. "
             "Bram asked me to look.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Report to Bram");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_search_clearing() {
    return F("Search the clearing");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_search_mine() {
    return F("Search the old mine");
}
DIALOG_BEAT void report_rat();
DIALOG_BEAT void waiting();
DIALOG_BEAT void marking();
DIALOG_BEAT void report();

} // namespace trouble_close_to_home

namespace veteran {

DIALOG_BEAT void meet();
DIALOG_BEAT bool challenge();
DIALOG_BEAT bool rematch();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void lost();
DIALOG_BEAT void won();
DIALOG_BEAT void home();
DIALOG_BEAT bool join_offer();
DIALOG_BEAT void join_full();
DIALOG_BEAT void join_yes();
DIALOG_BEAT void join_no();

} // namespace veteran

namespace village {

DIALOG_BEAT void tilda();
DIALOG_BEAT void rook();
DIALOG_BEAT void rook_hunt();
DIALOG_BEAT void rook_relieved();
DIALOG_BEAT void willa();
DIALOG_BEAT void willa_creatures();
DIALOG_BEAT void hamlin();
DIALOG_BEAT void hamlin_open();
DIALOG_BEAT void petra();

} // namespace village

} // namespace dialog
