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

} // namespace abbey

namespace backward_burglar {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Backward Burglar");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_door() {
    return F("I found a locked door with a wren carved over the keyhole. Somebody in Stonehaven "
             "might know who made it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Somebody is breaking into houses in Stonehaven at night and leaving things behind. "
             "Voss, the old soldier, had a visit.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_key() {
    return F("Voss woke up with his old boot at the end of his bed, nine years after it was "
             "stolen. Whoever left it dropped something small and bright on his floor.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_stores() {
    return F("The burglar dropped a brass key in Voss's rooms, with a wren on it. There was "
             "flour in the seams of his boot, and the old mill stood on the river, west of "
             "Stonehaven's west gate.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_both() {
    return F("The burglar dropped a brass key in Voss's rooms, with a wren on it. There was "
             "flour in the seams of his boot, from the old mill on the river, west of "
             "Stonehaven's west gate. Lowen's sheep bell was full of waterweed from the lake "
             "west of town.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_mill() {
    return F("Somebody counted four stores on the wall of the one at the lake. There was flour "
             "in the seams of Voss's boot, and the old mill stood on the river, west of "
             "Stonehaven's west gate.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_tally() {
    return F("The lock under the mill is open, and the store is behind it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_lake() {
    return F("Somebody counted four stores on the wall under the mill. The next one is at the "
             "lake, west of Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_iven() {
    return F("The things stolen from the strongroom were hidden in the mill and the lake stores, "
             "and somebody has emptied both. Iven has the receipts, in the toll office at "
             "Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_watch() {
    return F("Iven is keeping watch for the burglar in the west street of Stonehaven, behind the "
             "barrels by the cooper's.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_cart() {
    return F("Bess let herself into the cooper's house in the middle of the night, and Iven and "
             "Voss only wished her a good evening. Then she went off west with her basket.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_kitchen() {
    return F("Bess's cart is full of bundles with people's names on them. Somebody threw meat "
             "beside it to bring creatures out of the trees. She has asked me to tea, at her "
             "house beside the cooper's.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_quarry() {
    return F("Bess is the burglar. Her husband made the locks on the stores, and she's giving "
             "back everything that was stolen. She doesn't know who stole it. Her knees won't do "
             "the quarry, so I have the key to it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_granary() {
    return F("Osbert robbed the strongroom, and let the Old Garrison take the blame. He bought "
             "the grain he gives away with their pay. The last of what he took is under his "
             "granary in Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_vault() {
    return F("The way down is under the third sack in Osbert's granary. Bess is working the far "
             "side of the locks.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_rounds() {
    return F("Osbert is caught. Before he goes to a cell in the Keep, he has to take everything "
             "home himself, one door at a time. Bess is waiting in Stonehaven's square, with a "
             "long list.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("Osbert took everything back, one door at a time, and now he's in a cell in the "
             "Keep. The Old Garrison's name is clear.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_door() {
    return F("Ask in Stonehaven about the wren");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_voss() {
    return F("Visit Voss in Stonehaven");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_key() {
    return F("Pick up the brass key");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_mill() {
    return F("Find the old mill");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_tally() {
    return F("Search the mill store");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_lake() {
    return F("Find the store at the lake");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_lake_tally() {
    return F("Search the lake store");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_iven() {
    return F("Talk to Iven at the toll office");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_watch() {
    return F("Keep watch in the west street");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_cart() {
    return F("Follow Bess west");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_kitchen() {
    return F("Have tea with Bess");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_quarry() {
    return F("Open the quarry store");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_ledger() {
    return F("Search the quarry store");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_granary() {
    return F("Search Osbert's granary");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_vault() {
    return F("Find the way down");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_osbert() {
    return F("Search the last store");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_rounds() {
    return F("Meet Bess in the square");
}
DIALOG_BEAT constexpr char const PROGMEM* brass_key() {
    return F("You found a small brass key! There's a carving of a wren on it.");
}
DIALOG_BEAT constexpr char const PROGMEM* burglars_cloak() {
    return F("You received the Burglar's Cloak!");
}
DIALOG_BEAT constexpr char const PROGMEM* door_shut() {
    return F("There's no handle. There's only a keyhole, with a wren carved over it.");
}
DIALOG_BEAT constexpr char const PROGMEM* door_quarry_key() {
    return F("The brass key goes in, but it won't turn.");
}
DIALOG_BEAT constexpr char const PROGMEM* door_nobody() {
    return F("Nobody answers. There's a wren carved on the door frame.");
}
DIALOG_BEAT constexpr char const PROGMEM* door_granary() {
    return F("It's locked. There's a sheaf of wheat painted on the door.");
}
DIALOG_BEAT constexpr char const PROGMEM* millstone() {
    return F("Half a millstone. The other half went with the flood.");
}
DIALOG_BEAT constexpr char const PROGMEM* mill_wheel() {
    return F("What's left of a mill wheel.");
}
DIALOG_BEAT constexpr char const PROGMEM* square_sack() {
    return F("Grain, free to anyone. The sack has a sheaf stamped on it.");
}
DIALOG_BEAT constexpr char const PROGMEM* square_sack_after() {
    return F("Grain, free to anyone. Somebody has drawn a wren beside the sheaf.");
}
DIALOG_BEAT constexpr char const PROGMEM* cart() {
    return F("The cart is full of bundles. Each one has somebody's name on it, in neat "
             "handwriting.");
}
DIALOG_BEAT constexpr char const PROGMEM* notice() {
    return F("50 G for the burglar who is troubling our homes. Last night it was Voss's. Signed, "
             "Osbert, Treasurer.");
}
DIALOG_BEAT constexpr char const PROGMEM* notice_after() {
    return F("THE OLD GARRISON DID NOT ROB THE STRONGROOM. The town is sorry. Signed, everybody.");
}
DIALOG_BEAT constexpr char const PROGMEM* shelf_mill() {
    return F("Everything on the shelf is gone. There's a clean patch in the dust, the shape of a "
             "boot.");
}
DIALOG_BEAT constexpr char const PROGMEM* shelf_lake() {
    return F("A row of empty hooks. One is as wide as a sheep bell.");
}
DIALOG_BEAT constexpr char const PROGMEM* tally_mill() {
    return F("\"Store 1 of 4, the mill. Next, the lake.\" Under that, in the same tidy hand: "
             "\"Leave meat for the rats, to keep people out.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* tally_lake() {
    return F("\"Store 2 of 4, the lake. Next, the quarry.\" Under that, in the same tidy hand: "
             "\"Leave meat for the slimes, to keep people out.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* tally_quarry() {
    return F("\"Store 3 of 4, the quarry. Next, home.\" Under that, in the same tidy hand: \"Leave "
             "meat for the beetles, to keep people out.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* tea() {
    return F("A cup of tea. It's still warm.");
}
DIALOG_BEAT constexpr char const PROGMEM* mitten() {
    return F("One knitted mitten, with a needle still in it.");
}
DIALOG_BEAT constexpr char const PROGMEM* sack() {
    return F("The sack has a sheaf stamped on it. It's full of bones.");
}
DIALOG_BEAT constexpr char const PROGMEM* chest() {
    return F("GARRISON PAY is painted on the lid. The chest is empty.");
}
DIALOG_BEAT constexpr char const PROGMEM* ledger() {
    return F("\"Osbert, Treasurer. Private.\" Inside, it says: \"Flood winter. Took from the "
             "strongroom: the garrison's pay, and everybody's goods. Bought with the pay: grain, "
             "to give away. The last of the goods are under my granary.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* ledger_after() {
    return F("\"Osbert, Treasurer. Private.\" Inside, it says: \"Took from the strongroom: the "
             "garrison's pay, and everybody's goods.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* drawings() {
    return F("Four drawings of locks, each with a wren in the corner. MILL and LAKE are crossed "
             "out. QUARRY isn't. The last one says UNDER THE THIRD SACK.");
}
DIALOG_BEAT constexpr char const PROGMEM* drawings_after() {
    return F("Four drawings of locks, all crossed out. Somebody has drawn a wren on the wall, "
             "very small.");
}
DIALOG_BEAT constexpr char const PROGMEM* parcels() {
    return F("Every parcel has a name on it, in neat handwriting.");
}
DIALOG_BEAT constexpr char const PROGMEM* parcels_after() {
    return F("The shelves are empty, and dusted.");
}
DIALOG_BEAT constexpr char const PROGMEM* caption_visit() {
    return F("The night before...");
}
DIALOG_BEAT constexpr char const PROGMEM* caption_flood() {
    return F("The flood winter, nine years ago...");
}
DIALOG_BEAT void osbert_ask();
DIALOG_BEAT void osbert_waiting();
DIALOG_BEAT void osbert_stores();
DIALOG_BEAT void osbert_cell();
DIALOG_BEAT void greta();
DIALOG_BEAT void pell();
DIALOG_BEAT void lowen();
DIALOG_BEAT void voss_boot();
DIALOG_BEAT void voss_boot_after();
DIALOG_BEAT void voss_flour();
DIALOG_BEAT void iven_receipts();
DIALOG_BEAT void iven_plan();
DIALOG_BEAT void iven_after();
DIALOG_BEAT void voss_after();
DIALOG_BEAT void bess_mill();
DIALOG_BEAT void bess_lake();
DIALOG_BEAT void bess_street();
DIALOG_BEAT void bess_kitchen();
DIALOG_BEAT void bess_quarry();
DIALOG_BEAT void bess_granary();
DIALOG_BEAT void bess_granary_sack();
DIALOG_BEAT void bess_grille();
DIALOG_BEAT void bess_second();
DIALOG_BEAT void bess_square();
DIALOG_BEAT void bess_after();
DIALOG_BEAT void scene_watch();
DIALOG_BEAT void scene_watch_bess();
DIALOG_BEAT void scene_watch_back();
DIALOG_BEAT void scene_watch_end();
DIALOG_BEAT void scene_dinner();
DIALOG_BEAT void scene_dinner_sack();
DIALOG_BEAT void scene_dinner_guests();
DIALOG_BEAT void scene_cart();
DIALOG_BEAT void scene_flood_guard();
DIALOG_BEAT void scene_flood_theft();
DIALOG_BEAT void scene_flood_blame();
DIALOG_BEAT void scene_flood_grain();
DIALOG_BEAT void scene_paid();
DIALOG_BEAT void scene_paid_behind();
DIALOG_BEAT void scene_caught();
DIALOG_BEAT void scene_rounds_first();
DIALOG_BEAT void scene_rounds_second();
DIALOG_BEAT void scene_rounds_last();
DIALOG_BEAT void scene_rounds_cell();
DIALOG_BEAT void scene_list();
DIALOG_BEAT void scene_list_cloak();

} // namespace backward_burglar

namespace bell_of_the_dead {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Bell of the Dead");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Brother Cuthbert hasn't slept in a week because a bell rings at midnight. I agreed "
             "to check the oldest grave, the one with the rusted sword, in the abbey graveyard.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("I learned a knight rang the bell because nobody came to his funeral. His honor "
             "guard arrived two hundred years late, and I defeated them. I should tell Brother "
             "Cuthbert the bell is quiet.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I defeated the knight's honor guard and saw him salute before he left. I told "
             "Brother Cuthbert the midnight ringing had stopped.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_grave() {
    return F("Inspect the oldest grave");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Report to Brother Cuthbert");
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
DIALOG_BEAT void jerome_tea();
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
    return F("Edda unlocked the Archive vault for me. I should look in the long case against the "
             "back wall, behind the stacks.");
}
DIALOG_BEAT constexpr char const PROGMEM* missing() {
    return F("I found a receipt in the empty case. Iven moved the map to the cellar under the "
             "Keep after the Archive roof leaked. I can find him at the tollkeeper's office "
             "northeast of the Keep.");
}
DIALOG_BEAT constexpr char const PROGMEM* below() {
    return F("Iven gave me the cellar key. The door is behind the armory counter in the Keep's "
             "east wing. The map is in the storeroom past the gates and floor spikes.");
}
DIALOG_BEAT constexpr char const PROGMEM* carrying() {
    return F("The lower corner of the map has washed away. I can still make out a lake and two "
             "torches. I should show Edda what's left.");
}
DIALOG_BEAT constexpr char const PROGMEM* done() {
    return F("I recognized the lake on the damaged map. The fifth seal lies under the old mine "
             "west of home. Sella tends the torches there.");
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
    return F("Hold both gates open");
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
    return F("The stone lights up when the bars rise. Push it north while the gate is open. "
             "Cross the spikes just after they sink.");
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
DIALOG_BEAT void road_open();

} // namespace beneath_stonehaven

namespace black_knight {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Black Knight");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Maud, the newest guard at the Stonehaven gatehouse, showed me a shield split "
             "neatly in two. A challenger left it for the next volunteer, with a polite note "
             "that was spelled perfectly. The suit of armor in the gatehouse armory has been "
             "standing very straight ever since. I said I'd answer its challenge.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("I beat the empty armor in the armory. When the visor lifted, a wisp of blue fire "
             "rose out of it and was gone. I should tell Maud.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I beat the armor in the gatehouse armory, and Maud thanked me with the guard's "
             "crest. Dara has taken over the gate, so Maud has time to go with me if I want her "
             "along.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_armory() {
    return F("Answer the armor's challenge");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Tell Maud the armor is beaten");
}
DIALOG_BEAT void greeting();
DIALOG_BEAT void shield();
DIALOG_BEAT bool ask();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT void stand_plain();
DIALOG_BEAT bool challenge();
DIALOG_BEAT void challenge_no();
DIALOG_BEAT void bow();
DIALOG_BEAT void lost();
DIALOG_BEAT void victory();
DIALOG_BEAT void reward();
DIALOG_BEAT void guardian_crest();
DIALOG_BEAT void relief();
DIALOG_BEAT bool recruit_offer();
DIALOG_BEAT void recruit_join();
DIALOG_BEAT void recruit_decline();
DIALOG_BEAT void recruit_full();
DIALOG_BEAT void thanks();
DIALOG_BEAT void dara_gate();

} // namespace black_knight

namespace bram {

DIALOG_BEAT void blocked();
DIALOG_BEAT void rat_reply();

} // namespace bram

namespace briar_queen {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Briar Queen");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Something in Tessa's orchard has been eating her apples and even got hold of her "
             "ladder. I should look in the east meadow past the bridge works.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("I drove a giant spider and two mushrooms out of Tessa's orchard. I should speak to "
             "Tessa at the gate.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I cleared the creatures out of Tessa's orchard in the east meadow. She gave me her "
             "rosette from the orchard show.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_orchard() {
    return F("Investigate Tessa's orchard");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Meet Tessa at the gate");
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
    return F("Hale heard his sister Marit knock three times from the bottom of the quarry shaft. "
             "She went down an hour ago to check on the ore carts and needs help. I agreed to "
             "take the lift while Hale works the winch.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("I defeated the creatures below the quarry lift and brought Marit back up. I should "
             "speak with Hale at the quarry.");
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
    return F("A worn belt hangs from the winch hook. You found a Tether Belt!");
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
    return F("A pair of heavy boots sits in the chest. You found Lead Boots!");
}
DIALOG_BEAT constexpr char const PROGMEM* lakeshore() {
    return F("The sluice keeper's chest holds a notched stick for counting coins. You found a "
             "Sluice Tally!");
}
DIALOG_BEAT constexpr char const PROGMEM* quarry_far() {
    return F("A heavy hammer lies in the chest on the quarry terrace. You found a Siege Hammer!");
}
DIALOG_BEAT constexpr char const PROGMEM* watchtower_locker() {
    return F("Garrick left the key in the lock. You found a Brass Knuckle!");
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
    return F("The river has splashed over the lid, but the cloak inside is still dry. You found "
             "a River Cloak!");
}
DIALOG_BEAT constexpr char const PROGMEM* quarry_shed() {
    return F("The crew's chest holds a flask marked DRINK BEFORE THE LIFT. You found a "
             "Fortifying Draught!");
}
DIALOG_BEAT constexpr char const PROGMEM* abandoned_house() {
    return F("A tin of tea sits in the dust of the old chest, and it still smells of mint. You "
             "found Clearbell Tea!");
}
DIALOG_BEAT constexpr char const PROGMEM* lookout() {
    return F("The chest on the crag is stiff with salt. Inside lies a short bow with a deep "
             "curve. You found a Crag Bow!");
}
DIALOG_BEAT constexpr char const PROGMEM* hermit() {
    return F("Behind the driftwood sits a small chest with a note on the lid: \"Not stolen, only "
             "borrowed from the sea.\" You found a Hermit's Coin!");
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
    return F("I've cleared the southern mine. I should report to Brenna at the miners' dwelling.");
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
    return F("Ulf says his iron is too soft to make a weapon that will hold up against the "
             "creatures. He needs a sack of cold iron ore from Tobin at the old quarry, west of "
             "the road beyond the landslide.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_ore() {
    return F("I have the cold iron ore from Tobin. Ulf is waiting at his forge in Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_forged() {
    return F("Ulf forged the cold iron into a fang. I should speak with him again at the smithy "
             "to collect it.");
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
    return F("Anselm recognized the pen stroke on the four marks. I should speak to Father Oswin "
             "at the abbey church door.");
}
DIALOG_BEAT constexpr char const PROGMEM* request() {
    return F("Talk to Father Oswin");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("A book of summoning spells disappeared when Malrec left the abbey. I should speak "
             "to Brother Matthias, who studied with him. He's between the pews in the church.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_stair() {
    return F("Matthias heard footsteps under the dormitory. I should check the floor beside "
             "Malrec's bed, the last one on the right.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_cellar() {
    return F("I found a hidden stair under the east end of the dormitory. I need to turn the "
             "cellar mirrors to light the lock on Malrec's desk.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_book() {
    return F("I found a drawing of an island castle and a fifth seal in Malrec's notebook. I "
             "should show Anselm in the abbey library. Matthias may want to see it, too.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("Anselm recognized Venlor in the notebook. Malrec is hiding there and still looking "
             "for the fifth seal. Edda at the Stonehaven Archive may have a map.");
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
DIALOG_BEAT constexpr char const PROGMEM* experiment_4() {
    return F("Experiment 4. Made a candle burn underwater. Brother Matthias says we ought to "
             "tell somebody about the pond.");
}
DIALOG_BEAT constexpr char const PROGMEM* experiment_27() {
    return F("Experiment 27. A summoned creature need not obey the person who summoned it. This "
             "seems like an oversight.");
}
DIALOG_BEAT constexpr char const PROGMEM* experiment_41() {
    return F("Experiment 41. The others insist that I stop. I shall require a larger room.");
}
DIALOG_BEAT void gilbert();

} // namespace fallen_brother

namespace fifth_seal {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Fifth Seal");
}
DIALOG_BEAT constexpr char const PROGMEM* home() {
    return F("Sella tends the torches at the old mine west of home. I can ask around the village "
             "or find her by the lake. Tamsin's building a shorter road home, north of "
             "Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* home_bridge() {
    return F("From Tamsin's bridge I should go west and turn north at the fork. Sella tends the "
             "mine torches. I'll ask by the village lake.");
}
DIALOG_BEAT constexpr char const PROGMEM* lights() {
    return F("Sella told me there's a hidden stair behind the right-hand torch at the old mine "
             "west of the village. I need to get down there before Malrec finds the seal.");
}
DIALOG_BEAT constexpr char const PROGMEM* found() {
    return F("Sella showed me how the right torch opens a stair into the deeper workings. I "
             "should follow it down to the fifth seal.");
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
DIALOG_BEAT void willa_mine();
DIALOG_BEAT void bram_mine();
DIALOG_BEAT void left();
DIALOG_BEAT void blue();
DIALOG_BEAT constexpr char const PROGMEM* mine() {
    return F("Ask Sella at the mine");
}

} // namespace fifth_seal

namespace finds {

DIALOG_BEAT constexpr char const PROGMEM* barn_rack_found() {
    return F("A long, thin spear hangs on the tool rack behind a sack. It looks like it was used "
             "to prod rats. You found a Needle Spear!");
}
DIALOG_BEAT constexpr char const PROGMEM* barn_rack_empty() {
    return F("The rack holds only rusty hooks now.");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_pot_found() {
    return F("The cookpot is too heavy to lift. Under the lid is a cracked saber wrapped in "
             "oilcloth. It hits hard, but it drains the wielder's strength. You found a Cracked "
             "Saber!");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_pot_empty() {
    return F("The pot is cracked and empty.");
}
DIALOG_BEAT constexpr char const PROGMEM* hollow_log_found() {
    return F("A leather strap sticks out of the hollow trunk. There's a shield on the other end. "
             "You found an Oak Shield!");
}
DIALOG_BEAT constexpr char const PROGMEM* hollow_log_empty() {
    return F("A few beetles crawl inside the hollow trunk.");
}
DIALOG_BEAT constexpr char const PROGMEM* quarry_tools_found() {
    return F("A jagged halberd hangs among the pickaxes and shovels. Someone sharpened it for "
             "the rats below. You found a Jagged Halberd!");
}
DIALOG_BEAT constexpr char const PROGMEM* quarry_tools_empty() {
    return F("Rusty pickaxes and shovels hang on either side of the halberd's empty hook.");
}
DIALOG_BEAT constexpr char const PROGMEM* ruin_niche_found() {
    return F("A loose stone in the broken wall hides a guard's plate armor. It's made for "
             "fighting with your back to a wall. You found Wallguard Armor!");
}
DIALOG_BEAT constexpr char const PROGMEM* ruin_niche_empty() {
    return F("The niche behind the loose stone is empty.");
}
DIALOG_BEAT constexpr char const PROGMEM* split_button_found() {
    return F("A cracked button hangs from the cuff by a single thread. There are old stitch "
             "holes around it. You found a Split Button!");
}
DIALOG_BEAT constexpr char const PROGMEM* shared_cup_wait() {
    return F("A bowl, a spoon, and a cup are set out at an empty place. Someone in the kitchen "
             "may know who it's for.");
}
DIALOG_BEAT constexpr char const PROGMEM* shared_cup_found() {
    return F("Gilbert nods toward the spare place at the table. The cup beside the bowl is still "
             "warm. You found a Shared Cup!");
}
DIALOG_BEAT constexpr char const PROGMEM* shared_cup_empty() {
    return F("A clean bowl is laid out for the next traveler.");
}
DIALOG_BEAT constexpr char const PROGMEM* reed_armor_found() {
    return F("The coat of woven reeds is dry now. A note says \"For putting up with Hamlin.\" You "
             "found Reed Armor!");
}
DIALOG_BEAT constexpr char const PROGMEM* reed_armor_empty() {
    return F("The bench holds a bait tin and a note that says \"No more coats. Reeds are hard "
             "work.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* reed_armor_wait() {
    return F("A coat of reeds lies on the bench with a note: \"Still drying. Do not sit.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* thorn_pike_found() {
    return F("A long pole with a thorned iron head is wedged between the roots beside a curtain "
             "of web. You found a Thorn Pike!");
}
DIALOG_BEAT constexpr char const PROGMEM* thorn_pike_empty() {
    return F("A few torn strands of web cling to the roots.");
}
DIALOG_BEAT constexpr char const PROGMEM* thorn_ring_found() {
    return F("A ring of hawthorn twigs is caught in the web inside the hollow tree. You found a "
             "Thorn Ring!");
}
DIALOG_BEAT constexpr char const PROGMEM* thorn_ring_empty() {
    return F("A few dry strands of web hang inside the hollow tree.");
}
DIALOG_BEAT constexpr char const PROGMEM* thorn_ring_wait() {
    return F("The hollow is thick with web. Something moves behind it.");
}
DIALOG_BEAT constexpr char const PROGMEM* woodcut_axe_found() {
    return F("A woodcutter's axe is stuck in the chopping block at the edge of the orchard. You "
             "found a Woodcut Axe!");
}
DIALOG_BEAT constexpr char const PROGMEM* woodcut_axe_empty() {
    return F("The chopping block is covered with old cuts.");
}
DIALOG_BEAT constexpr char const PROGMEM* hopper_vest_found() {
    return F("A vest with deep pockets hangs on the rack by the gate, next to the baskets and a "
             "short ladder. You found a Hopper Vest!");
}
DIALOG_BEAT constexpr char const PROGMEM* hopper_vest_empty() {
    return F("The rack holds baskets and a short ladder. The vest's hook is empty.");
}
DIALOG_BEAT constexpr char const PROGMEM* ram_horn_found() {
    return F("A ram's horn lies in the grass by the upper meadow gate. You found a Ram Horn!");
}
DIALOG_BEAT constexpr char const PROGMEM* ram_horn_empty() {
    return F("The grass by the gate is flattened where the horn lay.");
}
DIALOG_BEAT constexpr char const PROGMEM* grave_token_found() {
    return F("An iron token stamped with a bell lies where the knight rested his hand. You found "
             "a Grave Token!");
}
DIALOG_BEAT constexpr char const PROGMEM* grave_token_empty() {
    return F("A rusted sword lies across the oldest grave. A bell is carved at its head.");
}
DIALOG_BEAT constexpr char const PROGMEM* hare_boots_found() {
    return F("A pair of light boots is tucked among the roots of the oak behind the hives. You "
             "found Hare Boots!");
}
DIALOG_BEAT constexpr char const PROGMEM* hare_boots_empty() {
    return F("The roots of the oak behind the hives are bare save for a few dry leaves and an "
             "acorn cap.");
}
DIALOG_BEAT constexpr char const PROGMEM* field_robe_found() {
    return F("A parcel wrapped in oilcloth lies on the workshop bench, tied with a tag that says "
             "\"For the next dry traveler.\" You found a Field Robe!");
}
DIALOG_BEAT constexpr char const PROGMEM* field_robe_empty() {
    return F("The workshop bench holds a square of oilcloth and a loop of string.");
}
DIALOG_BEAT constexpr char const PROGMEM* siphon_tooth_found() {
    return F("A tooth longer than a finger lies in the wet grass where the slime sat. It's cold "
             "to the touch. You found a Siphon Tooth!");
}
DIALOG_BEAT constexpr char const PROGMEM* armor_blade_found() {
    return F("The armor's sword lies across its stand, laid down politely. You found a Duelist's "
             "Rapier!");
}
DIALOG_BEAT constexpr char const PROGMEM* armor_blade_empty() {
    return F("The stand is bare now. A faint chill hangs in the niche.");
}
DIALOG_BEAT constexpr char const PROGMEM* armory_rack_found() {
    return F("The rack behind the armor holds a lance with a long, plain head. Whoever polished "
             "it cared. You found a Vanguard Lance!");
}
DIALOG_BEAT constexpr char const PROGMEM* armory_rack_empty() {
    return F("The armory rack is empty, except for a rag and a tin of polish.");
}
DIALOG_BEAT constexpr char const PROGMEM* armory_rack_wait() {
    return F("The armor's visor turns toward the rack as you reach for it. You think better of "
             "it.");
}
DIALOG_BEAT constexpr char const PROGMEM* lost_crate_found() {
    return F("A crate marked \"Lost property: Iven\" holds a single left boot of good leather. You "
             "found a Turnshoe!");
}
DIALOG_BEAT constexpr char const PROGMEM* lost_crate_empty() {
    return F("The crate is stamped \"Lost property: Iven\" and holds nothing but straw.");
}
DIALOG_BEAT constexpr char const PROGMEM* lost_crate_wait() {
    return F("The crate sits in the armor's line of sight. It would be rude to rummage.");
}
DIALOG_BEAT constexpr char const PROGMEM* yard_rack_found() {
    return F("The practice rack holds blunted weapons for the new guards. One mace has a handle "
             "worn to fit a smaller hand. You found a Sparring Mace!");
}
DIALOG_BEAT constexpr char const PROGMEM* yard_rack_empty() {
    return F("The practice rack holds wooden swords and a note about returning them.");
}
DIALOG_BEAT constexpr char const PROGMEM* yard_rack_wait() {
    return F("The practice rack is chained shut. A tag reads: \"Relief only. Back soon, Maud.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* hourglass_found() {
    return F("Sand runs evenly in both directions through the glass on Corin's bench. You found "
             "a Balanced Hourglass!");
}
DIALOG_BEAT constexpr char const PROGMEM* hourglass_empty() {
    return F("The bench is covered in springs, screws, and tiny brass tweezers. A pale ring "
             "marks where something small used to sit.");
}
DIALOG_BEAT constexpr char const PROGMEM* hourglass_wait() {
    return F("Corin's notebook is open to a sketch of three clocks. \"A time imp tries to undo "
             "the last hour. Watch which way the hands turn.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* lunar_dial_found() {
    return F("A brass compass sits on the mooring stump with its needle pointing at the sky. You "
             "found a Lunar Dial!");
}
DIALOG_BEAT constexpr char const PROGMEM* lunar_dial_empty() {
    return F("The mooring stump is bare, with a pale ring where the compass sat.");
}
DIALOG_BEAT constexpr char const PROGMEM* lunar_dial_wait() {
    return F("Someone has set a brass compass on the stump, but the fog is too thick to see it "
             "clearly. You decide to leave it alone for now.");
}
DIALOG_BEAT constexpr char const PROGMEM* hearth_ember_found() {
    return F("The old stove still holds a single coal that glows without any fuel. You found a "
             "Hearth Ember!");
}
DIALOG_BEAT constexpr char const PROGMEM* hearth_ember_empty() {
    return F("The old stove is warm and smells of tar and stew.");
}
DIALOG_BEAT constexpr char const PROGMEM* hearth_ember_wait() {
    return F("The stove is cold. A thick layer of soot covers the door.");
}
DIALOG_BEAT constexpr char const PROGMEM* foreman_crate_found() {
    return F("The crate in the corner is stenciled with a foreman's mark and a note: \"Return "
             "after the shift.\" The shift is long over. Under a coil of rope lies a short axe "
             "with a stained grip. You found a Rage Axe!");
}
DIALOG_BEAT constexpr char const PROGMEM* foreman_crate_empty() {
    return F("The foreman's crate holds a coil of rope and a tally of shifts that nobody "
             "finished.");
}

} // namespace finds

namespace ghost_ship {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Ghost Ship");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Pell got a letter from a captain who went down with his ship. The crew still "
             "guards the mail. I need their signal. It's scratched on the stove in the hut on "
             "the headland path, east of the road past the bridge.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_signal() {
    return F("I found the crew's signals under the soot. One knock for water, two for mail, "
             "three for danger. I'll follow the path east and knock on the mooring stump by the "
             "flag. The fog may turn the crew against me.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("The captain handed me his crew's last letters before they disappeared into the "
             "mist. I promised to get them home. Pell is on the market street in Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I brought the letters to Pell. He's delivering them to the families himself. The "
             "captain left his compass on the stump, and the stove in the galley is warm again.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_stove() {
    return F("Check the galley stove");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_headland() {
    return F("Knock on the mooring stump");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Bring the letters to Pell");
}
DIALOG_BEAT void letter();
DIALOG_BEAT bool ask();
DIALOG_BEAT void accept();
DIALOG_BEAT void decline();
DIALOG_BEAT void waiting();
DIALOG_BEAT void reminder();
DIALOG_BEAT void stove();
DIALOG_BEAT void signal_needed();
enum class SIGNAL : uint8_t { ONE, TWO, THREE, CANCEL = 255 };
DIALOG_BEAT SIGNAL signal();
DIALOG_BEAT void water();
DIALOG_BEAT void danger();
DIALOG_BEAT void shore();
DIALOG_BEAT void attack();
DIALOG_BEAT void handover();
DIALOG_BEAT void farewell();
DIALOG_BEAT void report();
DIALOG_BEAT void thanks();

} // namespace ghost_ship

namespace giant_rat {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Eliza's Giant Rat");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I got rid of the giant rat in Eliza's home.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_defeated() {
    return F("I've beaten the giant rat. Eliza's waiting for me at my house.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_accepted() {
    return F("I told Eliza I'd get the giant rat out of her house.");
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
DIALOG_BEAT constexpr char const PROGMEM* table() {
    return F("A plate's in pieces under the table. Half a loaf is gone, right through the cloth.");
}

} // namespace giant_rat

namespace go_home {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Go Home");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I made it home.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_left_clearing() {
    return F("I've left the clearing. My house is in the village to the east.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_boulders() {
    return F("Some boulders rolled across the path while I slept. I need to push them aside to "
             "get out.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("I fell asleep in the clearing west of the village. I should head east to get home.");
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
    return F("I need to reach the last seal before Malrec. Sella's stair leads into the old "
             "mine, where the rails run east to a wooden barricade.");
}
DIALOG_BEAT constexpr char const PROGMEM* loaded() {
    return F("I've set the rail switch so the loaded cart will roll toward the wooden barricade. "
             "It should be heavy enough to break through.");
}
DIALOG_BEAT constexpr char const PROGMEM* water() {
    return F("I broke through the barricade with the cart. I need to find a way to drain the "
             "water from the rails ahead.");
}
DIALOG_BEAT constexpr char const PROGMEM* river() {
    return F("I've drained the rails. They turn west toward an underground river. When the "
             "crystal flashes, stepping stones rise out of the water for a short time.");
}
DIALOG_BEAT constexpr char const PROGMEM* chamber() {
    return F("I've opened the rail gate back south to Sella's stair. I should take the north "
             "tunnel to the seal.");
}
DIALOG_BEAT constexpr char const PROGMEM* pack() {
    return F("I stopped the spell, but Malrec forced the last crystal and tore the seal open. "
             "The creatures are heading for home. I've got his key. I need to warn Bram.");
}
DIALOG_BEAT constexpr char const PROGMEM* done() {
    return F("I warned Bram about the monsters, and he's ringing the alarm. Malrec escaped, but "
             "I have the key to his keep at Venlor.");
}
DIALOG_BEAT constexpr char const PROGMEM* stairs() {
    return F("Descend the stair by Sella");
}
DIALOG_BEAT constexpr char const PROGMEM* points() {
    return F("Turn the rail switch");
}
DIALOG_BEAT constexpr char const PROGMEM* release() {
    return F("Release the loaded cart");
}
DIALOG_BEAT constexpr char const PROGMEM* drain() {
    return F("Drain the flooded rails");
}
DIALOG_BEAT constexpr char const PROGMEM* cross() {
    return F("Cross the river to the west");
}
DIALOG_BEAT constexpr char const PROGMEM* enter() {
    return F("Enter the north tunnel");
}
DIALOG_BEAT constexpr char const PROGMEM* warn() {
    return F("Warn Bram at the bridge");
}
DIALOG_BEAT constexpr char const PROGMEM* siding() {
    return F("The cart's full of ore. If I let it go now, it'll run into the crates. I should "
             "turn the switch.");
}
DIALOG_BEAT constexpr char const PROGMEM* click() {
    return F("The rails snap into place. The cart now faces the barricade.");
}
DIALOG_BEAT constexpr char const PROGMEM* sluice() {
    return F("Water rushes down a shaft. The rails north are clear.");
}
DIALOG_BEAT constexpr char const PROGMEM* barred() {
    return F("The gate opens from the other side.");
}
DIALOG_BEAT constexpr char const PROGMEM* shortcut() {
    return F("The gate slides up. The stair is south of here, and the seal is to the north.");
}
DIALOG_BEAT void meeting();
DIALOG_BEAT void triumph();
DIALOG_BEAT void disappointment();
DIALOG_BEAT void key();
DIALOG_BEAT void escape();
DIALOG_BEAT void alarm();
DIALOG_BEAT void hurry();
DIALOG_BEAT constexpr char const PROGMEM* meal() {
    return F("A loaf cut down the middle. The knife's still in it. Somebody set out a second cup.");
}
DIALOG_BEAT constexpr char const PROGMEM* braces() {
    return F("The braces are on the far side. Whoever put this up shut themselves in with "
             "whatever was down here.");
}
DIALOG_BEAT constexpr char const PROGMEM* count() {
    return F("We counted fourteen men going down.\nWe counted fifteen coming back.");
}
DIALOG_BEAT constexpr char const PROGMEM* channels() {
    return F("Malrec's feeding the seal through three crystals. I can reach the ones on either "
             "side and the one above him. I need to turn off all three.");
}
DIALOG_BEAT constexpr char const PROGMEM* two_left() {
    return F("One line's gone dark. I need to shut off two more crystals.");
}
DIALOG_BEAT constexpr char const PROGMEM* one_left() {
    return F("Two lines are dark. I need to shut off the last crystal.");
}
DIALOG_BEAT constexpr char const PROGMEM* darken_three() {
    return F("Darken all three crystals");
}
DIALOG_BEAT constexpr char const PROGMEM* darken_two() {
    return F("Darken two more crystals");
}
DIALOG_BEAT constexpr char const PROGMEM* darken_one() {
    return F("Darken one more crystal");
}
DIALOG_BEAT void arrival();
DIALOG_BEAT void summon();
DIALOG_BEAT void lines();
DIALOG_BEAT void rebuff();
DIALOG_BEAT void first_success();
DIALOG_BEAT void second_success();
DIALOG_BEAT void force();

} // namespace hollow_mountain

namespace homecoming {

DIALOG_BEAT void abbey_news();
DIALOG_BEAT void keep_news();
DIALOG_BEAT void bridge_built_news();
DIALOG_BEAT void bridge_open_news();
DIALOG_BEAT void garrick();
DIALOG_BEAT void brenna();
DIALOG_BEAT void jory();
DIALOG_BEAT void matthias_abbey();
DIALOG_BEAT void matthias_keep();
DIALOG_BEAT void tamsin_built();
DIALOG_BEAT void tamsin_open();
DIALOG_BEAT void voss();
DIALOG_BEAT void isolde();
DIALOG_BEAT void tessa();
DIALOG_BEAT void cuthbert_abbey();
DIALOG_BEAT void cuthbert_keep();
DIALOG_BEAT void maud();
DIALOG_BEAT void tilda();
DIALOG_BEAT void rook();
DIALOG_BEAT void willa_abbey();
DIALOG_BEAT void willa_keep();
DIALOG_BEAT void hamlin_built();
DIALOG_BEAT void hamlin_open();
DIALOG_BEAT void petra_mirror();
DIALOG_BEAT void petra_scrape();
DIALOG_BEAT void bram();
DIALOG_BEAT void tamsin_dragon();
DIALOG_BEAT bool inn_offer();

} // namespace homecoming

namespace hungry_mirror {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Hungry Mirror");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Petra waved at a girl in the old house's mirror. The girl waved back, and Petra's "
             "sandwich disappeared. I said I'd look into it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_solved() {
    return F("I lit both crystals in the room behind the mirror. I should go back through the "
             "arch and tell Petra what I found.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I brought Petra's sandwich back from the girl in the mirror. Petra gave me a "
             "Moonweave Robe for helping.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_mirror() {
    return F("Inspect the old house mirror");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Report back to Petra");
}
DIALOG_BEAT constexpr char const PROGMEM* moonweave_robe() {
    return F("You received a Moonweave Robe!");
}
DIALOG_BEAT constexpr char const PROGMEM* glass() {
    return F("Your reflection waves. You wave back before you realize what you've done.");
}
DIALOG_BEAT constexpr char const PROGMEM* glass_quiet() {
    return F("The glass is still. Your reflection moves when you do.");
}
DIALOG_BEAT constexpr char const PROGMEM* portrait() {
    return F("The portrait shows a pale girl with a smile. A few crumbs lie beneath the frame.");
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
DIALOG_BEAT bool own_bed();
DIALOG_BEAT void own_rested();
DIALOG_BEAT bool guest_bed();
DIALOG_BEAT bool greta_offer();
DIALOG_BEAT void greta_directions();
DIALOG_BEAT void greta_declined();
DIALOG_BEAT void greta_short();
DIALOG_BEAT void greta_reserved();
DIALOG_BEAT void greta_unpaid();
DIALOG_BEAT void greta_taken();

} // namespace inn

namespace inscription_shrine {

DIALOG_BEAT void lantern();

} // namespace inscription_shrine

namespace last_crossing {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Last Crossing");
}
DIALOG_BEAT constexpr char const PROGMEM* lane() {
    return F("I warned Bram about the monsters. Eliza and Corwin are taking people in, and Rook "
             "ran into the barn when a giant bat came down. I need to clear the lane so Rook can "
             "get to the inn.");
}
DIALOG_BEAT constexpr char const PROGMEM* barn() {
    return F("I've cleared the lane. I should look for Rook behind the crates in the barn.");
}
DIALOG_BEAT constexpr char const PROGMEM* bridge() {
    return F("Rook's safe at the inn. Bram's on the south bank. I can ask him who's helping, "
             "make preparations, or stand with him now.");
}
DIALOG_BEAT constexpr char const PROGMEM* giant() {
    return F("We held the bridge, but a stone giant is coming up the road. I should patch "
             "everyone up and ask Bram if Pell can get here in time. He'll need Tamsin's bridge.");
}
DIALOG_BEAT constexpr char const PROGMEM* archive() {
    return F("We held the bridge. Edda came from Stonehaven with Malrec's notebook, and she's "
             "waiting on the north bank.");
}
DIALOG_BEAT constexpr char const PROGMEM* done() {
    return F("Edda found that Malrec uses the same circle for every summons. I have the key to "
             "his keep at Venlor, the castle on the island to the northeast. I need to get "
             "inside and break the circle.");
}
DIALOG_BEAT constexpr char const PROGMEM* fight() {
    return F("Clear the lane by the barn");
}
DIALOG_BEAT constexpr char const PROGMEM* rescue() {
    return F("Find Rook in the barn");
}
DIALOG_BEAT constexpr char const PROGMEM* meet() {
    return F("Speak to Bram about defense");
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
DIALOG_BEAT void pond_open();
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
DIALOG_BEAT void gathering();
enum class TOPICS : uint8_t { STATUS, HELP, STAND, LEAVE, CANCEL = 255 };
DIALOG_BEAT TOPICS topics();
DIALOG_BEAT void all_here();
DIALOG_BEAT void none_yet();
DIALOG_BEAT void no_more();
DIALOG_BEAT void always();
DIALOG_BEAT void both_open();
DIALOG_BEAT void inn_only();
DIALOG_BEAT void pond_only();
DIALOG_BEAT void both_held();
DIALOG_BEAT void both_supplied();
DIALOG_BEAT void east_help();
DIALOG_BEAT void breath();
DIALOG_BEAT void apology();
DIALOG_BEAT void full_pack();

} // namespace last_crossing

namespace lost_explorer {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Lost Explorer");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Nessa asked me to find her friend Jory and gave me his spare key. He was looking "
             "for fallen stones south of the river, off the road to the old watchtower.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_note() {
    return F("Jory left a note beside a locked gate under the fallen stones south of the river. "
             "Nessa has his spare key.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_freed() {
    return F("I've opened Jory's cell under the fallen stones. I should talk to him before I "
             "leave.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_found() {
    return F("I got Jory out of the cell. I should tell Nessa he's safe.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I freed Jory from a cell under the fallen stones and told Nessa he's safe.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_key() {
    return F("Ask Nessa for the key");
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
DIALOG_BEAT void key_asked();
DIALOG_BEAT void note();
DIALOG_BEAT void gate_locked();
DIALOG_BEAT void gate_unlocked();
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
    return F("I have the key to Venlor, on the island to the northeast. I need to take the north "
             "fork between Stonehaven and the village crossing, then follow the road over the "
             "timber bridge to the keep.");
}
DIALOG_BEAT constexpr char const PROGMEM* idols() {
    return F("Three statues of Malrec stand around the throne. I need to face each statue and "
             "press A to turn it toward the throne.");
}
DIALOG_BEAT constexpr char const PROGMEM* dinner() {
    return F("I've opened the door beyond the throne. I need to clear the giant rats out of the "
             "banquet hall to reach the cells.");
}
DIALOG_BEAT constexpr char const PROGMEM* cells() {
    return F("I've cleared the banquet hall. The prisoners have broken out of their cells north "
             "of the library and treasury.");
}
DIALOG_BEAT constexpr char const PROGMEM* chamber() {
    return F("The door beyond the cells leads to Malrec's chamber. I need to face the center of "
             "the circle and press A. I can leave to rest between fights.");
}
DIALOG_BEAT constexpr char const PROGMEM* more() {
    return F("Malrec is getting ready to summon more creatures. When I'm ready, I should face "
             "the center of the circle and press A again.");
}
DIALOG_BEAT constexpr char const PROGMEM* duel() {
    return F("Malrec is fighting me himself. He can teleport, cast spells, and summon help. I "
             "should face the center of the circle when I'm ready.");
}
DIALOG_BEAT constexpr char const PROGMEM* last() {
    return F("I've defeated Malrec, but he's reaching for the book again. I need to face him and "
             "press A before he can cast another spell.");
}
DIALOG_BEAT constexpr char const PROGMEM* break_it() {
    return F("I've beaten the dragon. I need to face the center of the circle and press A to "
             "break it before Malrec can summon anything else.");
}
DIALOG_BEAT constexpr char const PROGMEM* home() {
    return F("I've broken the circle. The abbey is getting the book back so the brothers can "
             "mend the seals. Now I'm going home.");
}
DIALOG_BEAT constexpr char const PROGMEM* done() {
    return F("I broke the circle and came home. Malrec can't summon any more monsters through "
             "it, though the ones he already summoned are still out there.");
}
DIALOG_BEAT constexpr char const PROGMEM* enter() {
    return F("Unlock Venlor's keep");
}
DIALOG_BEAT constexpr char const PROGMEM* turn() {
    return F("Turn statues to the throne");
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
    return F("By royal decree, all eyes on the throne. Press A to turn a statue a quarter turn. "
             "Do not touch the throne.");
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
DIALOG_BEAT constexpr char const PROGMEM* drawing() {
    return F("A faded drawing of a dragon, signed in two young hands. Malrec and Matthias. The "
             "paper's worn through at the folds.");
}
DIALOG_BEAT void wings();

} // namespace madness

namespace missing_watchman {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Missing Watchman");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I brought Garrick back safely. We saw a creature appear at a ruin with a burned "
             "mark. Someone in Stonehaven may know what those marks mean.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_ruin() {
    return F("I saw a slime appear over a burned mark at the ruin. It looked like the one by the "
             "old mine. Garrick went back to Bram, and I should join them.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_leading() {
    return F("Garrick is showing me a ruin where he saw creatures appear out of thin air.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Bram sent Garrick to investigate sightings at the old watchtower down the south "
             "road. He hasn't come back, and I need to find him.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_pinned() {
    return F("I found Garrick hurt in the watchtower. I need to drive off the creatures outside "
             "so he can leave, and get back the spear that the skeleton took.");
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
DIALOG_BEAT constexpr char const PROGMEM* log_first() {
    return F("First watch. Two lights beyond the eastern wall.");
}
DIALOG_BEAT constexpr char const PROGMEM* log_second() {
    return F("Second watch. Another light. Something moving this time.");
}
DIALOG_BEAT constexpr char const PROGMEM* log_third() {
    return F("Third watch. There are three of them now. Going out to-");
}
DIALOG_BEAT void spear_request();
DIALOG_BEAT void retrieved();
DIALOG_BEAT void returned_spear();
DIALOG_BEAT constexpr char const PROGMEM* summary_spear() {
    return F("I took Garrick's spear back from the skeleton. He hurt his leg, so it'll help him "
             "walk. I should take it to him.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_spear() {
    return F("Take Garrick his spear");
}

} // namespace missing_watchman

namespace moon_hunt {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Moon Hunt");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("There's a wagon in trouble on the south road. I should follow the torn pennants "
             "from the fork south of the bridge and find out what's happened.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("I drove off the wolves surrounding Dunn's wagon on the south road. He's beside the "
             "wagon, and I should speak to him.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I drove the wolves away from Dunn's wagon. He paid me, sent a carrier to the inn, "
             "and opened his carriers' hall in Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_road() {
    return F("Follow the torn pennants");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Speak with Dunn at his wagon");
}
DIALOG_BEAT constexpr char const PROGMEM* pennant() {
    return F("A torn pennant. There are fresh paw prints in the mud.");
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
DIALOG_BEAT void shout();
DIALOG_BEAT bool pinned();
DIALOG_BEAT void drive();
DIALOG_BEAT void not_yet();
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

namespace practice {

DIALOG_BEAT void dragon_tonight();
DIALOG_BEAT void dragon_week();
DIALOG_BEAT void dragon_chalk();
DIALOG_BEAT void dragon_page();
DIALOG_BEAT void dragon_stand_back();
DIALOG_BEAT void dragon_charm();
DIALOG_BEAT void crate();
DIALOG_BEAT void crate_rat();
DIALOG_BEAT void slime();
DIALOG_BEAT void slimes();
DIALOG_BEAT void boulder();
DIALOG_BEAT void boulder_rolls();
DIALOG_BEAT void bell();
DIALOG_BEAT void bell_louder();
DIALOG_BEAT void skeletons();
DIALOG_BEAT void skeletons_leave();
DIALOG_BEAT void wolf();
DIALOG_BEAT void wolf_sit();
DIALOG_BEAT void lightning();
DIALOG_BEAT void bat();
DIALOG_BEAT void bat_leaves();
DIALOG_BEAT void leftover_magic();
DIALOG_BEAT void leftover_landed();
DIALOG_BEAT void leftover_countryside();
DIALOG_BEAT void leftover_quantity();

} // namespace practice

namespace reader_of_marks {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Reader of Marks");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Bram asked me to find someone who can explain the burned marks. I should ask "
             "around in Stonehaven, southeast at the end of the south road.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_odile() {
    return F("Pell told me to ask Odile at the village inn. She reads old writing and might know "
             "what the marks mean.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_edda() {
    return F("I've heard that Edda can read old wards. She keeps the Register of Wards in the "
             "Archive on Stonehaven's east bank.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I found Edda at the Stonehaven Archive. She'll need copies of the burned marks to "
             "work out what they mean.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_stonehaven() {
    return F("Ask around in Stonehaven");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_odile() {
    return F("Ask Odile at the village inn");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_edda() {
    return F("Find Edda at the Archive");
}
DIALOG_BEAT constexpr char const PROGMEM* notice() {
    return F("Burned marks have been found on the east road and in the meadow north of town. "
             "Keep away, and keep your animals clear.\nAnyone who recognizes the marks should "
             "speak to Edda at the Archive, east of the river. She keeps the Register of Wards.");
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
    return F("Edda gave me paper and charcoal to copy four marks: at the ruin by the watchtower, "
             "by the great oak in the southern lowlands, on the terrace above the quarry's "
             "river, and in the meadow east of the road north of Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_shown() {
    return F("Edda compared my copies with the Register of Wards. Someone broke all four seals, "
             "and she recognized the pen stroke from the abbey. I should take the copies to "
             "Brother Anselm in the abbey library.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("Brother Anselm recognized the pen stroke on the broken seals. He suspects a former "
             "pupil named Malrec.");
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
DIALOG_BEAT void stone_hint();
DIALOG_BEAT void stone_direction();
DIALOG_BEAT void root_hint();
enum class TRACE : uint8_t { TRACE, LEAVE, CANCEL = 255 };
DIALOG_BEAT TRACE trace();
DIALOG_BEAT void trace_result();
DIALOG_BEAT void root_ready();
DIALOG_BEAT void wet();
enum class BRAKE : uint8_t { TURN, LEAVE, CANCEL = 255 };
DIALOG_BEAT BRAKE brake();
DIALOG_BEAT void diverted();
DIALOG_BEAT void water_aside();
DIALOG_BEAT void rub_quarry_first();
DIALOG_BEAT void meadow_hint();
DIALOG_BEAT void ash_west();
DIALOG_BEAT void ash_east();
DIALOG_BEAT void ash_real();
enum class CHOOSE_RING : uint8_t { COPY, LEAVE, CANCEL = 255 };
DIALOG_BEAT CHOOSE_RING choose_ring();
DIALOG_BEAT void ash_only();
DIALOG_BEAT void no_groove();
DIALOG_BEAT constexpr char const PROGMEM* summary_copied() {
    return F("All four rings break just to the right of the point. I should take the copies to "
             "Edda at the Stonehaven Archive.");
}
DIALOG_BEAT constexpr char const PROGMEM* survey() {
    return F("Examine the meadow rings");
}
DIALOG_BEAT constexpr char const PROGMEM* trace_oak() {
    return F("Trace the line at the oak");
}
DIALOG_BEAT constexpr char const PROGMEM* copy_oak() {
    return F("Copy the mark by the oak");
}
DIALOG_BEAT constexpr char const PROGMEM* divert() {
    return F("Divert the runoff");
}
DIALOG_BEAT constexpr char const PROGMEM* copy_quarry() {
    return F("Copy the dry mark");
}
DIALOG_BEAT constexpr char const PROGMEM* push() {
    return F("Push the loose stone north");
}
DIALOG_BEAT constexpr char const PROGMEM* copy_ruins() {
    return F("Copy the mark at the ruin");
}

} // namespace rubbings

namespace serpent_ford {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The One That Got Away");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Something huge grabbed Hamlin's lucky rod while I held the net, and hauled it "
             "upstream under the bridge. I agreed to get it back.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("I hauled Hamlin's rod out of the stones, along with a snake and a slime. I should "
             "take it back to him.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I gave Hamlin back his rod. The story of what took it is still growing.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_follow() {
    return F("Follow the rod upstream");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_piers() {
    return F("Ask Piers what they saw");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_stones() {
    return F("Pull the rod from the stones");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Take Hamlin the rod");
}
DIALOG_BEAT constexpr char const PROGMEM* rod_found() {
    return F("You got Hamlin's rod back!");
}
DIALOG_BEAT constexpr char const PROGMEM* ferry_bead() {
    return F("You received a Ferry Bead!");
}
DIALOG_BEAT bool ask();
DIALOG_BEAT void decline();
DIALOG_BEAT void bite();
DIALOG_BEAT void strike();
DIALOG_BEAT void gone();
DIALOG_BEAT void waiting();
DIALOG_BEAT void waiting_float();
DIALOG_BEAT void waiting_located();
DIALOG_BEAT void float_found();
DIALOG_BEAT void idle();
DIALOG_BEAT void asked();
DIALOG_BEAT void shot();
DIALOG_BEAT void tugging();
DIALOG_BEAT void directions();
DIALOG_BEAT void located();
DIALOG_BEAT bool pull();
DIALOG_BEAT void pull_declined();
DIALOG_BEAT void heave();
DIALOG_BEAT void surfaced();
DIALOG_BEAT void landed();
DIALOG_BEAT void report();
DIALOG_BEAT void bead();
DIALOG_BEAT void thanks();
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
    return F("Tamsin is building a bridge that could get me home faster. From Stonehaven, I "
             "should take the north road and follow the bend west. From the village, I can take "
             "the east fork below Bram and ring the work bell.");
}
DIALOG_BEAT constexpr char const PROGMEM* timber() {
    return F("I need to clear two giant beetles from the timber stack just east of Tamsin before "
             "we can move the runners.");
}
DIALOG_BEAT constexpr char const PROGMEM* yard() {
    return F("I need to push both logs toward the gap between them. Stand behind each one and "
             "press A until both ends are on the white marks. The lever west of the logs resets "
             "them.");
}
DIALOG_BEAT constexpr char const PROGMEM* ready() {
    return F("I've lined up both runners. Tamsin can row me across with the hauling line. If I "
             "need a ride back, I can ring the bell on the west bank.");
}
DIALOG_BEAT constexpr char const PROGMEM* line() {
    return F("I need to loop the line around the stone post on the west bank, then turn the "
             "windlass beside it to pull the bridge across.");
}
DIALOG_BEAT constexpr char const PROGMEM* hauling() {
    return F("Each pull on the windlass brings another section of the bridge across. I need to "
             "keep going until Tamsin can pin the last plank.");
}
DIALOG_BEAT constexpr char const PROGMEM* across() {
    return F("We've pulled the bridge across. I should speak to Tamsin on the village side.");
}
DIALOG_BEAT constexpr char const PROGMEM* done() {
    return F("Tamsin and I finished the bridge. The road west joins the village road just south "
             "of Bram. I can find Tamsin at the boatwright's in Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* find() {
    return F("Find Tamsin at the crossing");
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
DIALOG_BEAT void postbag();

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
    return F("Baker's. Closed until we get more flour.");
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
    return F("A watchman's boot prints lead south from the abandoned camp. Smaller prints run "
             "beside them.");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_footprints() {
    return F("Small, bare footprints run beside the boot prints, two steps for every one.");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_bootprints() {
    return F("The little footprints stop here. The boot prints sink twice as deep all the way to "
             "the stump.");
}
DIALOG_BEAT constexpr char const PROGMEM* camp_horse() {
    return F("A little wooden horse stands on the stump with a child's mitten tucked around it.");
}
DIALOG_BEAT constexpr char const PROGMEM* mending_box() {
    return F("A cuff hangs out of Corwin's mending box. Three names are sewn over one another, "
             "with the initials F. B. underneath.");
}
DIALOG_BEAT constexpr char const PROGMEM* crooked_cart() {
    return F("The cart sits crooked on level rails. Its larger wheel bears a miller's stamp, and "
             "a rut leads back to the hoist.");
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
    return F("This mirror is fixed in the stone.");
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
    return F("Stonehaven.\nInn: southwest of the Keep.\nArchive: east bank.\nHall and shops: south "
             "of the Keep.");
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
    return F("The dark glass lets part of the beam through and reflects the rest.");
}
DIALOG_BEAT constexpr char const PROGMEM* sunken_inscription() {
    return F("Surround the center.");
}
DIALOG_BEAT constexpr char const PROGMEM* shrine_pedestal_empty() {
    return F("The pedestal is empty.");
}
DIALOG_BEAT constexpr char const PROGMEM* mirror_room_plaque() {
    return F("Light both crystals at once. The blocks move each time you step onto a plate. The "
             "dark glass at the near end reflects part of the beam and lets the rest through.");
}
DIALOG_BEAT constexpr char const PROGMEM* stonehaven_directory() {
    return F("North: the Keep and the tollkeeper.\nWest: inn and cooper.\nSouth: smithy, "
             "apothecary,\nTown Hall, and Carriers' Hall.\nEast bank: Archive and "
             "scholar.\nNorthwest: gatehouse and veteran.");
}
DIALOG_BEAT constexpr char const PROGMEM* stonehaven_inn() {
    return F("Inn. Beds for travelers.");
}
DIALOG_BEAT constexpr char const PROGMEM* cooper() {
    return F("Cooperage.");
}
DIALOG_BEAT constexpr char const PROGMEM* scholar() {
    return F("Scholar's study.");
}
DIALOG_BEAT constexpr char const PROGMEM* veteran() {
    return F("Veteran's lodgings.");
}
DIALOG_BEAT constexpr char const PROGMEM* tollkeeper() {
    return F("Tollkeeper. Travelers report here.");
}
DIALOG_BEAT constexpr char const PROGMEM* carriers_hall() {
    return F("Carriers' Hall.");
}
DIALOG_BEAT constexpr char const PROGMEM* gatehouse() {
    return F("Gatehouse.");
}
DIALOG_BEAT constexpr char const PROGMEM* abbey() {
    return F("The abbey.\nGuest house beds: east.\nChurch: west.\nWorkshop and infirmary: south.");
}
DIALOG_BEAT constexpr char const PROGMEM* guest_house() {
    return F("Guest house. Travelers may sleep here.");
}
DIALOG_BEAT constexpr char const PROGMEM* scriptorium() {
    return F("Scriptorium.");
}
DIALOG_BEAT constexpr char const PROGMEM* workshop() {
    return F("Workshop. Remedies sold within.");
}
DIALOG_BEAT constexpr char const PROGMEM* infirmary() {
    return F("Infirmary.");
}
DIALOG_BEAT constexpr char const PROGMEM* hollow_seal() {
    return F("SEALED CHAMBER AHEAD. No lamps past this point.");
}

} // namespace signs

namespace stolen_hour {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Stolen Hour");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Hesper froze in the middle of a shout. A little thief ran off with her hourglass "
             "and left floury tracks to Corin's shop, southeast of the bakery. I'll start at the "
             "workbench on the left.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_key() {
    return F("I found a clock key and Corin's notes on time imps. The imp is trying to undo the "
             "last hour. I should watch which way the hands move on the three clocks on the "
             "north wall.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("I freed the hour from Corin's clocks. The hourglass landed on his bench. I should "
             "tell Corin what happened. He's by the river on Stonehaven's east bank.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("Hesper caught her loaf, and Corin gave me a Dawn Pendant. He said I could keep the "
             "hourglass on his bench. Hesper has a cleaver axe for sale at the bakery.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_bench() {
    return F("Check Corin's workbench");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_clock() {
    return F("Examine the north wall clocks");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_report() {
    return F("Find Corin on the east bank");
}
DIALOG_BEAT constexpr char const PROGMEM* dawn_pendant() {
    return F("You got the Dawn Pendant!");
}
DIALOG_BEAT void frozen_entry();
DIALOG_BEAT void imp_runs();
DIALOG_BEAT void fight_cousin();
DIALOG_BEAT void hesper_finish();
DIALOG_BEAT void oven_stopped();
DIALOG_BEAT void oven_lit();
DIALOG_BEAT void hesper_frozen();
DIALOG_BEAT void key();
DIALOG_BEAT void wall_locked();
enum class WALL : uint8_t { FAST, SLOW, BACKWARD, SHAKE, CANCEL = 255 };
DIALOG_BEAT WALL wall();
DIALOG_BEAT void wall_wrong();
DIALOG_BEAT void wall_right();
DIALOG_BEAT void wall_shake();
DIALOG_BEAT void wall_done();
DIALOG_BEAT void hesper_clear();
DIALOG_BEAT void hesper_thanks();
DIALOG_BEAT bool cleaver_offer();
DIALOG_BEAT void cleaver_sold();
DIALOG_BEAT void cleaver_short();
DIALOG_BEAT void cleaver_declined();
DIALOG_BEAT void corin_locked();
DIALOG_BEAT void corin_waiting();
DIALOG_BEAT void corin_hint();
DIALOG_BEAT void corin_report();
DIALOG_BEAT void corin_thanks();

} // namespace stolen_hour

namespace stonehaven {

DIALOG_BEAT void nim();
DIALOG_BEAT void alys();
DIALOG_BEAT void alys_draught();
DIALOG_BEAT void alys_draught_guard();
DIALOG_BEAT void orrin();

} // namespace stonehaven

namespace trouble_close_to_home {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("Trouble Close to Home");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("I drove off the creatures by the old mine. I told Bram about the mark that flashed "
             "in the clearing.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_marking() {
    return F("There's a strange mark burned into the ground by the old mine. Bram should know.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_defeated() {
    return F("The creatures by the old mine are gone. I should look around the clearing.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Bram sent me to look for creatures by the old mine in the clearing southwest of "
             "the village.");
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
DIALOG_BEAT constexpr char const PROGMEM* spill() {
    return F("The cart's on its side. There's a bite out of the wheel.");
}
DIALOG_BEAT void tracks();

} // namespace trouble_close_to_home

namespace unbeatable {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Unbeatable Sir Bertram");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Sir Bertram has fought every monster in the land, and not one of them has beaten "
             "him. He's staying at the inn in Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_sites() {
    return F("The Beast is back on the Strand, and Sir Bertram won't go without his gear. He "
             "left it at his three greatest victories: the Tarn, southwest of the watchtower, "
             "the Tor, by the river, and the Crag, northwest of the abbey.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_room() {
    return F("Sir Bertram has his helmet, his shield, and his sword. He's waiting at the inn in "
             "Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_thread() {
    return F("Sir Bertram has gone to the Strand alone. A red thread runs from his room, out "
             "through Stonehaven's north gate.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_strand() {
    return F("Sir Bertram is stuck in the cave on the Strand. His sister Linnet has gone in "
             "after him. It's the coat she mends that has saved him every time.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_den() {
    return F("The Beast's den is at the back of the cave on the Strand.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_after() {
    return F("The Beast is beaten. Sir Bertram and Linnet have gone back to the inn in "
             "Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("Sir Bertram tells his stories the way they happened now. Linnet has the bow, and I "
             "have the coat.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_start() {
    return F("Find Sir Bertram at the inn");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_tarn() {
    return F("Find the Tarn");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_tor() {
    return F("Find the Tor");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_crag() {
    return F("Find the Crag");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_room() {
    return F("Meet Sir Bertram at the inn");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_thread() {
    return F("Follow the red thread");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_strand() {
    return F("Get Sir Bertram out of the cave");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_den() {
    return F("Find the Beast's den");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_after() {
    return F("Go back to the inn");
}
DIALOG_BEAT constexpr char const PROGMEM* helmet() {
    return F("You found Sir Bertram's Helmet! The smallest slime was wearing it.");
}
DIALOG_BEAT constexpr char const PROGMEM* shield() {
    return F("You found Sir Bertram's Shield! There's gravy on it.");
}
DIALOG_BEAT constexpr char const PROGMEM* sword() {
    return F("You found Sir Bertram's Sword! It was holding up the web.");
}
DIALOG_BEAT constexpr char const PROGMEM* heros_coat() {
    return F("You received the Hero's Coat!");
}
DIALOG_BEAT constexpr char const PROGMEM* ballad_title() {
    return F("THE BALLAD OF SIR BERTRAM, as told by Sir Bertram.");
}
DIALOG_BEAT constexpr char const PROGMEM* ballad_tarn() {
    return F("At the Tarn he met a Terror, ten feet tall and black as night. Bertram struck it "
             "once, politely, and it never saw the light.");
}
DIALOG_BEAT constexpr char const PROGMEM* ballad_tor() {
    return F("On the Tor there lived a Giant who could split a hill in two. Bertram went to see "
             "him Monday, and was home by half past two.");
}
DIALOG_BEAT constexpr char const PROGMEM* ballad_crag() {
    return F("In the Crag the Spider Empress wove a web to catch the sun. Bertram only drew his "
             "weapon, and the Empress turned to run.");
}
DIALOG_BEAT constexpr char const PROGMEM* ballad_torn() {
    return F("\"On the Strand there came a...\" The rest has been torn off.");
}
DIALOG_BEAT constexpr char const PROGMEM* ballad_last() {
    return F("In different handwriting: \"On the Strand there came a monster, and it knocked him "
             "off his feet. Bertram got back up in shirtsleeves. That's the verse I'd like to "
             "keep.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* plaque_tarn() {
    return F("HERE SIR BERTRAM SLEW THE TERROR OF THE TARN.");
}
DIALOG_BEAT constexpr char const PROGMEM* plaque_tarn_after() {
    return F("HERE SIR BERTRAM ---- THE TERROR OF THE TARN. Someone has chalked over the gap: "
             "\"was sat on by\".");
}
DIALOG_BEAT constexpr char const PROGMEM* plaque_tor() {
    return F("HERE SIR BERTRAM BESTED THE GIANT OF THE TOR.");
}
DIALOG_BEAT constexpr char const PROGMEM* plaque_tor_after() {
    return F("HERE SIR BERTRAM ------ THE GIANT OF THE TOR. Someone has chalked over the gap: "
             "\"was thrown by\".");
}
DIALOG_BEAT constexpr char const PROGMEM* plaque_crag() {
    return F("HERE SIR BERTRAM ROUTED THE SPIDER EMPRESS.");
}
DIALOG_BEAT constexpr char const PROGMEM* plaque_crag_after() {
    return F("HERE SIR BERTRAM ------ THE SPIDER EMPRESS. Someone has chalked over the gap: \"was "
             "put away for later by\".");
}
DIALOG_BEAT constexpr char const PROGMEM* plaque_beast() {
    return F("HERE SIR BERTRAM SLEW THE BEAST. Put up by the grateful people of Stonehaven. It's "
             "dated tomorrow.");
}
DIALOG_BEAT constexpr char const PROGMEM* plaque_beast_after() {
    return F("HERE SIR BERTRAM SLEW THE BEAST. There's a large dent in it. Someone has chalked "
             "underneath: \"With this.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* note_tarn() {
    return F("In neat handwriting: \"If he gets stuck, step outside. He always goes back to where "
             "he started.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* note_tor() {
    return F("In neat handwriting: \"Mind the wind. He won't.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* note_crag() {
    return F("In neat handwriting: \"The webs hold for exactly one person walking into them. He "
             "is that person.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* note_strand() {
    return F("In neat handwriting: \"Stand up straight. Eat something.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* basket() {
    return F("A sewing basket. The needle is gone. A spool of red thread has rolled out of the "
             "door, and it's still unwinding.");
}
DIALOG_BEAT constexpr char const PROGMEM* basket_after() {
    return F("A sewing basket, and a sampler. It says \"HOEM SWEET HOEM.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* caption_fall() {
    return F("The last time Sir Bertram was here...");
}
DIALOG_BEAT void linus();
DIALOG_BEAT void bram();
DIALOG_BEAT void dunn();
DIALOG_BEAT void greta_waiting();
DIALOG_BEAT void greta_mop();
DIALOG_BEAT void scene_tale();
DIALOG_BEAT void scene_tale_struck();
DIALOG_BEAT void scene_tale_pell();
DIALOG_BEAT void scene_tale_counter();
DIALOG_BEAT void board_order();
DIALOG_BEAT void board_fine();
DIALOG_BEAT void board_door();
DIALOG_BEAT void board_door_linnet();
DIALOG_BEAT void scene_tarn();
DIALOG_BEAT void scene_tor();
DIALOG_BEAT void scene_crag();
DIALOG_BEAT void scene_woke_tarn();
DIALOG_BEAT void scene_woke_tor();
DIALOG_BEAT void scene_woke_crag();
DIALOG_BEAT void scene_lunch();
DIALOG_BEAT void scene_lunch_brother();
DIALOG_BEAT void scene_verse();
DIALOG_BEAT void scene_verse_clang();
DIALOG_BEAT void scene_verse_stand();
DIALOG_BEAT void scene_story();
DIALOG_BEAT void scene_story_read();
DIALOG_BEAT void scene_truth();
DIALOG_BEAT void scene_truth_bow();
DIALOG_BEAT void scene_truth_coat();
DIALOG_BEAT void table_bertram();
DIALOG_BEAT void table_linnet();

} // namespace unbeatable

namespace vanishing_act {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Vanishing Act");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Nobody in Stonehaven has seen Agnes the weaver for days. I should look in at her "
             "house, in the west of town.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_house() {
    return F("Agnes is gone, and a scarecrow from the western fields is sitting at her loom. Her "
             "stool is missing. I should look for it out there.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_field() {
    return F("A man in a tall hat has Agnes, and he vanished with her in front of me. She told "
             "him to try the old sheepfold, northwest of town. The silk rose may open his doors.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_fold() {
    return F("The man is Pettifer, a showman whose assistant Rosalind vanished thirty years ago. "
             "He thinks Agnes knows where she is. They went on to the river's islets, northeast "
             "of town.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_river() {
    return F("Agnes keeps sending Pettifer to the wrong places. The last one was the abbey. I "
             "should look by the bridge north of it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_bridge() {
    return F("Pettifer has lost patience and taken Agnes to his old hall of cabinets, in the "
             "rocks at the river's last bend, far to the south. I have the handle to its door.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_agnes() {
    return F("I found Agnes, but Pettifer whisked her away. He's calling the whole town to the "
             "old fair green, southeast of Stonehaven.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_finale() {
    return F("Pettifer is beaten. I should see that Agnes is all right, on the old fair green.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done() {
    return F("Agnes was Rosalind all along. Pettifer is in a cell under the Keep, Agnes is home "
             "at her loom, and I have the hat that did it.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_house() {
    return F("Look in on the weaver");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_field() {
    return F("Search the western fields");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_fold() {
    return F("Find the old sheepfold");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_river() {
    return F("Search the river's islets");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_bridge() {
    return F("Look by the abbey bridge");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_hall() {
    return F("Find the hall of cabinets");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_rescue() {
    return F("Reach Agnes in the hall");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_green() {
    return F("Go to the old fair green");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_after() {
    return F("Speak with Agnes on the green");
}
DIALOG_BEAT constexpr char const PROGMEM* showmans_hat() {
    return F("You received the Showman's Hat!");
}
DIALOG_BEAT constexpr char const PROGMEM* brass_rose() {
    return F("You found a Brass Rose! It's the handle of a door.");
}
DIALOG_BEAT constexpr char const PROGMEM* notice() {
    return F("HAS ANYONE SEEN THE WEAVER? Agnes has missed two market days. Knock if you pass "
             "her door. By order of the Town Hall.");
}
DIALOG_BEAT constexpr char const PROGMEM* supper() {
    return F("Two bowls of stew, both cold. Nobody has touched them.");
}
DIALOG_BEAT constexpr char const PROGMEM* supper_after() {
    return F("A bowl of Greta's stew, still warm.");
}
DIALOG_BEAT constexpr char const PROGMEM* scarecrow() {
    return F("A scarecrow, sitting very politely at a loom. The tag on its sleeve says, \"WEST "
             "FIELD. Do not remove.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* basket() {
    return F("A mask lies under the wool: a rose, stitched in silk. The silk is very old, and "
             "the stitches match the cloth on the loom.");
}
DIALOG_BEAT constexpr char const PROGMEM* basket_after() {
    return F("Wool, in more colors than sheep come in.");
}
DIALOG_BEAT constexpr char const PROGMEM* stool() {
    return F("A loom stool, standing alone in a field. A rose is chalked on the seat.");
}
DIALOG_BEAT constexpr char const PROGMEM* poster_faded() {
    return F("An old show poster, too faded to read. There was a rose on it once.");
}
DIALOG_BEAT constexpr char const PROGMEM* silk_rose() {
    return F("You found a Silk Rose! It's been torn off a coat, and it hums very faintly.");
}
DIALOG_BEAT constexpr char const PROGMEM* fold_door() {
    return F("A cellar hatch, at the back of a broken sheep pen. It has no handle, only a rose "
             "carved in the lid. It won't open.");
}
DIALOG_BEAT constexpr char const PROGMEM* hat_quiet() {
    return F("A practice hat on a post. A rose is missing from its band. It's only a hat.");
}
DIALOG_BEAT constexpr char const PROGMEM* scarecrow_quiet() {
    return F("A scarecrow on a heavy iron base. It won't budge.");
}
DIALOG_BEAT constexpr char const PROGMEM* old_fold_rules() {
    return F("HOW TO USE A SCARECROW. One: shove it. It slides one step. Two: shove it into an "
             "empty cabinet. It comes out the other side. You won't fit. Three: touch a hat to "
             "trade places with the scarecrow wearing one just like it.");
}
DIALOG_BEAT constexpr char const PROGMEM* poster() {
    return F("PETTIFER THE GREAT presents THE VANISHING ROSE! The lovely ROSALIND steps into a "
             "cabinet and is GONE! Stonehaven Fair, three nights only.");
}
DIALOG_BEAT constexpr char const PROGMEM* poster_back() {
    return F("On the back, in a shaky hand: \"I never harmed her! The weaver stitches Rosalind's "
             "rose. The weaver knows where she is.\" Under it, in fresh chalk: \"NOT HERE. Weaver "
             "says try the islets in the river.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* river_note() {
    return F("A note, chalked on the sign: \"Not here either. Weaver says ask the monks.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* bridge_figure() {
    return F("A scarecrow with a note pinned on: \"Monks never heard of her. The weaver is "
             "stalling. No more errands. We wait in the HALL.\" An arrow points south, down the "
             "river.");
}
DIALOG_BEAT constexpr char const PROGMEM* bridge_figure_quiet() {
    return F("A scarecrow in a round hat, watching the road. A rose is chalked on its coat.");
}
DIALOG_BEAT constexpr char const PROGMEM* hall_shut() {
    return F("An iron door, set in the rock. There's a hole where the handle should be, shaped "
             "like a rose.");
}
DIALOG_BEAT constexpr char const PROGMEM* green_sign() {
    return F("The Old Fair Green. No fair has been held here for thirty years.");
}
DIALOG_BEAT constexpr char const PROGMEM* hall_note_entry() {
    return F("Note to assistants. A plate holds its gate up only while something stands on it. "
             "Scarecrows never complain about standing.");
}
DIALOG_BEAT constexpr char const PROGMEM* hall_note_wagon() {
    return F("A bill for one hundred and twelve scarecrows. It was never paid.");
}
DIALOG_BEAT constexpr char const PROGMEM* hall_note_two() {
    return F("A cast list. \"The Vanishing Rose: ROSALIND.\" Someone has written under it, \"Ask "
             "for more money.\"");
}
DIALOG_BEAT constexpr char const PROGMEM* caption_act() {
    return F("Stonehaven Fair, thirty years ago...");
}
DIALOG_BEAT void greta();
DIALOG_BEAT void dunn();
DIALOG_BEAT void pell();
DIALOG_BEAT void hesper();
DIALOG_BEAT void iven();
DIALOG_BEAT void eliza();
DIALOG_BEAT void maren();
DIALOG_BEAT void simeon();
DIALOG_BEAT void tessa();
DIALOG_BEAT void lowen();
DIALOG_BEAT void piers();
DIALOG_BEAT void voss();
DIALOG_BEAT void malrec();
DIALOG_BEAT void door();
DIALOG_BEAT void scene_field();
DIALOG_BEAT void scene_field_seen();
DIALOG_BEAT void scene_act_open();
DIALOG_BEAT void scene_act_empty();
DIALOG_BEAT void scene_act_crowd();
DIALOG_BEAT void scene_agnes();
DIALOG_BEAT void scene_agnes_taken();
DIALOG_BEAT void scene_finale();
DIALOG_BEAT void scene_finale_mask();
DIALOG_BEAT void scene_finale_turn();
DIALOG_BEAT void scene_after();
DIALOG_BEAT void scene_after_hat();
DIALOG_BEAT void home();
DIALOG_BEAT void home_rose();
DIALOG_BEAT void pettifer_cell();
DIALOG_BEAT void pettifer_cell_again();
DIALOG_BEAT void cellmates();

} // namespace vanishing_act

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
DIALOG_BEAT void petra();

} // namespace village

namespace wizards_familiar {

DIALOG_BEAT constexpr char const PROGMEM* title() {
    return F("The Wizard's Familiar");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_start() {
    return F("Malrec's pet rat sneezed and ran out of his place of custody. Malrec thinks it "
             "went back to the first bedroom he ever sent it to, the one with the dresser and "
             "the plant. That's Eliza's house in the village. I should go there and listen for "
             "squeaking.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_clear() {
    return F("I caught Malrec's rat in Eliza's bedroom, along with the two rats it called. It's "
             "asleep in the plant pot now. Eliza would like to keep it, or I can carry it back "
             "to Malrec. She's at my house in the village.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done_eliza() {
    return F("Eliza kept the rat, and it sleeps in her plant pot. Malrec says he can manage "
             "without it.");
}
DIALOG_BEAT constexpr char const PROGMEM* summary_done_malrec() {
    return F("I carried the rat back to Malrec, and he's very glad to have it.");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_follow() {
    return F("Follow the squeaks");
}
DIALOG_BEAT constexpr char const PROGMEM* objective_home() {
    return F("Find the rat a home");
}
DIALOG_BEAT void warning();
DIALOG_BEAT void bolted();
DIALOG_BEAT void waiting();
DIALOG_BEAT void nest();
DIALOG_BEAT void sneeze();
DIALOG_BEAT void summoned();
DIALOG_BEAT void beaten();
DIALOG_BEAT void eliza_rat();
DIALOG_BEAT bool eliza_ask();
DIALOG_BEAT void eliza_keeps();
DIALOG_BEAT void eliza_declines();
DIALOG_BEAT void eliza_crumb();
DIALOG_BEAT void malrec_return_abbey();
DIALOG_BEAT void malrec_return_keep();
DIALOG_BEAT void malrec_home_abbey();
DIALOG_BEAT void malrec_home_keep();
DIALOG_BEAT void malrec_eliza_abbey();
DIALOG_BEAT void malrec_eliza_keep();

} // namespace wizards_familiar

} // namespace dialog
