// Generated from assets/dialog by tools/compile_dialog.py; do not edit.
#include "dialog.h"

#include "rpg.h"

namespace dialog {

namespace abandoned_house {

void stuck() {
    ::dialog_show(NPC_ALDEN, F("It won't budge from this side. There are long scratches on the "
                               "floor next to it."));
}

} // namespace abandoned_house

namespace abbey {

void oswin() {
    ::dialog_show(NPC_OSWIN, F("Welcome to the abbey. If you've come a long way, sleep in our "
                               "guest house."));
    ::dialog_show(NPC_OSWIN, F("It's just east of the road in, and a bed is always made up there."));
}

void perrin() {
    ::dialog_show(NPC_PERRIN, F("The fountain comes from a spring. The water stays cold even in "
                                "summer."));
}

void hollis() {
    ::dialog_show(NPC_HOLLIS, F("The beans and leeks have done well this year. I just hope the "
                                "rabbits leave us some cabbage."));
}

void wendel() {
    ::dialog_show(NPC_WENDEL, F("Give the hives a little room when you pass. The bees are "
                                "usually quiet if you leave them alone."));
    ::dialog_show(NPC_WENDEL, F("We use their wax for candles and put the honey on our bread."));
}

void colm() {
    ::dialog_show(NPC_COLM, F("There's bread cooling and broth on the fire. You're welcome to "
                              "eat with us."));
}

void ambrose() {
    ::dialog_show(NPC_AMBROSE, F("I look after these graves. We still remember the brothers "
                                 "buried here in our prayers."));
}

void linus() {
    ::dialog_show(NPC_LINUS, F("I walk this path every day. If you're looking for the church, "
                               "it's just down by the fountain."));
    ::dialog_show(NPC_LINUS, F("If you're looking for a bed, the guest house is east of here. "
                               "Travelers sleep there for nothing."));
}

void benet() {
    ::dialog_show(NPC_BENET, F("We keep a house for guests, just north of here by the road. "
                               "Sleep there whenever you need to."));
}

void simeon() {
    ::dialog_show(NPC_SIMEON, F("I trim the altar candles twice a day so there's always a light "
                                "in here."));
    ::dialog_show(NPC_SIMEON, F("You're welcome to stay and pray if you like."));
}

void matthias() {
    ::dialog_show(NPC_MATTHIAS, F("Oh, hello. I was just finishing my prayers. Are you here to "
                                  "rest? There's a bed for you in the guest house."));
}

void odo() {
    ::dialog_show(NPC_ODO, F("I ring the bell in the morning, at noon, and at dusk. It lets the "
                             "brothers know when it's time to come in."));
}

void gilbert() {
    ::dialog_show(NPC_GILBERT, F("You can join us for supper. We eat in silence, so if you want "
                                 "to talk, come a little early."));
}

void hugh() {
    ::dialog_show(NPC_HUGH, F("Colm bakes the bread, and I make the stew. He always says I use "
                              "too much salt."));
    ::dialog_show(NPC_HUGH, F("There's a spare place at the end of Gilbert's table. If you're "
                              "hungry, the bowl and cup are for you."));
}

void fabian() {
    ::dialog_show(NPC_FABIAN, F("I sweep the dormitory while the others are out. It's easier to "
                                "clean when nobody's trying to sleep."));
}

void anselm() {
    ::dialog_show(NPC_ANSELM, F("I'm copying an old book of herbs, one page a day. Please don't "
                                "lean on the desk while the ink's wet."));
}

void bede() {
    ::dialog_show(NPC_BEDE, F("You're welcome to look around. Be careful with the older books. "
                              "Some of the pages are coming loose."));
}

} // namespace abbey

namespace backward_burglar {

void osbert_ask() {
    ::dialog_show(NPC_OSBERT, F("You look capable! Somebody is creeping into our homes at night "
                                "and leaving things behind. Poor old Voss got a boot!"));
    ::dialog_show(NPC_OSBERT, F("I'll pay 50 G for the burglar. Out of my own pocket! Now, will "
                                "you take some grain? It's free."));
}

void osbert_waiting() {
    ::dialog_show(NPC_OSBERT, F("Any sign of my burglar? The 50 G is waiting."));
}

void osbert_stores() {
    ::dialog_show(NPC_OSBERT, F("You've been where? No, no, stay out of there! I mean, the "
                                "burglar is here, in town. Look in town."));
}

void osbert_cell() {
    ::dialog_show(NPC_OSBERT, F("I gave this town free grain for nine winters."));
    ::dialog_show(NPC_PETTIFER, F("With their money. I've done some bad tricks, but really."));
}

void greta() {
    ::dialog_show(NPC_GRETA, F("Somebody broke into old Voss's house last night. They didn't "
                               "take anything. They left him something."));
    ::dialog_show(NPC_GRETA, F("I've started leaving my window open. I've been missing a good "
                               "ladle for nine years."));
}

void pell() {
    ::dialog_show(NPC_PELL, F("You heard about the burglar? Four houses this month, and "
                              "nothing's missing from any of them! They've all got something "
                              "extra. Voss had it last night."));
}

void lowen() {
    ::dialog_show(NPC_LOWEN, F("I woke up this morning, and this was on my pillow. It's my best "
                               "sheep bell. It was stolen nine years ago, when somebody robbed "
                               "the Keep's strongroom."));
    ::dialog_show(NPC_LOWEN, F("It's full of waterweed. There isn't any of that nearer than the "
                               "lake, out past the west gate. Voss had a visit as well. Ask him "
                               "what he got."));
}

void voss_boot() {
    ::dialog_show(NPC_VOSS, F("I'm a light sleeper. I'd have sworn nobody could get in here."));
    ::dialog_show(NPC_VOSS, F("So you tell me how this got to the end of my bed."));
}

void voss_boot_after() {
    ::dialog_show(NPC_VOSS, F("It's my boot. The right one. I've had the left under this bunk "
                              "for nine years."));
    ::dialog_show(NPC_VOSS, F("That was the winter of the flood. Everybody put their things in "
                              "the Keep's strongroom to keep them dry. Iven still has the "
                              "receipts. Then one night it was robbed, and all of it was gone."));
    ::dialog_show(NPC_VOSS, F("The Old Garrison was on the door. I was on the door. Nobody got "
                              "past us, so the town said that we did it."));
    ::dialog_show(NPC_VOSS, F("Now somebody's brought my boot back. So they know where the rest "
                              "of it is."));
    ::dialog_show(NPC_VOSS, F("And look, there's flour all through the seams. Nobody's ground "
                              "flour here since the mill went in the flood. It stood on the "
                              "river, straight out from the west gate."));
}

void voss_flour() {
    ::dialog_show(NPC_VOSS, F("I'm still shaking flour out of this boot. The old mill's on the "
                              "river, straight out from the west gate."));
}

void iven_receipts() {
    ::dialog_show(NPC_IVEN, F("I've got a receipt for Voss's boot. \"One boot, right. Held in the "
                              "strongroom.\" And there's one for a sheep bell. They're both from "
                              "the day before the robbery."));
}

void iven_plan() {
    ::dialog_show(NPC_IVEN, F("Two hidden stores? So that's where it all went when the "
                              "strongroom was robbed. And you say that somebody's emptied them."));
    ::dialog_show(NPC_IVEN, F("That's our burglar, then. They've found what was stolen, and "
                              "they're giving it back, one house at a time."));
    ::dialog_show(NPC_IVEN, F("They work at night. Voss and I are going to sit behind the "
                              "barrels in the west street and catch them. Come along. Bring a "
                              "hat."));
}

void iven_after() {
    ::dialog_show(NPC_IVEN, F("I've had to write four hundred receipts this week. Every one of "
                              "them says \"returned.\" It's been wonderful."));
}

void voss_after() {
    ::dialog_show(NPC_VOSS, F("They've put it up in the Town Hall. We didn't do it, and now it "
                              "says so. I went and read it twice."));
}

void bess_mill() {
    ::dialog_show(NPC_BESS, F("Hello, dear. I'm only resting my knees."));
    ::dialog_show(NPC_BESS, F("Mind the bottom step on your way down. It's wet."));
}

void bess_lake() {
    ::dialog_show(NPC_BESS, F("Hello again, dear. Isn't it a lovely spot?"));
    ::dialog_show(NPC_BESS, F("I'm knitting a mitten. I've put the other one down somewhere."));
}

void bess_street() {
    ::dialog_show(NPC_BESS, F("Hello, dear. Iven's looking for you, at the toll office. He's "
                              "planning something. He's got a hat."));
}

void bess_kitchen() {
    ::dialog_show(NPC_BESS, F("Sit down, dear. Yes, I'm the burglar."));
    ::dialog_show(NPC_BESS, F("My husband made locks, and he put a wren on every one. He made "
                              "four for somebody who wouldn't say what they were for. I found "
                              "his drawings this spring, and I went to look."));
    ::dialog_show(NPC_BESS, F("And there it all was. Everybody's things from the strongroom. I "
                              "don't know who hid them, but I know whose they are. So I've been "
                              "giving them back, one house a night."));
    ::dialog_show(NPC_ALDEN, F("Why at night?"));
    ::dialog_show(NPC_BESS, F("They blamed the garrison, dear. They'd only blame me next."));
    ::dialog_show(NPC_BESS, F("The next store's in the quarry. It's a long way, for my knees. "
                              "Would you go, dear? It has a key of its own. Here."));
}

void bess_quarry() {
    ::dialog_show(NPC_BESS, F("The quarry's north of the rails, dear, up against the cliff. The "
                              "key sticks, so give it a jiggle."));
}

void bess_granary() {
    ::dialog_show(NPC_BESS, F("Is that Osbert's ledger? So it was him. Oh, and I've had some of "
                              "that grain."));
    ::dialog_show(NPC_BESS, F("The last of my husband's drawings says, \"Under the third sack.\" I "
                              "did wonder. Well, who has sacks?"));
    ::dialog_show(NPC_BESS, F("The third one, then. He always counted from the left."));
}

void bess_granary_sack() {
    ::dialog_show(NPC_BESS, F("There's the way down. You take the ladder, dear, and I'll go "
                              "round by the cellar steps. It takes two to work that lock."));
}

void bess_grille() {
    ::dialog_show(NPC_BESS, F("I'm in, dear! I'm standing on a plate. Ring when you want me on "
                              "the next one. There's a cord on the wall."));
}

void bess_second() {
    ::dialog_show(NPC_BESS, F("There's another lock behind it, dear. He always did that. Ring "
                              "when you're ready."));
}

void bess_square() {
    ::dialog_show(NPC_BESS, F("There you are, dear. It's quite a long list."));
}

void bess_after() {
    ::dialog_show(NPC_BESS, F("I'm looking after the grain now. It turns out it was ours."));
}

void scene_watch() {
    ::dialog_show(NPC_IVEN, F("Nobody gets past us tonight."));
    ::dialog_show(NPC_VOSS, F("Shh."));
}

void scene_watch_bess() {
    ::dialog_show(NPC_BESS, F("Evening, dears."));
    ::dialog_show(NPC_IVEN, F("Evening, Bess."));
    ::dialog_show(NPC_VOSS, F("Evening, Bess."));
}

void scene_watch_back() {
    ::dialog_show(NPC_BESS, F("Night, dears."));
    ::dialog_show(NPC_IVEN, F("Night, Bess."));
}

void scene_watch_end() {
    ::dialog_show(NPC_VOSS, F("Quiet night."));
    ::dialog_show(NPC_IVEN, F("Not a burglar in sight."));
}

void scene_dinner() {
    ::dialog_show(NPC_BESS, F("Hello, dear. I'm only tidying the cart."));
}

void scene_dinner_sack() {
    ::dialog_show(NPC_BESS, F("That's odd. Who'd throw away a whole sack of meat?"));
}

void scene_dinner_guests() {
    ::dialog_show(NPC_BESS, F("Oh. It's bait."));
}

void scene_cart() {
    ::dialog_show(NPC_BESS, F("Thank you, dear. Somebody threw that meat on purpose. They don't "
                              "want these things going home."));
    ::dialog_show(NPC_BESS, F("Well, you've seen what's in the cart. You'd better come to tea, "
                              "and I'll tell you about it. It's the house beside the cooper's, "
                              "and it isn't locked."));
}

void scene_flood_guard() {
    ::dialog_show(NPC_IVEN, F("That's everybody's things in. I've written the last receipt."));
    ::dialog_show(NPC_VOSS, F("Good. Nobody gets past us tonight."));
}

void scene_flood_theft() {
    ::dialog_show(NPC_OSBERT, F("Good night, gentlemen."));
}

void scene_flood_blame() {
    ::dialog_show(NPC_OSBERT, F("The strongroom's empty! Everybody's things are gone, and the "
                                "garrison's pay! Who got past you?"));
    ::dialog_show(NPC_VOSS, F("Nobody. We stood here all night."));
    ::dialog_show(NPC_OSBERT, F("Then who else could have taken it? You're dismissed, both of "
                                "you. The garrison is closed. Leave your spears, and go."));
}

void scene_flood_grain() {
    ::dialog_show(NPC_OSBERT, F("Free grain! Take all you like!"));
    ::dialog_show(NPC_LOWEN, F("That's kind, Osbert. Where did you find the money?"));
    ::dialog_show(NPC_OSBERT, F("Oh, here and there."));
}

void scene_paid() {
    ::dialog_show(NPC_OSBERT, F("My friend! You've found where the burglar keeps it all! Here's "
                                "your 50 G. Ten, twenty, thirty..."));
    ::dialog_show(NPC_BESS, F("Hello, Osbert."));
}

void scene_paid_behind() {
    ::dialog_show(NPC_OSBERT, F("Forty. Fifty."));
    ::dialog_show(NPC_OSBERT, F("I walked right past the garrison in this cloak, and took the "
                                "lot. They never saw me, either."));
}

void scene_caught() {
    ::dialog_show(NPC_OSBERT, F("I fed this town for nine winters!"));
    ::dialog_show(NPC_VOSS, F("With our pay. There's a cell waiting for you in the Keep."));
    ::dialog_show(NPC_BESS, F("Not just yet, Voss. First he's going to take everybody's things "
                              "home to them, one door at a time."));
    ::dialog_show(NPC_BESS, F("You'll want the wheelbarrow, Osbert."));
    ::dialog_show(NPC_BESS, F("Come and find us in the square, dear. I'm going to make a list."));
}

void scene_rounds_first() {
    ::dialog_show(NPC_OSBERT, F("One ladle."));
    ::dialog_show(NPC_GRETA, F("My ladle!"));
}

void scene_rounds_second() {
    ::dialog_show(NPC_OSBERT, F("One left mitten. One blanket. One small wooden horse."));
    ::dialog_show(NPC_BESS, F("And say it, Osbert."));
    ::dialog_show(NPC_OSBERT, F("Sorry about the last nine years."));
}

void scene_rounds_last() {
    ::dialog_show(NPC_OSBERT, F("One spear."));
    ::dialog_show(NPC_VOSS, F("That's mine."));
}

void scene_rounds_cell() {
    ::dialog_show(NPC_VOSS, F("And that was the last door, Osbert. Come on. It's the cell for "
                              "you now."));
    ::dialog_show(NPC_OSBERT, F("Is it dry, at least?"));
}

void scene_list() {
    ::dialog_show(NPC_BESS, F("That's everybody."));
}

void scene_list_cloak() {
    ::dialog_show(NPC_BESS, F("There's nobody's name on this one, dear. You'd better have it."));
}

} // namespace backward_burglar

namespace bell_of_the_dead {

void complaint() {
    ::dialog_show(NPC_CUTHBERT, F("I give people willow bark for fevers and honey for cuts. "
                                  "Usually I tell them to get some sleep, too. I'd like some "
                                  "myself."));
    ::dialog_show(NPC_CUTHBERT, F("The old bell rings every midnight. Brother Odo swears it "
                                  "isn't him, and I've checked the tower twice. I haven't slept "
                                  "through the night all week."));
}

bool ask() {
    return ::dialog_ask(NPC_CUTHBERT, F("The ringing seems to come from the graveyard. Would you "
                                        "look at the oldest grave? It's the one with the rusted "
                                        "sword."));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll go and have a look."));
    ::dialog_show(NPC_CUTHBERT, F("Thanks. Come back and tell me if you find anything."));
}

void decline() {
    ::dialog_show(NPC_CUTHBERT, F("All right. I'll ask around again in the morning."));
}

void waiting() {
    ::dialog_show(NPC_CUTHBERT, F("The bell's still ringing at midnight. Try the grave with the "
                                  "rusted sword in the graveyard."));
}

bool knock() {
    return ::dialog_ask(NPC_NONE, F("The name has worn off the oldest gravestone. A rusted sword "
                                    "lies across it, and a bell is carved at the head. The soil "
                                    "is warm. Knock on the stone?"));
}

void knock_decline() {
    ::dialog_show(NPC_NONE, F("You leave the gravestone alone."));
}

void rising() {
    ::dialog_show(NPC_AMBROSE, F("Stand back! That's the knight buried here. I've tended his "
                                 "grave for years."));
}

void book() {
    ::dialog_show(NPC_AMBROSE, F("The burial book says they sent his funeral invitation to the "
                                 "wrong abbey. Nobody came to see him buried."));
    ::dialog_show(NPC_AMBROSE, F("Maybe he's been ringing the bell because he's still waiting "
                                 "for someone to come."));
    ::dialog_show(NPC_ALDEN, F("Then I'll stay. He should have someone here this time."));
}

void guard() {
    ::dialog_show(NPC_AMBROSE, F("And here is his honor guard. Two hundred years late, but in "
                                 "good order."));
}

void farewell() {
    ::dialog_show(NPC_AMBROSE, F("I think that was a salute. Look, he's left something on the "
                                 "stone."));
    ::dialog_show(NPC_AMBROSE, F("The bell's gone with him. You'd better tell Brother Cuthbert."));
}

void ambrose_quiet() {
    ::dialog_show(NPC_AMBROSE, F("I've been thinking about that knight. I'll put some flowers by "
                                 "his stone when I do my rounds."));
}

void odo_quiet() {
    ::dialog_show(NPC_ODO, F("The only bell you'll hear now is the one I ring at morning, noon, "
                             "and dusk."));
}

void reward() {
    ::dialog_show(NPC_CUTHBERT, F("I slept straight through to the morning bell. It's the first "
                                  "time in a week."));
    ::dialog_show(NPC_CUTHBERT, F("Here, take this. You did us all a kindness."));
}

void substitute() {
    ::dialog_show(NPC_CUTHBERT, F("Brother Wilfrid came from the abbey over the hills to "
                                  "apologize about the invitation. While he's here, I've asked "
                                  "him to look after the infirmary beds."));
}

void thanks() {
    ::dialog_show(NPC_CUTHBERT, F("I'm sleeping better now. I still wake up around midnight out "
                                  "of habit."));
}

bool recruit_offer() {
    return ::dialog_ask(NPC_CUTHBERT, F("Wilfrid can look after the infirmary. I've been here a "
                                        "long time, and I'd like to see a little more of the "
                                        "road. Shall I join you?"));
}

void recruit_join() {
    ::dialog_show(NPC_CUTHBERT, F("I'll fetch the bandages and a jar of honey before we go."));
}

void recruit_full() {
    ::dialog_show(NPC_CUTHBERT, F("Your party's already full. I'll be at the infirmary if you "
                                  "need me."));
}

void recruit_decline() {
    ::dialog_show(NPC_CUTHBERT, F("I'll stay here with Wilfrid for now."));
}

void wilfrid() {
    ::dialog_show(NPC_WILFRID, F("I'm Brother Wilfrid, from the abbey over the hills. Our porter "
                                 "put the knight's funeral invitation on the board two hundred "
                                 "years ago. He thought it was a menu."));
    ::dialog_show(NPC_WILFRID, F("I came to apologize. Brother Cuthbert has asked me to help in "
                                 "the infirmary while I'm here."));
}

void wilfrid_cabinet() {
    ::dialog_show(NPC_WILFRID, F("I found this Mercy Blade behind the bandages in the cabinet. I "
                                 "won't need it in the infirmary. Would you take it?"));
}

void wilfrid_after() {
    ::dialog_show(NPC_WILFRID, F("I've got three beds and a cabinet of bandages to look after. "
                                 "I'm getting used to the quiet here."));
}

void jerome() {
    ::dialog_show(NPC_JEROME, F("Welcome to the workshop. We make tonics and dry herbs here."));
    ::dialog_show(NPC_JEROME, F("Keep clear of the cauldron. The lid doesn't fit, and it "
                                "sometimes boils over."));
}

void jerome_tea() {
    ::dialog_show(NPC_JEROME, F("I've started brewing Clearbell Tea. Twelve gold a cup, and you "
                                "can carry two."));
    ::dialog_show(NPC_JEROME, F("Drink one before a fight and you'll start with one more point "
                                "of energy than a full night's sleep gives you."));
}

bool pillow() {
    return ::dialog_ask(NPC_NONE, F("The nearest bed is neatly made, except for a muddy pillow. "
                                    "Lift the pillow?"));
}

void pillow_lifted() {
    ::dialog_show(NPC_NONE, F("A clean pair of boots lies under the pillow, wrapped in a "
                              "pillowcase."));
}

void pillow_left() {
    ::dialog_show(NPC_NONE, F("You leave the pillow where it is."));
}

void fabian_boots() {
    ::dialog_show(NPC_FABIAN, F("You found the boots. I asked a guest to keep his muddy boots "
                                "off the beds, so he cleaned them and tucked them under his "
                                "pillow."));
}

bool pendant_offer() {
    ::dialog_show(NPC_NONE, F("The Vital Pendant adds 4 to the wearer's maximum HP."));
    return ::dialog_ask(NPC_ALYS, F("I've made a pendant from dried willow and honey wax while "
                                    "Brother Wilfrid looks after the infirmary. Would you like "
                                    "it for 60 G?"));
}

void pendant_sold() {
    ::dialog_show(NPC_ALYS, F("Here you are. Wear it close to your chest."));
}

void pendant_short() {
    ::dialog_show(NPC_ALYS, F("The pendant costs 60 G."));
}

void pendant_declined() {
    ::dialog_show(NPC_ALYS, F("It will be on the shelf, drying, whenever you want it."));
}

} // namespace bell_of_the_dead

namespace beneath_stonehaven {

void unlock() {
    ::dialog_show(NPC_EDDA, F("I've unlocked the vault. Go through the arch behind me and look "
                              "for the door between the lamps."));
    ::dialog_show(NPC_EDDA, F("The map should be in the long case against the back wall."));
}

void receipt() {
    ::dialog_show(NPC_ALDEN, F("The case is empty, but there's a receipt inside."));
    ::dialog_show(NPC_ALDEN, F("\"Map of the five seals. Moved to the cellar under the Keep after "
                               "the roof leaked. Received by Iven, Quartermaster.\""));
    ::dialog_show(NPC_ALDEN, F("The receipt says it was already a little damp. I hope it's still "
                               "readable."));
}

void empty() {
    ::dialog_show(NPC_ALDEN, F("Just the mark where the paper lay."));
}

void lead() {
    ::dialog_show(NPC_EDDA, F("I remember that leak. Iven must have moved the map to keep it "
                              "dry. He's at the tollkeeper's office northeast of the Keep."));
}

void greeting() {
    ::dialog_show(NPC_IVEN, F("If you need to pay the toll, speak with Dara. I keep the records "
                              "here."));
}

void request() {
    ::dialog_show(NPC_ALDEN, F("Did you move a map of the five seals to the Keep?"));
    ::dialog_show(NPC_IVEN, F("I moved quite a few things when the roof leaked. Have you got the "
                              "receipt?"));
    ::dialog_show(NPC_ALDEN, F("It was in the case at the Archive."));
    ::dialog_show(NPC_IVEN, F("Right, I remember this one. It's in the old storeroom."));
}

void boots() {
    ::dialog_show(NPC_VOSS, F("While you're looking, Iven, you owe me a pair of boots."));
    ::dialog_show(NPC_IVEN, F("You signed for a pair thirty years ago."));
    ::dialog_show(NPC_VOSS, F("I signed for the left one."));
    ::dialog_show(NPC_IVEN, F("And the right?"));
    ::dialog_show(NPC_VOSS, F("You're wearing it."));
}

void key() {
    ::dialog_show(NPC_IVEN, F("Here's the cellar key. Go into the Keep and turn right at the "
                              "long tables. The door is behind the armory counter."));
    ::dialog_show(NPC_IVEN, F("Push a stone under each gate when the bars rise, and cross just "
                              "after the spikes go down."));
    ::dialog_show(NPC_IVEN, F("Watch for creatures in the storeroom."));
}

void waiting() {
    ::dialog_show(NPC_IVEN, F("The cellar door is behind the armory counter in the Keep's east "
                              "wing. Be careful of the floor spikes."));
}

void returned() {
    ::dialog_show(NPC_IVEN, F("So the map was still there. Good. I'll note that you've taken it "
                              "back to the Archive."));
}

void bars() {
    ::dialog_show(NPC_ALDEN, F("I can slide this under the gate when the bars lift."));
}

void guard() {
    ::dialog_show(NPC_ALDEN, F("I'd better clear the storeroom before I open the case."));
}

void dry() {
    ::dialog_show(NPC_ALDEN, F("It's dry now, but the ink's run. Half the road disappears into a "
                               "stain."));
}

void reading() {
    ::dialog_show(NPC_EDDA, F("The village name's gone. So is half the road."));
    ::dialog_show(NPC_ALDEN, F("Let me see that."));
    ::dialog_show(NPC_EDDA, F("There's a lake, two torches, and what's left of a mine entrance. "
                              "Do you recognize it?"));
    ::dialog_show(NPC_ALDEN, F("I used to fish in that lake."));
    ::dialog_show(NPC_ALDEN, F("That's the old mine west of home. Sella still lights those "
                               "torches."));
    ::dialog_show(NPC_EDDA, F("The fifth seal is deep under the clearing. If Malrec's tried the "
                              "surface, he'll be looking for a way down."));
    ::dialog_show(NPC_ALDEN, F("Sella trained Bram. She'll know how to get in."));
    ::dialog_show(NPC_EDDA, F("Go and find her. You may still get there first."));
}

void road() {
    ::dialog_show(NPC_EDDA, F("There's a shorter way home if Tamsin can get you across."));
    ::dialog_show(NPC_EDDA, F("Take the north road out of Stonehaven, cross the river, and "
                              "follow the bend west to the bridge works."));
}

void boast() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Four seals broken! One more, and I shall have enough "
                                       "monsters to conquer the world!"));
}

void dragon() {
    ::dialog_show(NPC_HOODED_FIGURE, F("And this time, I shall summon a DRAGON!"));
}

void slime() {
    ::dialog_show(NPC_HOODED_FIGURE, F("I am beginning to dislike you."));
}

void keep() {
    ::dialog_show(NPC_EDDA, F("If you have Iven's key, look behind the armory counter in the "
                              "Keep's east wing."));
}

void road_open() {
    ::dialog_show(NPC_EDDA, F("Tamsin's crossing is open now. Take the north road and follow the "
                              "bend west."));
}

} // namespace beneath_stonehaven

namespace black_knight {

void greeting() {
    ::dialog_show(NPC_MAUD, F("Halt! Oh, it's you. Sorry, I'm still practicing that. I'm Maud, "
                              "the newest guard at the gatehouse."));
    ::dialog_show(NPC_MAUD, F("I keep a list of things that never arrived. A relief guard, a "
                              "delivery of lamp oil, and now this."));
}

void shield() {
    ::dialog_show(NPC_MAUD, F("Someone left this shield on the doorstep last night. A "
                              "challenger, I think. It's split neatly in two, and the note says "
                              "it's for the next volunteer."));
    ::dialog_show(NPC_MAUD, F("The note was polite, and every word was spelled correctly. That's "
                              "what scared me."));
}

bool ask() {
    return ::dialog_ask(NPC_MAUD, F("The suit of armor in the armory has been standing very "
                                    "straight ever since. I think it's waiting for an answer. "
                                    "Will you give it one?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll see what the armor wants."));
    ::dialog_show(NPC_MAUD, F("Thank you. The armory is through the arch. I'll stay here and "
                              "keep my list."));
}

void decline() {
    ::dialog_show(NPC_MAUD, F("That's fair. I'll put it on the list."));
}

void waiting() {
    ::dialog_show(NPC_MAUD, F("The armor's through the arch behind me. It hasn't moved, which is "
                              "somehow worse."));
}

void stand_plain() {
    ::dialog_show(NPC_NONE, F("A suit of armor stands in the niche, empty and very straight. Its "
                              "visor is down."));
}

bool challenge() {
    return ::dialog_ask(NPC_NONE, F("The armor stands at attention, one gauntlet resting on the "
                                    "hilt of its sword. Take up its challenge?"));
}

void challenge_no() {
    ::dialog_show(NPC_NONE, F("You step back. The armor doesn't move, but its visor seems to "
                              "follow you."));
}

void bow() {
    ::dialog_show(NPC_MAUD, F("It bowed. It's drawing its sword, Alden. I think that means it "
                              "wants an answer."));
}

void lost() {
    ::dialog_show(NPC_MAUD, F("Are you all right? It bowed again as you left, as if it were "
                              "sorry. We can try it again when you're ready."));
}

void victory() {
    ::dialog_show(NPC_MAUD, F("The visor's lifted. There's nothing inside but blue fire, and now "
                              "there's nothing at all."));
    ::dialog_show(NPC_MAUD, F("I'd like to file that under \"not my problem.\""));
}

void reward() {
    ::dialog_show(NPC_MAUD, F("It's gone. Thank you, Alden. I'd like to say it was nothing, but "
                              "the nothing was very well made."));
    ::dialog_show(NPC_MAUD, F("Take this crest. It hung in the armory long before I came, and I "
                              "think the guard would rather you had it than the rack."));
}

void guardian_crest() {
    ::dialog_show(NPC_NONE, F("You got the Guardian Crest!"));
}

void relief() {
    ::dialog_show(NPC_MAUD, F("And look, my relief is here at last. Dara has the gate, so I can "
                              "take a breath and strike something off my list."));
}

bool recruit_offer() {
    return ::dialog_ask(NPC_MAUD, F("I've kept this post tidy for months, and Dara has it now. "
                                    "Would you like a guard along?"));
}

void recruit_join() {
    ::dialog_show(NPC_MAUD, F("Good. I'll bring my list, and I won't mention it more than twice "
                              "a day."));
}

void recruit_decline() {
    ::dialog_show(NPC_MAUD, F("Understood. I'll be at the gatehouse if you change your mind."));
}

void recruit_full() {
    ::dialog_show(NPC_MAUD, F("Your party's full. Come find me at the gatehouse when there's "
                              "room, and I'll be ready."));
}

void thanks() {
    ::dialog_show(NPC_MAUD, F("The gatehouse is quiet now. Dara keeps the gate, and I keep the "
                              "list."));
}

void dara_gate() {
    ::dialog_show(NPC_DARA, F("Maud has been the gate for months, until somebody beat a suit of "
                              "armor in my gatehouse. Now I have the table by the door, and she "
                              "has her list."));
    ::dialog_show(NPC_DARA, F("Tolls are still due here, but not from you."));
}

} // namespace black_knight

namespace bram {

void blocked() {
    ::dialog_show(NPC_BRAM, F("Sorry, Alden. I can't let anyone cross while those creatures are "
                              "out there."));
}

void rat_reply() {
    ::dialog_show(NPC_ALDEN, F("I just fought a giant rat in Eliza's house. I've never seen one "
                               "that big."));
}

} // namespace bram

namespace briar_queen {

bool rumor() {
    ::dialog_show(NPC_LOWEN, F("Something's been eating the apples in Tessa's orchard, out in "
                               "the east meadow past the bridge works. It even took her ladder "
                               "and stranded her brother-in-law in a tree for an afternoon."));
    return ::dialog_ask(NPC_LOWEN, F("He's down now, but Tessa still can't go in safely. Will "
                                     "you see what you can do?"));
}

void rumor_accept() {
    ::dialog_show(NPC_ALDEN, F("I'll go and look."));
    ::dialog_show(NPC_LOWEN, F("Follow the road past the bridge works. The orchard is behind a "
                               "fence, a little way off the road."));
}

void rumor_decline() {
    ::dialog_show(NPC_LOWEN, F("All right. I'll tell Tessa to keep clear of the trees."));
}

void rumor_waiting() {
    ::dialog_show(NPC_LOWEN, F("The orchard is behind a fence in the east meadow, past the "
                               "bridge works."));
}

void fang() {
    ::dialog_show(NPC_LOWEN, F("Tessa can get to her apples again. Her brother-in-law says he'll "
                               "pick the low branches from now on."));
    ::dialog_show(NPC_LOWEN, F("Take this wolf's fang. It was my father's. I think you'll find "
                               "more use for it than I have."));
}

void horn() {
    ::dialog_show(NPC_LOWEN, F("There's a ram's horn lying in the grass by the gate of the upper "
                               "meadow, east of the road."));
}

void complaint() {
    ::dialog_show(NPC_TESSA, F("Something's been eating the apples, and it pulled my ladder out "
                               "from under my brother-in-law. He's all right, but he won't go "
                               "near the trees now."));
    ::dialog_show(NPC_TESSA, F("It drops out of the branches of the old trees at the back. I "
                               "haven't been able to get close enough to see what it is."));
}

bool ask() {
    return ::dialog_ask(NPC_TESSA, F("Would you go in and see if you can drive it off? I'll keep "
                                     "watch at the gate."));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll go in."));
    ::dialog_show(NPC_TESSA, F("Watch the branches overhead. That's where it came from last time."));
}

void decline() {
    ::dialog_show(NPC_TESSA, F("I'll wait at the gate. I can't send anybody else under those "
                               "trees."));
}

void waiting() {
    ::dialog_show(NPC_TESSA, F("It's still in the old trees at the back. I'll keep watch here."));
}

void fall() {
    ::dialog_show(NPC_TESSA, F("Above you!"));
}

void mushrooms() {
    ::dialog_show(NPC_TESSA, F("I knew something was in the trees, but I hadn't seen those "
                               "mushrooms before."));
}

void reward() {
    ::dialog_show(NPC_TESSA, F("Thanks. I can get back to the trees now and see how many apples "
                               "we have left."));
    ::dialog_show(NPC_TESSA, F("Take this rosette. I won it at the orchard show. It's the best "
                               "thing I've got to give you."));
}

void thanks() {
    ::dialog_show(NPC_TESSA, F("I was able to pick a whole basket of apples this morning."));
}

bool armor_offer() {
    return ::dialog_ask(NPC_TESSA, F("My old thorn-cut leather work coat is on the rack. It held "
                                     "up through years of pruning. Would you like it for 48 G?"));
}

void armor_sold() {
    ::dialog_show(NPC_TESSA, F("There you are. Fasten it all the way up when you go into the "
                               "brush."));
}

void armor_short() {
    ::dialog_show(NPC_TESSA, F("I need 48 G for the coat. I'll keep it on the rack."));
}

void armor_declined() {
    ::dialog_show(NPC_TESSA, F("It's on the rack when you want it."));
}

bool recruit_offer() {
    return ::dialog_ask(NPC_TESSA, F("The orchard's safe, and I'm tired of standing at the gate. "
                                     "Could you use someone who knows how to swing a pruning "
                                     "hook?"));
}

void recruit_join() {
    ::dialog_show(NPC_TESSA, F("I'll bring the hook. Let me fetch it."));
}

void recruit_full() {
    ::dialog_show(NPC_TESSA, F("Looks like your party's full. You can find me here at the gate."));
}

void recruit_decline() {
    ::dialog_show(NPC_TESSA, F("All right. I'll be here looking after the orchard."));
}

} // namespace briar_queen

namespace chains_below {

bool offer() {
    ::dialog_show(NPC_HALE, F("Hear those three knocks from the shaft? That's my sister Marit. "
                              "It means she needs me to come and get her."));
    ::dialog_show(NPC_HALE, F("She rode down an hour ago to see why the ore carts stopped, and "
                              "she hasn't come up."));
    return ::dialog_ask(NPC_HALE, F("Someone has to stay up here and work the winch. Will you go "
                                    "down and bring her back?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll go down and get her."));
    ::dialog_show(NPC_HALE, F("The hoist is east of the work yard. Face it and tell me when "
                              "you're ready. I'll lower the cage."));
}

void decline() {
    ::dialog_show(NPC_HALE, F("I'll knock back so she knows I'm still here."));
}

void waiting() {
    ::dialog_show(NPC_HALE, F("The hoist is east of the work yard. Face it and tell me when "
                              "you're ready. Three knocks means \"come get me,\" and two means "
                              "\"I'm working on it.\""));
}

bool ride() {
    return ::dialog_ask(NPC_NONE, F("Step into the cage? Hale will work the winch."));
}

void descent_ready() {
    ::dialog_show(NPC_ALDEN, F("Ready, Hale!"));
    ::dialog_show(NPC_HALE, F("Hold on to the bars and keep your hands away from the chains!"));
}

void descent_call() {
    ::dialog_show(NPC_ALDEN, F("Marit? Marit, your brother sent me!"));
}

void reunion_arrive() {
    ::dialog_show(NPC_MARIT, F("Thank goodness someone's here. I picked the lock ten minutes "
                               "ago, but the goblins were between me and the lift."));
    ::dialog_show(NPC_ALDEN, F("I dealt with them. Are you hurt?"));
    ::dialog_show(NPC_MARIT, F("Just a few scrapes. Let's get to the lift before anything else "
                               "comes down."));
}

void reunion_meet() {
    ::dialog_show(NPC_HALE, F("Marit! I thought I'd lost you."));
    ::dialog_show(NPC_MARIT, F("I'm all right, Hale. I heard you knock back. I knew you'd find a "
                               "way to get me out."));
}

void reward() {
    ::dialog_show(NPC_HALE, F("She's had something to eat, and she's already telling Brenna how "
                              "to run the winch. I haven't seen her this cross since we were "
                              "children."));
    ::dialog_show(NPC_HALE, F("Take this apron. I wore it down the shaft for years. It should "
                              "give you some protection."));
}

void thanks() {
    ::dialog_show(NPC_HALE, F("Marit asked me to thank you. She was too shaken up to say it at "
                              "the lift."));
}

} // namespace chains_below

namespace clear_the_mine {

bool offer() {
    ::dialog_show(NPC_BRENNA, F("If you're looking for work, you've come at a bad time."));
    ::dialog_show(NPC_ALDEN, F("I saw your crew waiting outside. What happened?"));
    ::dialog_show(NPC_BRENNA, F("We reopened the old mine in the cliff for its ore. We'd barely "
                                "got to work when creatures came up from below and drove us out."));
    return ::dialog_ask(NPC_BRENNA, F("I need to get my crew back to work safely. Can you clear "
                                      "the mine?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll see what I can do."));
    ::dialog_show(NPC_BRENNA, F("Good. The entrance is in the cliff just west of here."));
}

void decline() {
    ::dialog_show(NPC_BRENNA, F("All right. Stay out of the mine until we've made it safe."));
}

void waiting() {
    ::dialog_show(NPC_BRENNA, F("The entrance is in the cliff west of the dwelling. We left the "
                                "ore down there when we ran."));
}

void already_clear() {
    ::dialog_show(NPC_ALDEN, F("I've already been through the mine and cleared out the creatures."));
    ::dialog_show(NPC_BRENNA, F("That's good news. I was about to ask you to do just that."));
}

void report() {
    ::dialog_show(NPC_ALDEN, F("The southern mine's clear, Brenna."));
    ::dialog_show(NPC_BRENNA, F("I'll tell the crew they can go back in. Here, that was work "
                                "worth paying for."));
}

void wick() {
    ::dialog_show(NPC_BRENNA, F("Take this lantern wick, too. It burns bright and lasts a long "
                                "time. I always carry a spare underground."));
}

void thanks() {
    ::dialog_show(NPC_BRENNA, F("The crew's back at work. It's good to hear the picks again."));
}

bool recruit_offer() {
    return ::dialog_ask(NPC_BRENNA, F("My crew can run the mine now. I'd like to find out where "
                                      "those creatures came from. Have you got room for me?"));
}

void recruit_full() {
    ::dialog_show(NPC_BRENNA, F("Your party's full. You can find me here if a place opens."));
}

void recruit_join() {
    ::dialog_show(NPC_BRENNA, F("Let me get my pick. I know how to use it in a fight."));
}

void recruit_decline() {
    ::dialog_show(NPC_BRENNA, F("Fair enough. I've got plenty to do here."));
}

void tobin() {
    ::dialog_show(NPC_TOBIN, F("We can't go back down with those things in the mine. The "
                               "foreman's inside if you want to know what happened."));
}

void tobin_started() {
    ::dialog_show(NPC_TOBIN, F("So Foreman Brenna sent you. The entrance is in the cliff just "
                               "west of us."));
}

void tobin_clear() {
    ::dialog_show(NPC_TOBIN, F("I went down to check the seam this morning. It's just as we left "
                               "it."));
}

void hale() {
    ::dialog_show(NPC_HALE, F("We had to leave in such a hurry I left my lantern burning. The "
                              "foreman can tell you what happened. She's inside."));
}

void hale_wheel() {
    ::dialog_show(NPC_HALE, F("We borrowed the big wheel from the mill and promised to bring it "
                              "back on Monday."));
    ::dialog_show(NPC_HALE, F("The mill's gone now. We still argue over which Monday."));
}

void hale_started() {
    ::dialog_show(NPC_HALE, F("If you're going in, keep an eye out for goblins. They hoard "
                              "anything shiny."));
}

void hale_clear() {
    ::dialog_show(NPC_HALE, F("You cleared it? I'll be swinging a pick again by dawn."));
}

} // namespace clear_the_mine

namespace cold_iron {

bool offer() {
    ::dialog_show(NPC_ULF, F("Careful of the sparks. What brings you to my forge?"));
    ::dialog_show(NPC_ALDEN, F("I'm traveling south, and I could use a good weapon. People told "
                               "me to ask you."));
    ::dialog_show(NPC_ULF, F("The iron I've got bends or chips. It won't hold an edge against "
                             "the creatures people have been seeing."));
    return ::dialog_ask(NPC_ULF, F("I need cold iron ore from a deep seam that's never seen "
                                   "sunlight. The crew at the old quarry took some out of the "
                                   "southern mine. Will you fetch me a sack?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll ask the miners."));
    ::dialog_show(NPC_ULF, F("Talk to Tobin at the old quarry, west of the road beyond the "
                             "landslide. Tell him I sent you. He owes me for a hundred picks."));
}

void decline() {
    ::dialog_show(NPC_ULF, F("I'll stick to horseshoes for now. The iron I've got is good enough "
                             "for those."));
}

void waiting() {
    ::dialog_show(NPC_ULF, F("Ask Tobin at the old quarry, west of the road beyond the "
                             "landslide. You want a sack of cold iron ore. It's nearly black and "
                             "quite heavy."));
}

void from_tobin() {
    ::dialog_show(NPC_ALDEN, F("Ulf needs a sack of cold iron ore. He says you owe him for a "
                               "hundred picks."));
    ::dialog_show(NPC_TOBIN, F("A hundred and four! I counted them myself. We've got a sack from "
                               "the deep seam that we put aside before the creatures came up."));
    ::dialog_show(NPC_TOBIN, F("It's dark and heavy, and it rings when you strike it. Take it to "
                               "Ulf and tell him we're even."));
}

void forge() {
    ::dialog_show(NPC_ULF, F("That's the stuff. Hear it ring? Give me a moment at the forge."));
}

void forged() {
    ::dialog_show(NPC_ULF, F("Here. I made you a fang from the cold iron. It should hold an edge "
                             "where ordinary iron won't."));
    ::dialog_show(NPC_ULF, F("Take it with you. I'd like to know how it does in a fight."));
}

void thanks() {
    ::dialog_show(NPC_ULF, F("The books in the Archive say the old wards were pinned with cold "
                             "iron before the wall fell. I can see why they'd choose it."));
}

void farewell() {
    ::dialog_show(NPC_ULF, F("Good to see you. Let me know how that fang's holding up."));
}

bool iron_mail() {
    return ::dialog_ask(NPC_ULF, F("I made a mail shirt from the cold iron we had left. Do you "
                                   "want it for 54 G?"));
}

void iron_mail_sold() {
    ::dialog_show(NPC_ULF, F("It's heavy, but it'll keep you alive. Make sure it fits snugly."));
}

void iron_mail_short() {
    ::dialog_show(NPC_ULF, F("The shirt costs 54 G. I'll keep it here for you."));
}

} // namespace cold_iron

namespace fallen_brother {

void oswin() {
    ::dialog_show(NPC_OSWIN, F("Malrec was a pupil here. He was a remarkably gifted young man. "
                               "Such a shame."));
    ::dialog_show(NPC_ALDEN, F("What did he do?"));
    ::dialog_show(NPC_OSWIN, F("He turned Brother Gilbert into a frog."));
    ::dialog_show(NPC_ALDEN, F("Oh."));
    ::dialog_show(NPC_OSWIN, F("Three times."));
    ::dialog_show(NPC_OSWIN, F("The day he left, a book of summoning spells vanished from our "
                               "library."));
    ::dialog_show(NPC_OSWIN, F("Would you look into it? Brother Matthias studied with him. He's "
                               "usually at prayer in the church."));
}

void reminder() {
    ::dialog_show(NPC_OSWIN, F("You'll find Matthias inside the church, between the pews. Give "
                               "him a moment if he's praying."));
}

void clue() {
    ::dialog_show(NPC_MATTHIAS, F("Malrec and I used to stay up trying to make a candle burn "
                                  "underwater. We did get it to work once, though we set the "
                                  "pond on fire."));
    ::dialog_show(NPC_MATTHIAS, F("He used to get up again after I went to bed. I could hear his "
                                  "footsteps right under my pillow."));
    ::dialog_show(NPC_ALDEN, F("Is there a cellar under the dormitory?"));
    ::dialog_show(NPC_MATTHIAS, F("There isn't supposed to be. Try the dormitory southwest of "
                                  "the church. His bed was the last on the right. Check the "
                                  "floor beside it."));
}

void search() {
    ::dialog_show(NPC_ALDEN, F("There's a loose board where the scratches end. I can see stairs "
                               "underneath."));
}

void locked() {
    ::dialog_show(NPC_ALDEN, F("A crystal lock. I need to turn the mirrors to get the light over "
                               "here."));
}

void notebook() {
    ::dialog_show(NPC_ALDEN, F("Here's Malrec's notebook. He's called it \"My Plan for World "
                               "Domination.\""));
    ::dialog_show(NPC_ALDEN, F("\"Step one. Summon an enormous dragon.\" He's underlined "
                               "\"enormous\" six times."));
    ::dialog_show(NPC_ALDEN, F("He's drawn a castle with tall spires on an island. There's a "
                               "wooden bridge leading up to it."));
    ::dialog_show(NPC_ALDEN, F("He's crossed out four seals. Beside the big one he's written "
                               "\"FIND THIS ONE!\""));
    ::dialog_show(NPC_ALDEN, F("Anselm might know the castle. I'll show him at the library, and "
                               "I should tell Matthias at the church, too."));
}

void found() {
    ::dialog_show(NPC_ALDEN, F("I should show the notebook to Anselm at the abbey library."));
}

bool recruit() {
    ::dialog_show(NPC_MATTHIAS, F("He used to draw dragons in the margins of my books. I never "
                                  "thought he'd try to summon one."));
    ::dialog_show(NPC_MATTHIAS, F("I'd like to help put this right. I've been practicing a few "
                                  "spells of my own."));
    return ::dialog_ask(NPC_MATTHIAS, F("Would you like me to come with you?"));
}

void full() {
    ::dialog_show(NPC_MATTHIAS, F("If you need a spellcaster later, you'll find me here between "
                                  "the pews."));
}

void decline() {
    ::dialog_show(NPC_MATTHIAS, F("All right. I'll be here at the church."));
}

void join() {
    ::dialog_show(NPC_MATTHIAS, F("I'll fetch my things. Thank you for taking me along."));
}

void anselm() {
    ::dialog_show(NPC_ANSELM, F("I know those spires. That's Venlor, the castle on the island to "
                                "the northeast. That must be where he's hiding."));
    ::dialog_show(NPC_ALDEN, F("Do you know where to find this last seal?"));
    ::dialog_show(NPC_ANSELM, F("I don't. If we reach it first, we can stop him from breaking it."));
    ::dialog_show(NPC_ANSELM, F("Ask Edda at the Stonehaven Archive for a map of the five seals."));
}

void next() {
    ::dialog_show(NPC_ANSELM, F("Edda keeps the maps at the Archive in Stonehaven. Find that "
                                "fifth seal before Malrec does."));
}

void archive() {
    ::dialog_show(NPC_EDDA, F("A map of the five seals? I'll have to look in the vault."));
}

void oswin_after() {
    ::dialog_show(NPC_OSWIN, F("If you find that book, please keep it well away from Brother "
                               "Gilbert."));
}

void directions() {
    ::dialog_show(NPC_MATTHIAS, F("Look beside the last bed on the right in the dormitory, "
                                  "southwest of the church."));
}

void gilbert() {
    ::dialog_show(NPC_ALDEN, F("Father Oswin told me about Malrec."));
    ::dialog_show(NPC_GILBERT, F("Did he tell you about the frogs?"));
    ::dialog_show(NPC_ALDEN, F("Yes."));
    ::dialog_show(NPC_GILBERT, F("Then you've heard enough."));
}

} // namespace fallen_brother

namespace fifth_seal {

void rook() {
    ::dialog_show(NPC_ROOK, F("The bat's back. It went round the lake three times. There were "
                              "things on the bank following it."));
    ::dialog_show(NPC_ALDEN, F("The same bat?"));
    ::dialog_show(NPC_ROOK, F("Well, I didn't get its name the first time."));
}

void maren() {
    ::dialog_show(NPC_MAREN, F("There's slime in the storeroom, so I've moved the stock out "
                               "here. What do you need?"));
}

void eliza() {
    ::dialog_show(NPC_ELIZA, F("My cups rattled all the way to the edge of the shelf last night."));
    ::dialog_show(NPC_ALDEN, F("Another rat?"));
    ::dialog_show(NPC_ELIZA, F("It came from under the floor, Alden. The whole house shook."));
}

void willa() {
    ::dialog_show(NPC_WILLA, F("I followed that lantern before dawn. It was Sella going out to "
                               "light the torches."));
    ::dialog_show(NPC_WILLA, F("She stopped down by the lake on her way home."));
}

void watch() {
    ::dialog_show(NPC_ALDEN, F("Sella, is there a way under the old mine?"));
    ::dialog_show(NPC_ALDEN, F("I thought the miners closed it."));
    ::dialog_show(NPC_SELLA, F("They did. At the end of a shift, things started coming up that "
                               "nobody had seen go down."));
    ::dialog_show(NPC_SELLA, F("On my first morning on watch, they gave me a spear and a flask "
                               "of oil. They told me to keep the road clear and both torches lit."));
    ::dialog_show(NPC_ALDEN, F("What happens if one goes out?"));
    ::dialog_show(NPC_SELLA, F("Well, lad, I'm eighty-three. Shall we find out?"));
    ::dialog_show(NPC_SELLA, F("Meet me at the mine west of the village. Give the torch on the "
                               "right a tug."));
}

void hint() {
    ::dialog_show(NPC_SELLA, F("The one on the right, lad. Give it a good tug."));
}

void shortcut() {
    ::dialog_show(NPC_SELLA, F("I've been watching the mine since the grass burned. I thought "
                               "someone might come looking for the way down."));
    ::dialog_show(NPC_ALDEN, F("Can you show me?"));
    ::dialog_show(NPC_SELLA, F("Stand back a bit."));
}

void latch() {
    ::dialog_show(NPC_SELLA, F("Lift the torch out of its bracket and you'll find the catch."));
    ::dialog_show(NPC_ALDEN, F("How far down do the stairs go?"));
    ::dialog_show(NPC_SELLA, F("I sent Bram down for a look when he was a boy. He was back in "
                               "about six seconds."));
}

void below() {
    ::dialog_show(NPC_SELLA, F("Watch your footing. The steps are narrow."));
}

void willa_mine() {
    ::dialog_show(NPC_WILLA, F("Sella's gone back to the old mine. Take the path along the south "
                               "side of the lake."));
}

void bram_mine() {
    ::dialog_show(NPC_BRAM, F("Sella sent me down those steps once. I got as far as the first "
                              "bend."));
    ::dialog_show(NPC_ALDEN, F("What did you see?"));
    ::dialog_show(NPC_BRAM, F("Nothing. I heard somebody coming up."));
}

void left() {
    ::dialog_show(NPC_SELLA, F("Leave that one burning, lad. It's the one on the right you want."));
}

void blue() {
    ::dialog_show(NPC_SELLA, F("The left one went blue last night."));
    ::dialog_show(NPC_ALDEN, F("Does that happen often?"));
    ::dialog_show(NPC_SELLA, F("Once before. The day they closed the mine."));
}

} // namespace fifth_seal

namespace ghost_ship {

void letter() {
    ::dialog_show(NPC_PELL, F("I found this in my postbag this morning. I'd know the captain's "
                              "handwriting anywhere."));
    ::dialog_show(NPC_ALDEN, F("What's wrong?"));
    ::dialog_show(NPC_PELL, F("His ship sank off the headland years ago. He says his crew can't "
                              "leave until someone takes their last letters home."));
    ::dialog_show(NPC_PELL, F("I went out there. In that fog they took me for a thief. I barely "
                              "got away."));
}

bool ask() {
    return ::dialog_ask(NPC_PELL, F("Will you bring me their letters? I'll see that the families "
                                    "get them."));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll try. How do I call them?"));
    ::dialog_show(NPC_PELL, F("The captain mentions a special knock for the post. The cook "
                              "scratched the signals on the stove in their old galley."));
    ::dialog_show(NPC_PELL, F("Past the bridge, take the path east off the road. The galley's "
                              "the little hut along that path. Be ready to defend yourself."));
}

void decline() {
    ::dialog_show(NPC_PELL, F("I understand. I'll keep the letter here in case you change your "
                              "mind."));
}

void waiting() {
    ::dialog_show(NPC_PELL, F("Look for the hut on the headland path, east of the road past the "
                              "bridge. The cook scratched their signals on the stove."));
}

void reminder() {
    ::dialog_show(NPC_PELL, F("Follow the path east from the hut. Knock on the mooring stump by "
                              "the flag. Keep your guard up, even if you get the signal right."));
}

void stove() {
    ::dialog_show(NPC_NONE, F("Under a smear of soot on the stove door is a drawing of a mooring "
                              "stump and a list of signals."));
    ::dialog_show(NPC_NONE, F("\"One knock for water. Two for mail. Three for danger.\""));
    ::dialog_show(NPC_ALDEN, F("There's a little flag beside the stump on this drawing. I'll "
                               "follow the path east to the shore."));
}

void signal_needed() {
    ::dialog_show(NPC_ALDEN, F("This must be where the crew waits for the post. I'd better check "
                               "the stove in the hut west of here for the signal."));
}

SIGNAL signal() {
    ::dialog_show(NPC_NONE, F("The captain's compass rests on the mooring stump. How will you "
                              "call for the mail?"));
    static constexpr char PROGMEM ONE_LABEL[] = "Knock once";
    static constexpr char PROGMEM TWO_LABEL[] = "Knock twice";
    static constexpr char PROGMEM THREE_LABEL[] = "Knock three times";
    static constexpr char const PROGMEM* const PROGMEM OPTIONS[] = {
        ONE_LABEL, TWO_LABEL, THREE_LABEL};
    return (SIGNAL)::dialog_options_ex(NPC_NONE, OPTIONS, 3, true);
}

void water() {
    ::dialog_show(NPC_NONE, F("A bucket bumps against the shore. The crew stays out of sight."));
}

void danger() {
    ::dialog_show(NPC_NONE, F("A warning horn sounds far out in the fog. No one comes ashore."));
}

void shore() {
    ::dialog_show(NPC_ALDEN, F("Captain! Pell sent me for the letters."));
}

void attack() {
    ::dialog_show(NPC_ALDEN, F("Wait! I'm here to help!"));
}

void handover() {
    ::dialog_show(NPC_ALDEN, F("Can you see me now, Captain? I'm here for the post."));
    ::dialog_show(NPC_NONE, F("You got the crew's letters!"));
}

void farewell() {
    ::dialog_show(NPC_ALDEN, F("I'll make sure they get home."));
}

void report() {
    ::dialog_show(NPC_ALDEN, F("The fog lifted after the fight. The captain gave me these before "
                               "he left."));
    ::dialog_show(NPC_PELL, F("He wrapped them in sailcloth. Look at that. The paper's still dry."));
    ::dialog_show(NPC_PELL, F("I know every family on these envelopes. I'll take these round "
                              "myself."));
}

void thanks() {
    ::dialog_show(NPC_PELL, F("The cook's daughter read hers to me twice. He'd finally written "
                              "down how he made that stew."));
}

} // namespace ghost_ship

namespace giant_rat {

void greeting() {
    ::dialog_show(NPC_ELIZA, F("Alden, there you are. I need your help."));
}

void plea() {
    ::dialog_show(NPC_ELIZA, F("There's an enormous rat in my bedroom, and I can't get it to "
                               "leave."));
    ::dialog_show(NPC_ALDEN, F("How big are we talking?"));
    ::dialog_show(NPC_ELIZA, F("It was halfway across the bedroom before I could shut the door. "
                               "I didn't stop to measure it."));
    ::dialog_show(NPC_ALDEN, F("I'll go and take care of it. Wait here until I get back."));
}

void thanks() {
    ::dialog_show(NPC_ELIZA, F("Thanks, Alden. Please be careful when you open that door."));
}

void waiting() {
    ::dialog_show(NPC_ELIZA, F("I'll be here when you're done. It's in the bedroom."));
}

void sighting() {
    ::dialog_show(NPC_ALDEN, F("Oh, it is big."));
    ::dialog_show(NPC_ALDEN, F("I'd better think about how I'm going to fight it."));
}

void party_hint() {
    ::dialog_show(NPC_NONE, F("Press B to access the Party menu, which gives information on each "
                              "party member's classes, perks, equipment, and special abilities."));
}

void report() {
    ::dialog_show(NPC_ALDEN, F("The rat's gone. You can go home now."));
    ::dialog_show(NPC_ELIZA, F("Oh, thank goodness. Are you all right?"));
    ::dialog_show(NPC_ALDEN, F("I'm fine. I don't think it's coming back."));
    ::dialog_show(NPC_ELIZA, F("Where on earth did a rat that size come from?"));
    ::dialog_show(NPC_ALDEN, F("I don't know. What have you been feeding it?"));
    ::dialog_show(NPC_ELIZA, F("Alden!"));
    ::dialog_show(NPC_ELIZA, F("Here, take this potion. You might need it the next time you run "
                               "into something like that."));
}

void advice() {
    ::dialog_show(NPC_ELIZA, F("You should tell Bram. He's been worried about the creatures "
                               "people have been seeing."));
}

void supplies_hint() {
    ::dialog_show(NPC_NONE, F("Press B to access the Supplies menu, where you can use potions "
                              "and other items to restore your party."));
}

void grateful() {
    ::dialog_show(NPC_ELIZA, F("It's good to be back in my garden. Thanks again, Alden."));
    ::dialog_show(NPC_ELIZA, F("Corwin lets rooms at the inn if you need a rest. You look like "
                               "you could use one."));
}

} // namespace giant_rat

namespace go_home {

void waking() {
    ::dialog_show(NPC_ALDEN, F("Was that thunder?"));
}

void which_way() {
    ::dialog_show(NPC_ALDEN, F("I'd better head home."));
}

void journal_hint() {
    ::dialog_show(NPC_NONE, F("Press B to pause the game and open your Journal."));
}

void boulders() {
    ::dialog_show(NPC_ALDEN, F("Those boulders weren't there before I fell asleep. Maybe I can "
                               "push them out of the way."));
    ::dialog_show(NPC_NONE, F("Press A while facing something to interact with it."));
}

} // namespace go_home

namespace hollow_mountain {

void meeting() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Would you stop doing that?"));
    ::dialog_show(NPC_ALDEN, F("Step away from the seal."));
    ::dialog_show(NPC_HOODED_FIGURE, F("I've spent six years working this out!"));
}

void triumph() {
    ::dialog_show(NPC_HOODED_FIGURE, F("YES! At last! My magnificent, terrible..."));
}

void disappointment() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Oh, for goodness' sake."));
}

void key() {
    ::dialog_show(NPC_ALDEN, F("There's a key in the puddle."));
    ::dialog_show(NPC_ALDEN, F("It's got Venlor's crest on it. Malrec must've dropped it."));
}

void escape() {
    ::dialog_show(NPC_ALDEN, F("They're heading up the rails toward the village!"));
}

void alarm() {
    ::dialog_show(NPC_ALDEN, F("Bram! A whole pack of monsters came up out of the mine. They're "
                               "heading this way."));
    ::dialog_show(NPC_BRAM, F("How many?"));
    ::dialog_show(NPC_ALDEN, F("I counted twelve before I had to get out of the way."));
    ::dialog_show(NPC_BRAM, F("I'll ring the bell. We need to get everyone indoors."));
}

void hurry() {
    ::dialog_show(NPC_SELLA, F("Six seconds, lad. That's all it took them to get up those "
                               "stairs. Go warn Bram!"));
}

void arrival() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Who dares interrupt the great Malrec?"));
    ::dialog_show(NPC_ALDEN, F("I'm Alden."));
    ::dialog_show(NPC_HOODED_FIGURE, F("I wasn't asking for your name."));
}

void summon() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Up, my beauties! Guard the crystals!"));
}

void lines() {
    ::dialog_show(NPC_ALDEN, F("There. The light meets the ring just where the other four broke."));
    ::dialog_show(NPC_ALDEN, F("If I put out all three of those crystals, the lines won't meet."));
}

void rebuff() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Kindly keep your hands off those crystals."));
}

void first_success() {
    ::dialog_show(NPC_ALDEN, F("That did it. Two more."));
}

void second_success() {
    ::dialog_show(NPC_ALDEN, F("Just one left."));
}

void force() {
    ::dialog_show(NPC_ALDEN, F("The lines don't meet anymore. It's over."));
    ::dialog_show(NPC_HOODED_FIGURE, F("I can still force the whole spell through."));
    ::dialog_show(NPC_ALDEN, F("You'll tear it open!"));
}

} // namespace hollow_mountain

namespace homecoming {

void abbey_news() {
    ::dialog_show(NPC_ELIZA, F("Brother Gilbert sent word that Malrec is staying at the abbey. "
                               "They've put him to work sweeping the stairs."));
}

void keep_news() {
    ::dialog_show(NPC_ELIZA, F("Pell says they've put Malrec in a cell under the Keep in "
                               "Stonehaven. He's already written three letters of complaint, and "
                               "the guards are tired of carrying them."));
}

void bridge_built_news() {
    ::dialog_show(NPC_ELIZA, F("Did you come home over Tamsin's bridge? Half the village is "
                               "already walking to Stonehaven for the market."));
}

void bridge_open_news() {
    ::dialog_show(NPC_ELIZA, F("Tamsin's bridge still isn't finished, so you must have come the "
                               "long way round. She says she only needs a windlass and a free "
                               "afternoon."));
}

void garrick() {
    ::dialog_show(NPC_GARRICK, F("It's a quiet night in the village. I could get used to this."));
}

void brenna() {
    ::dialog_show(NPC_BRENNA, F("The mine's quiet and the dragon's gone. I'll give my crew "
                                "tomorrow off."));
}

void jory() {
    ::dialog_show(NPC_JORY, F("This pie is better than anything I ever dug up."));
}

void matthias_abbey() {
    ::dialog_show(NPC_MATTHIAS, F("Malrec is with the brothers now. I'll visit on feast days and "
                                  "bring his favorite pastry."));
}

void matthias_keep() {
    ::dialog_show(NPC_MATTHIAS, F("A cell in Stonehaven. I'll go and see him once I've rested, "
                                  "and bring a pencil so he can fix the wings."));
}

void tamsin_built() {
    ::dialog_show(NPC_TAMSIN, F("We came home across my bridge, and it held. I'm very pleased."));
}

void tamsin_open() {
    ::dialog_show(NPC_TAMSIN, F("I still owe the village a bridge. Give me an afternoon and a "
                                "windlass, and I'll finish it."));
}

void voss() {
    ::dialog_show(NPC_VOSS, F("I've seen sieges end worse than this. Pass the pie."));
}

void isolde() {
    ::dialog_show(NPC_ISOLDE, F("Home is just another stop on my route. I'll stay for the pie, "
                                "and then I'll see about the road."));
}

void tessa() {
    ::dialog_show(NPC_TESSA, F("Are those apples in the crust? They are. I approve."));
}

void cuthbert_abbey() {
    ::dialog_show(NPC_CUTHBERT, F("Malrec's staying at the abbey. I'll make sure Brother Hugh "
                                  "feeds him properly."));
}

void cuthbert_keep() {
    ::dialog_show(NPC_CUTHBERT, F("A cell in Stonehaven is damp. I'll send a tonic for him."));
}

void maud() {
    ::dialog_show(NPC_MAUD, F("I can hold a gate on an empty stomach, but I'd rather not. May I "
                              "have some pie?"));
}

void tilda() {
    ::dialog_show(NPC_TILDA, F("Another beautiful day! I watched the whole fight from here. The "
                               "dragon looked just like a cloud until it moved."));
}

void rook() {
    ::dialog_show(NPC_ROOK, F("Everyone believes me about the creatures now, and I'm not sure I "
                              "like it. I'll say it again, though. That dragon was bigger than "
                              "the bat."));
}

void willa_abbey() {
    ::dialog_show(NPC_WILLA, F("They've sent Malrec to the abbey. Brother Hugh says he's "
                               "sweeping the stairs, but he sweeps the same step twice."));
}

void willa_keep() {
    ::dialog_show(NPC_WILLA, F("They've put Malrec in a cell at Stonehaven. Pell says he asked "
                               "for a window and a desk, and they gave him a bucket."));
}

void hamlin_built() {
    ::dialog_show(NPC_HAMLIN, F("Tamsin's bridge makes a fine fishing spot, and I can reach the "
                                "far bank without wading. I may never go home."));
}

void hamlin_open() {
    ::dialog_show(NPC_HAMLIN, F("The east bridge still isn't finished. Tamsin says it only needs "
                                "a windlass and a free afternoon, but she said that last week."));
}

void petra_mirror() {
    ::dialog_show(NPC_PETRA, F("The old house is quiet now. I almost miss the scraping."));
}

void petra_scrape() {
    ::dialog_show(NPC_PETRA, F("They say the dragon's gone, which is wonderful. I'd still like "
                               "to know what's been scraping in the old house."));
}

void bram() {
    ::dialog_show(NPC_BRAM, F("You brought the whole village home safely, Alden. I keep looking "
                              "for something to guard, but there's only the bridge, and it's "
                              "behaving."));
}

void tamsin_dragon() {
    ::dialog_show(NPC_TAMSIN, F("I heard the dragon's gone. The council says there's no hurry "
                                "about the bridge now, but I think there's always a hurry for a "
                                "bridge."));
}

bool inn_offer() {
    ::dialog_show(NPC_CORWIN, F("Welcome home. The families you protected won't hear of a charge "
                                "for your room."));
    return ::dialog_ask(NPC_CORWIN, F("It's on the house, every night. Would you like one?"));
}

} // namespace homecoming

namespace hungry_mirror {

bool offer() {
    ::dialog_show(NPC_PETRA, F("I went inside to look at the old mirror. There was a girl in the "
                               "glass, so I waved at her."));
    ::dialog_show(NPC_PETRA, F("She waved back, and the next thing I knew, my sandwich was gone."));
    return ::dialog_ask(NPC_PETRA, F("Would you go and see if she's still there?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll have a look."));
    ::dialog_show(NPC_PETRA, F("The mirror's on the north wall of the old house, by the window. "
                               "I'd leave your lunch here."));
}

void decline() {
    ::dialog_show(NPC_PETRA, F("I suppose the mirror can wait. I'll eat my lunch at home from "
                               "now on."));
}

void waiting() {
    ::dialog_show(NPC_PETRA, F("Go right up to the mirror on the north wall, by the window. "
                               "That's where I saw her."));
}

void ripple() {
    ::dialog_show(NPC_ALDEN, F("The glass is rippling. Is someone waving at me?"));
}

void sandwich() {
    ::dialog_show(NPC_MIRRA, F("Oh! You got both crystals lit. I've been waiting for someone to "
                               "get the mirrors right."));
    ::dialog_show(NPC_MIRRA, F("I'm sorry I took your sandwich. I meant to have one bite, but I "
                               "liked the jam."));
    ::dialog_show(NPC_MIRRA, F("Here, you can have the rest. Will you tell the lady I'm sorry?"));
    ::dialog_show(NPC_ALDEN, F("I will."));
}

void reward() {
    ::dialog_show(NPC_ALDEN, F("I found the girl in the glass. She asked me to say she was "
                               "sorry. Here's your sandwich."));
    ::dialog_show(NPC_PETRA, F("Oh, you can keep it. I've already had lunch."));
    ::dialog_show(NPC_PETRA, F("Take this Moonweave Robe, though. It's been in my chest for "
                               "years. You'll get more use out of it than I will."));
}

void thanks() {
    ::dialog_show(NPC_PETRA, F("I wonder if she'd like her own sandwich next time."));
}

} // namespace hungry_mirror

namespace inn {

bool offer() {
    ::dialog_show(NPC_CORWIN, F("Welcome to the inn, traveler."));
    return ::dialog_ask(NPC_CORWIN, F("A room for the night is 10 gold. Would you like one?"));
}

void directions() {
    ::dialog_show(NPC_CORWIN, F("Thanks. Your room is the last one down the hall, at the east "
                                "end."));
}

void declined() {
    ::dialog_show(NPC_CORWIN, F("Another time, then."));
}

void short_of_gold() {
    ::dialog_show(NPC_CORWIN, F("I'm afraid that isn't quite enough. A room is 10 gold."));
}

void reserved() {
    ::dialog_show(NPC_CORWIN, F("Your room's ready. It's the last one down the hall, at the east "
                                "end."));
}

void unpaid() {
    ::dialog_show(NPC_ALDEN, F("I should pay Corwin for a room before I use a bed here."));
}

void taken() {
    ::dialog_show(NPC_ALDEN, F("Someone else is staying here. I'd better leave their bed alone."));
}

void rested() {
    ::dialog_show(NPC_ALDEN, F("We all feel better after some sleep."));
}

void isolde() {
    ::dialog_show(NPC_ISOLDE, F("I only meant to stay one night, but I'm still here because the "
                                "bridge closed."));
}

void isolde_open() {
    ::dialog_show(NPC_ISOLDE, F("I hear the bridge is open again. With creatures like that "
                                "about, I'm in no hurry to cross it."));
}

void fenn() {
    ::dialog_show(NPC_FENN, F("I walked all day to get here, and my feet are still aching. I "
                              "don't think I'll go anywhere tomorrow."));
}

void fenn_coat() {
    ::dialog_show(NPC_FENN, F("That coat in the hall is the one I wore here. Come winter, it "
                              "goes to whoever has the farthest to walk."));
    ::dialog_show(NPC_FENN, F("I usually sleep in my leather jerkin when I'm traveling. You "
                              "never know when you'll have to get up in a hurry."));
    ::dialog_show(NPC_NONE, F("A Leather Jerkin raises maximum HP by 3. Resting restores HP."));
}

void odile() {
    ::dialog_show(NPC_ODILE, F("I came to study old writing. One of my books mentions a shrine "
                               "near this village where people used to study magic."));
    ::dialog_show(NPC_ODILE, F("If the writing is still there, you may need a special light to "
                               "see it."));
}

bool own_bed() {
    return ::dialog_ask(NPC_NONE, F("Your own bed. Sleep until morning?"));
}

void own_rested() {
    ::dialog_show(NPC_ALDEN, F("Nothing beats my own bed. I feel like myself again."));
}

bool guest_bed() {
    return ::dialog_ask(NPC_NONE, F("A bed is made up for travelers. Sleep until morning?"));
}

bool greta_offer() {
    ::dialog_show(NPC_GRETA, F("Welcome to the Stonehaven inn. Wipe your boots, please."));
    return ::dialog_ask(NPC_GRETA, F("A room for the night is 10 gold. Would you like one?"));
}

void greta_directions() {
    ::dialog_show(NPC_GRETA, F("Thank you. Yours is at the far east end of the back hall. Go up "
                               "the passage and turn right."));
}

void greta_declined() {
    ::dialog_show(NPC_GRETA, F("Suit yourself. The fire stays lit either way."));
}

void greta_short() {
    ::dialog_show(NPC_GRETA, F("That's not enough for a room. It's 10 gold."));
}

void greta_reserved() {
    ::dialog_show(NPC_GRETA, F("Your room's ready. It's at the far east end of the back hall."));
}

void greta_unpaid() {
    ::dialog_show(NPC_ALDEN, F("I should pay Greta for a room before I use a bed here."));
}

void greta_taken() {
    ::dialog_show(NPC_ALDEN, F("Someone else has this room. I'd better leave their bed alone."));
}

} // namespace inn

namespace inscription_shrine {

void lantern() {
    ::dialog_show(NPC_ALDEN, F("A lantern? Wait, what's happening?"));
    ::dialog_show(NPC_NONE, F("Magical light swirls around you!"));
}

} // namespace inscription_shrine

namespace last_crossing {

void orders() {
    ::dialog_show(NPC_BRAM, F("Alden! A giant bat came down by the barn and Rook ran inside."));
    ::dialog_show(NPC_ALDEN, F("Is anyone else in there?"));
    ::dialog_show(NPC_BRAM, F("I only saw Rook. Clear the lane and get them to the inn. Corwin's "
                              "taking people in."));
}

void find() {
    ::dialog_show(NPC_BRAM, F("Look behind the crates in the barn. That's where Rook's likely to "
                              "be hiding."));
}

void shelter() {
    ::dialog_show(NPC_ELIZA, F("I've got four families in my front room, and there are six "
                               "children sharing my bed."));
    ::dialog_show(NPC_ALDEN, F("Is there anything else you need?"));
    ::dialog_show(NPC_ELIZA, F("Just get the road clear, Alden. A mushroom's been trying to get "
                               "down the chimney, and everyone in here can hear it."));
}

void beds() {
    ::dialog_show(NPC_CORWIN, F("I've laid mattresses on the floor. If you find anyone who's "
                                "hurt, bring them to me. I've kept my bed free."));
}

void hidden() {
    ::dialog_show(NPC_ROOK, F("Shut the door! It'll see us!"));
    ::dialog_show(NPC_ALDEN, F("Stay down. I'll clear the lane."));
}

void found() {
    ::dialog_show(NPC_ALDEN, F("Rook? You can come out. The bat's gone."));
    ::dialog_show(NPC_ROOK, F("It came right at me, Alden. I barely made it inside."));
    ::dialog_show(NPC_ALDEN, F("You're safe now. Go straight to the inn. Corwin's there, and "
                               "I'll meet Bram at the bridge."));
}

void safe() {
    ::dialog_show(NPC_ROOK, F("Corwin's given me a blanket. I'm keeping it over my head for a "
                              "bit."));
}

void thanks() {
    ::dialog_show(NPC_ROOK, F("Bram believed me this time. He even came over to say he was sorry."));
}

void pledge() {
    ::dialog_show(NPC_BRAM, F("First time you came down this road, I told you to turn around."));
    ::dialog_show(NPC_ALDEN, F("I remember."));
    ::dialog_show(NPC_BRAM, F("Today I'm asking you to stand here with me."));
}

void inn_open() {
    ::dialog_show(NPC_BRAM, F("A goblin's heading for the inn. If you clear the southern mine "
                              "and tell Brenna, her crew can help block the lane."));
}

void pond_open() {
    ::dialog_show(NPC_BRAM, F("There's a slime coming round the pond. If you get Jory out of the "
                              "sunken hall and tell Nessa he's safe, he can help us net it."));
}

void duel() {
    ::dialog_show(NPC_BRAM, F("If you beat Voss in a duel in Stonehaven, he'll take the watch "
                              "after the first fight. That'll give us time to recover fully."));
}

void relief() {
    ::dialog_show(NPC_BRAM, F("Voss will take the watch after the first fight. We'll have time "
                              "to recover."));
}

void smith_offer() {
    ::dialog_show(NPC_BRAM, F("If you help Ulf forge the Iron Fang in Stonehaven, he'll send "
                              "medicine for after the first fight."));
}

void smith_ready() {
    ::dialog_show(NPC_BRAM, F("Ulf's parcel is here. We'll open it after the first fight."));
}

bool defend() {
    return ::dialog_ask(NPC_BRAM, F("Once we step onto the bridge, there's no turning back until "
                                    "it's over. Ready?"));
}

void east_open() {
    ::dialog_show(NPC_BRAM, F("A giant bat's coming in from the east. If you finish Tamsin's "
                              "bridge, Pell can get here in time to stop it."));
}

void east_guarded() {
    ::dialog_show(NPC_BRAM, F("Pell can get here in time to stop the bat now that Tamsin's "
                              "bridge is finished. We'll have to handle the giant."));
}

void wait() {
    ::dialog_show(NPC_BRAM, F("Take the time you need. I'll keep watch here."));
}

void pell() {
    ::dialog_show(NPC_PELL, F("Stonehaven watch! We'll take the east road!"));
    ::dialog_show(NPC_BRAM, F("Thank goodness you made it. There's a bat coming in from that "
                              "side."));
}

void miners() {
    ::dialog_show(NPC_BRENNA, F("Put the long beams across the lane to the inn and wedge the "
                                "short ones underneath."));
    ::dialog_show(NPC_BRAM, F("Will that hold?"));
    ::dialog_show(NPC_BRENNA, F("Aye, if we get the braces tight. Keep everyone back until we're "
                                "finished."));
}

void pond() {
    ::dialog_show(NPC_JORY, F("Bram! Two wakes on the pond, coming round behind us!"));
    ::dialog_show(NPC_BRAM, F("Get a net across the shallows!"));
}

void watch() {
    ::dialog_show(NPC_VOSS, F("You two, take the watch. Bring anyone who's hurt indoors so we "
                              "can get a look at them."));
}

void charge() {
    ::dialog_show(NPC_BRAM, F("Let them crowd onto the planks. They can't all get at us at once."));
}

void rumble() {
    ::dialog_show(NPC_ALDEN, F("The bridge is still shaking. Can you see what's coming?"));
    ::dialog_show(NPC_BRAM, F("Look up the road. That thing's taller than the barn."));
}

void supplies() {
    ::dialog_show(NPC_BRAM, F("Here's Ulf's parcel. There are two potions and a revive inside."));
    ::dialog_show(NPC_ALDEN, F("I'll keep them handy for the next fight."));
}

void aid() {
    ::dialog_show(NPC_VOSS, F("Fresh watch is here. Get yourselves patched up."));
}

bool ready() {
    ::dialog_show(NPC_BRAM, F("If that thing gets across the bridge, I don't know how we'll stop "
                              "it from reaching the village."));
    return ::dialog_ask(NPC_BRAM, F("We'll have to bring it down right here. Are you ready?"));
}

void late() {
    ::dialog_show(NPC_PELL, F("Stonehaven watch, reporting for duty! We came round by the quarry "
                              "as fast as we could."));
    ::dialog_show(NPC_BRAM, F("I'm glad you're here. Can you help us clear the road and check if "
                              "anyone's hurt?"));
}

void held() {
    ::dialog_show(NPC_BRAM, F("Edda's on the north bank. I think she brought Malrec's notebook."));
}

void bank() {
    ::dialog_show(NPC_BRAM, F("Go on. Edda's waiting just up the road."));
}

void quiet() {
    ::dialog_show(NPC_BRAM, F("The road's quiet. I think we can tell people it's safe to come "
                              "out."));
}

void notebook() {
    ::dialog_show(NPC_EDDA, F("I've been through Malrec's notebook. Look at the diagrams at the "
                              "bottom of this page."));
    ::dialog_show(NPC_ALDEN, F("These are the creatures we've been fighting."));
    ::dialog_show(NPC_EDDA, F("There's a different spell for each one, but they all start with "
                              "the same circle. It's drawn on the floor of his chamber at Venlor."));
    ::dialog_show(NPC_ALDEN, F("If I break the circle, can he still summon them?"));
    ::dialog_show(NPC_EDDA, F("No. Can you get into the keep?"));
    ::dialog_show(NPC_ALDEN, F("I found his key after he fled the mine. I'll go to Venlor and "
                               "finish this."));
}

void gathering() {
    ::dialog_show(NPC_BRAM, F("They're gathering across the river. We've got a little time "
                              "before they reach the bridge."));
}

TOPICS topics() {
    static constexpr char PROGMEM STATUS_LABEL[] = "How are defenses?";
    static constexpr char PROGMEM HELP_LABEL[] = "Who could help?";
    static constexpr char PROGMEM STAND_LABEL[] = "I'm ready.";
    static constexpr char PROGMEM LEAVE_LABEL[] = "I'll be back.";
    static constexpr char const PROGMEM* const PROGMEM OPTIONS[] = {
        STATUS_LABEL, HELP_LABEL, STAND_LABEL, LEAVE_LABEL};
    return (TOPICS)::dialog_options_ex(NPC_BRAM, OPTIONS, 4, true);
}

void all_here() {
    ::dialog_show(NPC_BRAM, F("Everyone I could ask is doing their part. It's down to us at the "
                              "bridge."));
}

void none_yet() {
    ::dialog_show(NPC_BRAM, F("Just the two of us so far. We can still hold the bridge."));
}

void no_more() {
    ::dialog_show(NPC_BRAM, F("That's everyone for the first stand. There's still the east road "
                              "to think about."));
}

void always() {
    ::dialog_show(NPC_BRAM, F("We'll have a brute and a snake on the bridge whatever we do."));
}

void both_open() {
    ::dialog_show(NPC_BRAM, F("There's a goblin on the inn road and a slime coming round the "
                              "pond. Both will reach us."));
}

void inn_only() {
    ::dialog_show(NPC_BRAM, F("The miners have the inn road. The slime can still get through by "
                              "the pond."));
}

void pond_only() {
    ::dialog_show(NPC_BRAM, F("Jory's watching the pond. There's still a goblin coming up the "
                              "inn road."));
}

void both_held() {
    ::dialog_show(NPC_BRAM, F("The miners have the lane and Jory's at the pond. We can leave "
                              "those two to them."));
}

void both_supplied() {
    ::dialog_show(NPC_BRAM, F("Voss can relieve us after the first fight. Ulf sent medicine, too."));
}

void east_help() {
    ::dialog_show(NPC_BRAM, F("If you finish Tamsin's bridge, Pell can bring the Stonehaven "
                              "watch down the east road."));
}

void breath() {
    ::dialog_show(NPC_ALDEN, F("Are you all right?"));
    ::dialog_show(NPC_BRAM, F("I will be. Give me a moment."));
}

void apology() {
    ::dialog_show(NPC_BRAM, F("Rook."));
    ::dialog_show(NPC_ROOK, F("What?"));
    ::dialog_show(NPC_BRAM, F("I'm sorry I didn't believe you."));
    ::dialog_show(NPC_ROOK, F("It was bigger the first time."));
}

void full_pack() {
    ::dialog_show(NPC_BRAM, F("Take what you can carry. I'll leave the rest here for the watch."));
}

} // namespace last_crossing

namespace lost_explorer {

void barn() {
    ::dialog_show(NPC_NESSA, F("Oh, Alden. Have you got a moment?"));
}

void call() {
    ::dialog_show(NPC_NESSA, F("Alden! Can I speak to you?"));
}

void returned() {
    ::dialog_show(NPC_NESSA, F("I'm glad you made it back from across the river. I need your "
                               "help."));
}

void request() {
    ::dialog_show(NPC_NESSA, F("My friend Jory went exploring across the bridge before the "
                               "creatures appeared. He should've been back by now."));
    ::dialog_show(NPC_ALDEN, F("Do you know where he was going?"));
    ::dialog_show(NPC_NESSA, F("He talked about some fallen stones south of the river, off the "
                               "road to the old watchtower. Will you look for him?"));
    ::dialog_show(NPC_ALDEN, F("I'll find him, Nessa."));
    ::dialog_show(NPC_NESSA, F("Thank you. Take this. It's his spare key. He likes to lock gates "
                               "behind him, and then lose things."));
    ::dialog_show(NPC_NONE, F("You got Jory's spare key!"));
}

void key_asked() {
    ::dialog_show(NPC_ALDEN, F("Nessa, Jory left a note under some fallen stones south of the "
                               "river. He says you have his spare key."));
    ::dialog_show(NPC_NESSA, F("He's still down there?! He gave me that key weeks ago. I've been "
                               "using it as a bookmark."));
    ::dialog_show(NPC_NESSA, F("Here, take it. Please bring him home."));
    ::dialog_show(NPC_NONE, F("You got Jory's spare key!"));
}

void note() {
    ::dialog_show(NPC_NONE, F("A note is pinned to the wall."));
    ::dialog_show(NPC_NONE, F("\"Gate locked, so nothing follows me in. If I'm not back by "
                              "supper, ask Nessa for my spare key. -Jory\""));
    ::dialog_show(NPC_ALDEN, F("Supper was a long time ago."));
}

void gate_locked() {
    ::dialog_show(NPC_NONE, F("The gate is locked. There's a note pinned to the wall beside it."));
}

void gate_unlocked() {
    ::dialog_show(NPC_NONE, F("Jory's spare key turns, and the bars drop into the floor."));
}

void waiting() {
    ::dialog_show(NPC_NESSA, F("Have you found Jory? He was looking for fallen stones off the "
                               "road to the old watchtower."));
}

void report() {
    ::dialog_show(NPC_ALDEN, F("I found Jory in a cell under those fallen stones. He's out and "
                               "he's safe."));
    ::dialog_show(NPC_NESSA, F("Oh, thank goodness. I was beginning to think I'd never see him "
                               "again."));
    ::dialog_show(NPC_NESSA, F("Here, take this. I'm glad I asked you to go."));
}

void farewell() {
    ::dialog_show(NPC_NESSA, F("I'll sleep better now that I know Jory's safe."));
}

void bars() {
    ::dialog_show(NPC_JORY, F("Is someone there? I'm Jory. The bars dropped behind me."));
    ::dialog_show(NPC_JORY, F("I think those nine plates open the cell, but I can't reach them "
                              "from in here."));
}

void freed() {
    ::dialog_show(NPC_JORY, F("The bars are up! I'm coming out."));
}

void thanks() {
    ::dialog_show(NPC_JORY, F("Thanks. I was starting to wonder if anyone would find me down "
                              "here."));
    ::dialog_show(NPC_ALDEN, F("I'm Alden. Nessa sent me. Are you all right?"));
    ::dialog_show(NPC_JORY, F("A bit stiff, that's all. I came down to map the hall, and I "
                              "didn't see the trap until it was too late."));
    ::dialog_show(NPC_JORY, F("You can have what's in the chest in the cell. After the stones, "
                              "the spiders, and that beam of light, I'm just glad you made it "
                              "this far."));
}

bool offer() {
    return ::dialog_ask(NPC_JORY, F("I'm quick on my feet and handy with a bow. Would you like "
                                    "some company?"));
}

void full() {
    ::dialog_show(NPC_JORY, F("You've already got a full party. You can find me at home if you "
                              "need me."));
}

void join() {
    ::dialog_show(NPC_JORY, F("Lead the way. I'll watch your back."));
}

void decline() {
    ::dialog_show(NPC_JORY, F("I'll head home to the village, then. Stop by anytime."));
}

void leaving() {
    ::dialog_show(NPC_JORY, F("I know the way out now. I'll see you back in the village."));
}

void home() {
    ::dialog_show(NPC_JORY, F("Good to see you, Alden. Where are you headed next?"));
}

} // namespace lost_explorer

namespace madness {

void treasure() {
    ::dialog_show(NPC_ALDEN, F("There's one gold piece and a crown. The crown's nailed to the "
                               "cushion."));
}

void aligned() {
    ::dialog_show(NPC_ALDEN, F("That one's looking at the throne."));
}

void opened() {
    ::dialog_show(NPC_ALDEN, F("All three statues are facing the throne. That opened the gate."));
}

void cleared() {
    ::dialog_show(NPC_ALDEN, F("The bars are up. What's that scratching downstairs?"));
}

void missing() {
    ::dialog_show(NPC_ALDEN, F("The cage marked \"DRAGONS\" is empty."));
}

void challenge() {
    ::dialog_show(NPC_HOODED_FIGURE, F("How did you get in here? I could have sworn I locked "
                                       "that door!"));
    ::dialog_show(NPC_ALDEN, F("It's over, Malrec. I'm here to stop you from summoning any more "
                               "monsters."));
    ::dialog_show(NPC_HOODED_FIGURE, F("You think you can stop me? I'm about to conquer the "
                                       "world!"));
    ::dialog_show(NPC_ALDEN, F("You haven't even conquered my village."));
    ::dialog_show(NPC_HOODED_FIGURE, F("That's it! Get him!"));
}

void again() {
    ::dialog_show(NPC_HOODED_FIGURE, F("I have an endless supply of monsters. If I can just find "
                                       "the right page..."));
    ::dialog_show(NPC_ALDEN, F("Put the book down, Malrec."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Ah. Here we are."));
}

void myself() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Fine! I'll do it myself!"));
    ::dialog_show(NPC_ALDEN, F("I'd better keep moving."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Try hitting me when I'm over HERE!"));
}

void underline() {
    ::dialog_show(NPC_HOODED_FIGURE, F("One last spell. I've been saving this one."));
    ::dialog_show(NPC_ALDEN, F("Malrec, what are you doing?"));
    ::dialog_show(NPC_HOODED_FIGURE, F("What I should have done the first time."));
}

void triumph() {
    ::dialog_show(NPC_HOODED_FIGURE, F("A DRAGON! I DID IT!"));
    ::dialog_show(NPC_HOODED_FIGURE, F("Now, my magnificent beast! Destroy my enemies!"));
}

void wrong_way() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Turn around. He's over there!"));
    ::dialog_show(NPC_HOODED_FIGURE, F("Oh, dear."));
}

void angry() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Oh, dear."));
    ::dialog_show(NPC_ALDEN, F("What is it?"));
    ::dialog_show(NPC_HOODED_FIGURE, F("I think you've made him angry."));
}

void pause() {
    ::dialog_show(NPC_ALDEN, F("He's turning the page. I've got a moment to catch my breath."));
}

void fallen() {
    ::dialog_show(NPC_ALDEN, F("Malrec? Put the book down."));
}

void victory() {
    ::dialog_show(NPC_ALDEN, F("Is it down?"));
    ::dialog_show(NPC_HOODED_FIGURE, F("My dragon. I finally got a dragon."));
    ::dialog_show(NPC_ALDEN, F("Stay there. I'm breaking the circle."));
}

void quiet() {
    ::dialog_show(NPC_ALDEN, F("The light's gone out."));
    ::dialog_show(NPC_HOODED_FIGURE, F("What have you done?"));
    ::dialog_show(NPC_ALDEN, F("It's over, Malrec."));
}

SENTENCE sentence() {
    ::dialog_show(NPC_ALDEN, F("The book goes back to the abbey. The brothers can mend the seals."));
    ::dialog_show(NPC_HOODED_FIGURE, F("And what becomes of the greatest sorcerer who ever lived?"));
    ::dialog_show(NPC_ALDEN, F("Where should I send Malrec?"));
    static constexpr char PROGMEM ABBEY_LABEL[] = "Abbey chores";
    static constexpr char PROGMEM KEEP_LABEL[] = "Stonehaven cell";
    static constexpr char const PROGMEM* const PROGMEM OPTIONS[] = {
        ABBEY_LABEL, KEEP_LABEL};
    return (SENTENCE)::dialog_options_ex(NPC_ALDEN, OPTIONS, 2, false);
}

void abbey() {
    ::dialog_show(NPC_ALDEN, F("You're going back to the abbey. Brother Gilbert will put you to "
                               "work."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Gilbert? I had rather hoped he'd forgotten about the "
                                       "frogs."));
}

void prison() {
    ::dialog_show(NPC_ALDEN, F("You're going to Stonehaven. They'll keep you in a cell beneath "
                               "the Keep."));
    ::dialog_show(NPC_HOODED_FIGURE, F("I shall write a letter of complaint."));
}

void chores() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Brother Gilbert has given me a broom."));
    ::dialog_show(NPC_ALDEN, F("How's it going?"));
    ::dialog_show(NPC_HOODED_FIGURE, F("I've conquered the dining room. By nightfall the stairs "
                                       "will be mine."));
}

void complaint() {
    ::dialog_show(NPC_HOODED_FIGURE, F("The damp! The draft! The soup!"));
    ::dialog_show(NPC_ALDEN, F("Still writing that letter?"));
    ::dialog_show(NPC_HOODED_FIGURE, F("This is the table of contents."));
}

void pie() {
    ::dialog_show(NPC_ELIZA, F("Alden! I've been looking for you everywhere!"));
    ::dialog_show(NPC_ALDEN, F("How big is it this time?"));
    ::dialog_show(NPC_ELIZA, F("About this big. I made you a pie."));
}

void after() {
    ::dialog_show(NPC_ELIZA, F("You can have another slice if you promise to sit down to eat it "
                               "this time."));
}

void wings() {
    ::dialog_show(NPC_MATTHIAS, F("I drew the wings."));
    ::dialog_show(NPC_ALDEN, F("You did?"));
    ::dialog_show(NPC_MATTHIAS, F("He could never get them quite right."));
}

} // namespace madness

namespace missing_watchman {

void send() {
    ::dialog_show(NPC_BRAM, F("Garrick should've been back by now. I sent him to the old "
                              "watchtower beyond the river to look into those sightings."));
    ::dialog_show(NPC_BRAM, F("I need someone who can handle those creatures. Will you go and "
                              "find him? I'll open the bridge for you."));
    ::dialog_show(NPC_ALDEN, F("I'll bring him back."));
}

void bridge_open() {
    ::dialog_show(NPC_BRAM, F("The tower's a short way down the south road. If you've found any "
                              "old armor or weapons, put them on before you go."));
}

void waiting() {
    ::dialog_show(NPC_BRAM, F("The old watchtower is a short way down the south road. That's "
                              "where I sent Garrick."));
}

void found() {
    ::dialog_show(NPC_GARRICK, F("Who's there? Did Bram send you?"));
    ::dialog_show(NPC_ALDEN, F("He did. I'm Alden. What happened to your leg?"));
    ::dialog_show(NPC_GARRICK, F("One of those creatures clawed me. I've tried to get out a few "
                                 "times, but I can barely walk."));
    ::dialog_show(NPC_ALDEN, F("What kind of creatures are they?"));
    ::dialog_show(NPC_GARRICK, F("A giant bat and a walking skeleton. I've been on watch for "
                                 "years, and I've never seen anything like them."));
    ::dialog_show(NPC_ALDEN, F("Rest your leg. I'll make sure it's safe before we go anywhere."));
}

void found_clear() {
    ::dialog_show(NPC_GARRICK, F("Was that you fighting outside?"));
    ::dialog_show(NPC_ALDEN, F("Yes. Bram sent me to find you. I'm Alden. Are you hurt?"));
    ::dialog_show(NPC_GARRICK, F("One of them clawed my leg. I couldn't get past them on my own. "
                                 "Thanks for coming, Alden."));
}

void still_there() {
    ::dialog_show(NPC_GARRICK, F("The bat and the skeleton are still out there. You can use my "
                                 "cot if you need to rest before you go."));
}

void cleared() {
    ::dialog_show(NPC_ALDEN, F("That's the last of them. The skeleton was holding Garrick's "
                               "spear. I'll take it in to him."));
    ::dialog_show(NPC_NONE, F("You got Garrick's spear!"));
}

void cleared_unmet() {
    ::dialog_show(NPC_ALDEN, F("Those creatures were circling the tower, and the skeleton was "
                               "holding a spear. I'd better check if anyone's inside."));
    ::dialog_show(NPC_NONE, F("You picked up the spear."));
}

void lead() {
    ::dialog_show(NPC_GARRICK, F("There's something I want to show you before we go back."));
    ::dialog_show(NPC_GARRICK, F("I saw those creatures appear out of thin air at a ruin east of "
                                 "here. Come with me."));
}

void walking() {
    ::dialog_show(NPC_GARRICK, F("The ruin isn't far. Stay close."));
}

void flash() {
    ::dialog_show(NPC_GARRICK, F("This is where I saw them. There was a flash of light, and "
                                 "then..."));
}

void slime() {
    ::dialog_show(NPC_GARRICK, F("There! Just like that."));
}

void ruins() {
    ::dialog_show(NPC_ALDEN, F("Look at the ground. That's the same kind of mark I saw by the "
                               "old mine!"));
    ::dialog_show(NPC_GARRICK, F("I've seen stones like these all over the countryside. If this "
                                 "can happen here, it can happen elsewhere. We need to tell Bram."));
}

void at_bridge() {
    ::dialog_show(NPC_GARRICK, F("Go ahead and tell Bram what happened at the ruin. I'll be here "
                                 "if he has questions."));
}

void report() {
    ::dialog_show(NPC_BRAM, F("Garrick says a creature appeared right in front of you. There "
                              "must be some kind of magic at work."));
    ::dialog_show(NPC_GARRICK, F("There are ruins like that all over the countryside. Someone in "
                                 "Stonehaven might know what they were built for."));
    ::dialog_show(NPC_BRAM, F("We'll look into it. For now, take this, Alden. I'm glad you both "
                              "got back safely."));
}

void report_leave() {
    ::dialog_show(NPC_GARRICK, F("I'm going home to get this leg looked at. Come by if you'd "
                                 "like some company."));
    ::dialog_show(NPC_GARRICK, F("I left the key in my locker at the tower. Take the Brass "
                                 "Knuckle inside if you can use it."));
}

void home() {
    ::dialog_show(NPC_GARRICK, F("My leg's healing well, and I'm ready to get out of the house."));
    ::dialog_show(NPC_GARRICK, F("I'm still thinking about those old ruins. If anyone knows what "
                                 "they are, I'd try Stonehaven, southeast along the south road."));
}

void carried_home() {
    ::dialog_show(NPC_GARRICK, F("Those tracks at the camp are mine. A little lad fell asleep on "
                                 "my shoulder as I carried him home."));
    ::dialog_show(NPC_GARRICK, F("He woke up just long enough to ask if his horse could stay and "
                                 "keep watch."));
}

bool offer() {
    return ::dialog_ask(NPC_GARRICK, F("Would you like me to come with you?"));
}

void join() {
    ::dialog_show(NPC_GARRICK, F("Good. I'll get my things."));
}

void decline() {
    ::dialog_show(NPC_GARRICK, F("All right. I'll be home if you need me."));
}

void farewell() {
    ::dialog_show(NPC_BRAM, F("I'll watch over the village. If you learn anything about those "
                              "marks, come and tell me."));
}

void rest() {
    ::dialog_show(NPC_ALDEN, F("I'll rest a bit on Garrick's cot."));
}

void rested() {
    ::dialog_show(NPC_ALDEN, F("I feel better now."));
}

void spear_request() {
    ::dialog_show(NPC_GARRICK, F("The skeleton has my spear, too. If you beat them, would you "
                                 "bring it back? I could lean on it."));
}

void retrieved() {
    ::dialog_show(NPC_ALDEN, F("I think this is yours. The skeleton had it."));
}

void returned_spear() {
    ::dialog_show(NPC_GARRICK, F("That's my spear! Thank you. Give me a moment to get my feet "
                                 "under me."));
}

} // namespace missing_watchman

namespace moon_hunt {

bool ask() {
    ::dialog_show(NPC_ISOLDE, F("There's a hunting horn out on the south road. I heard someone "
                                "shouting, too. It sounded like a trader."));
    return ::dialog_ask(NPC_ISOLDE, F("There are torn pennants leading to a wagon. Will you "
                                      "follow them and see if he needs help?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll see what happened."));
    ::dialog_show(NPC_ISOLDE, F("The pennants start at the fork south of the bridge. Follow them "
                                "south."));
}

void decline() {
    ::dialog_show(NPC_ISOLDE, F("I'll let Corwin know. Someone else at the inn may be heading "
                                "that way."));
}

void waiting() {
    ::dialog_show(NPC_ISOLDE, F("Start at the fork south of the bridge and follow the torn "
                                "pennants down the road."));
}

void shout() {
    ::dialog_show(NPC_DUNN, F("Help! Over here! Wolves!"));
}

bool pinned() {
    ::dialog_show(NPC_DUNN, F("Help! Those wolves have had me pinned here since noon!"));
    ::dialog_show(NPC_DUNN, F("I offered them six sausages to leave. They didn't even haggle."));
    return ::dialog_ask(NPC_DUNN, F("Will you drive them off?"));
}

void drive() {
    ::dialog_show(NPC_ALDEN, F("Stay back. I'll drive them off."));
}

void not_yet() {
    ::dialog_show(NPC_DUNN, F("Take your time. Clearly, I'm not going anywhere."));
}

void thanks() {
    ::dialog_show(NPC_DUNN, F("Thank you for stopping! Another hour and I'd have had to offer "
                              "them the good sausages."));
    ::dialog_show(NPC_DUNN, F("Here's ten gold. I'll send one of my carriers ahead to the "
                              "village inn so they know I'm all right."));
    ::dialog_show(NPC_DUNN, F("If you're ever in Stonehaven, come by my carriers' hall and give "
                              "them my name."));
}

void knife() {
    ::dialog_show(NPC_ISOLDE, F("Dunn's carrier told me what happened. I'm glad you made it "
                                "back. Take this Pathfinder's Knife. I keep it handy when I'm on "
                                "the road."));
}

void knife_again() {
    ::dialog_show(NPC_ISOLDE, F("It's been quiet out on the south road since you helped Dunn."));
}

void shawl() {
    ::dialog_show(NPC_ISOLDE, F("I heard Garrick made it home. I'm glad to hear it. Take this "
                                "spare blanket with you. It'll keep the cold out."));
}

void ribbon() {
    ::dialog_show(NPC_FENN, F("That was my cousin Dunn's wagon you saved. I should've known it "
                              "was him when I heard about the horn."));
    ::dialog_show(NPC_FENN, F("Here. We give these ribbons to people who make it home after a "
                              "close call. I think you should have this one."));
}

void ribbon_again() {
    ::dialog_show(NPC_FENN, F("Dunn says he'll buy you a drink when he sees you again. I'll "
                              "remind him if he forgets."));
}

void hall() {
    ::dialog_show(NPC_DUNN, F("Welcome to the carriers' hall. Tell me where you want a parcel "
                              "sent, and I'll tell you what it'll cost."));
}

void totem() {
    ::dialog_show(NPC_DUNN, F("I almost forgot. We give one of these to anyone who sees a wagon "
                              "safely home. This one's been on more roads than I have."));
}

bool boots() {
    return ::dialog_ask(NPC_DUNN, F("I've got a pair of road boots for 48 G, which is nearly "
                                    "what I paid. Interested?"));
}

void boots_sold() {
    ::dialog_show(NPC_DUNN, F("There you are. They'll hold up well on a long walk."));
}

void boots_short() {
    ::dialog_show(NPC_DUNN, F("I need 48 G for them. I'm barely making anything at that price."));
}

void boots_declined() {
    ::dialog_show(NPC_DUNN, F("I'll keep them on the shelf."));
}

void hall_again() {
    ::dialog_show(NPC_DUNN, F("Good to see you again. Have you got something that needs carrying?"));
}

bool recruit_offer() {
    return ::dialog_ask(NPC_ISOLDE, F("With Dunn safe and Garrick home, I'd like to get back on "
                                      "the road. I know how to spot a good way out if we get "
                                      "into trouble. Want me to come along?"));
}

void recruit_full() {
    ::dialog_show(NPC_ISOLDE, F("Looks like all your places are taken. If one opens, I'm in the "
                                "first room at the west end of the inn hall."));
}

void recruit_join() {
    ::dialog_show(NPC_ISOLDE, F("Good. I've had my bag packed all morning."));
}

void recruit_decline() {
    ::dialog_show(NPC_ISOLDE, F("I'll stay in the first room at the west end of the hall for now."));
}

void fenn_travels() {
    ::dialog_show(NPC_FENN, F("I'm glad Isolde went with you. She only meant to stay one night, "
                              "and she was getting restless."));
}

void unmarked_stop() {
    ::dialog_show(NPC_ISOLDE, F("Dunn, there's a peg on your route board with no name. Where "
                                "does that one go?"));
    ::dialog_show(NPC_DUNN, F("That's the unmarked stop. It's where the wagon goes when a "
                              "customer wants a refund."));
    ::dialog_show(NPC_ISOLDE, F("I'll remember to ask about that before I send anything."));
}

} // namespace moon_hunt

namespace opening {

void hour() {
    ::dialog_show(NPC_HOODED_FIGURE, F("At last! After years of study, the secrets of summoning "
                                       "are mine!"));
}

void boast() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Soon, the whole world shall bow before the great and "
                                       "terrible Malrec!"));
}

void come_forth() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Come forth, my fearsome servants!"));
}

void dragon() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Excellent! Excellent!"));
    ::dialog_show(NPC_HOODED_FIGURE, F("And now... a dragon!"));
}

void rat() {
    ::dialog_show(NPC_HOODED_FIGURE, F("..."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Well, it's a start."));
}

} // namespace opening

namespace practice {

void dragon_tonight() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Tonight, I summon a DRAGON! I can feel it!"));
}

void dragon_week() {
    ::dialog_show(NPC_HOODED_FIGURE, F("I've been practicing all week. Come forth, dragon!"));
}

void dragon_chalk() {
    ::dialog_show(NPC_HOODED_FIGURE, F("New chalk, new candles, new dragon!"));
}

void dragon_page() {
    ::dialog_show(NPC_HOODED_FIGURE, F("This time I read the whole page first. DRAGON!"));
}

void dragon_stand_back() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Stand back, world! The great Malrec summons a dragon!"));
}

void dragon_charm() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Thirtieth time's the charm. DRAGON, ARISE!"));
}

void crate() {
    ::dialog_show(NPC_HOODED_FIGURE, F("A crate? My dragon must be packed inside!"));
}

void crate_rat() {
    ::dialog_show(NPC_HOODED_FIGURE, F("It's a rat. Somebody has mailed me a rat."));
}

void slime() {
    ::dialog_show(NPC_HOODED_FIGURE, F("A dragon egg! No... that's a slime."));
}

void slimes() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Stop multiplying! Stop it this instant!"));
}

void boulder() {
    ::dialog_show(NPC_HOODED_FIGURE, F("A dragon egg! Hatch, my beauty! HATCH!"));
}

void boulder_rolls() {
    ::dialog_show(NPC_HOODED_FIGURE, F("It's a rock. A rock with a grudge."));
}

void bell() {
    ::dialog_show(NPC_HOODED_FIGURE, F("A bell? I did not ask for a bell!"));
}

void bell_louder() {
    ::dialog_show(NPC_HOODED_FIGURE, F("MAKE IT STOP! I CAN'T HEAR MYSELF GLOAT!"));
}

void skeletons() {
    ::dialog_show(NPC_HOODED_FIGURE, F("No dragon, but an army of the dead will do. Obey me!"));
}

void skeletons_leave() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Hello? Where are you all going? I'm your master!"));
}

void wolf() {
    ::dialog_show(NPC_HOODED_FIGURE, F("That is not a dragon. Why is it looking at me like that?"));
}

void wolf_sit() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Sit! SIT! Bad dog!"));
}

void lightning() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Ow. Ow. Ow. Why is it always me?"));
}

void bat() {
    ::dialog_show(NPC_HOODED_FIGURE, F("A dragon! A very... small... furry dragon."));
}

void bat_leaves() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Come back when you're bigger!"));
}

void leftover_magic() {
    ::dialog_show(NPC_HOODED_FIGURE, F("No matter. The leftover magic will find somewhere to go."));
}

void leftover_landed() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Some of that spell must have landed somewhere..."));
}

void leftover_countryside() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Ah, well. Let the countryside deal with the leftovers."));
}

void leftover_quantity() {
    ::dialog_show(NPC_HOODED_FIGURE, F("If I can't have quality, I'll have quantity!"));
}

} // namespace practice

namespace reader_of_marks {

void start() {
    ::dialog_show(NPC_BRAM, F("Ask around in Stonehaven. It's southeast of here, at the end of "
                              "the south road. Someone there may know what those marks mean."));
}

void odile() {
    ::dialog_show(NPC_ALDEN, F("I've seen rings burned into the ground. There's a point inside "
                               "each one."));
    ::dialog_show(NPC_ODILE, F("That's an old ward. My grandfather used to take me to see one."));
    ::dialog_show(NPC_ALDEN, F("Did it look like the ones I've found?"));
    ::dialog_show(NPC_ODILE, F("Nearly. The ring on his was whole."));
    ::dialog_show(NPC_ODILE, F("Ask Edda at the Archive on Stonehaven's east bank. She's got the "
                               "Register of Wards."));
}

void joss() {
    ::dialog_show(NPC_JOSS, F("There's a burned ring on the east road, and my horses won't go "
                              "near it. If you want to know what it is, ask Edda. I take books "
                              "to her at the Archive across the river."));
}

void hesper() {
    ::dialog_show(NPC_HESPER, F("Edda might know about the burns. Cross the river and look for "
                                "the Archive sign."));
}

void lowen() {
    ::dialog_show(NPC_LOWEN, F("My sheep turned back from that burned ring in the east meadow. I "
                               "told Edda, at the Archive east of the river. She has a book with "
                               "drawings of rings like it."));
}

void pell() {
    ::dialog_show(NPC_PELL, F("I carry letters from Odile at the village inn to the Archive. She "
                              "studies old writing. You could ask her about the marks."));
}

void dara() {
    ::dialog_show(NPC_DARA, F("There's a notice about the burns on the council table at Town "
                              "Hall. It says to speak to Edda at the Archive across the river."));
}

void corin() {
    ::dialog_show(NPC_CORIN, F("I've seen a drawing like that in the Archive. Ask Edda just over "
                               "the east bridge. She'll know which book it was."));
}

} // namespace reader_of_marks

namespace rubbings {

void greeting() {
    ::dialog_show(NPC_EDDA, F("Welcome to the Archive. Can I help you find something?"));
    ::dialog_show(NPC_ALDEN, F("I'm trying to find out what the burned marks mean. There are "
                               "rings around a pointed shape, and I think they might have "
                               "something to do with the creatures people have been seeing."));
}

bool offer() {
    ::dialog_show(NPC_EDDA, F("The Register of Wards has drawings that sound like what you've "
                              "seen. There are several kinds, so I'll need to see how each one "
                              "is drawn."));
    ::dialog_show(NPC_EDDA, F("Look for the point inside the ring. If anything's in the way, "
                              "have a look around before you lay the paper down."));
    ::dialog_show(NPC_EDDA, F("Use A to examine what you find. When the lines are clear, stand "
                              "on the mark to make a copy."));
    return ::dialog_ask(NPC_EDDA, F("If you bring me copies of all four marks, I can compare "
                                    "them with the drawings. Will you do that?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll bring you the copies."));
    ::dialog_show(NPC_EDDA, F("Start wherever you like. There's a mark in the ruin by the "
                              "watchtower, one by the great oak in the southern lowlands, and "
                              "one on the terrace above the quarry's river."));
    ::dialog_show(NPC_EDDA, F("The last is in the meadow east of the road, north of town. Be "
                              "careful near the marks. There may still be creatures about."));
}

void decline() {
    ::dialog_show(NPC_EDDA, F("All right. I'll keep the paper and charcoal here if you decide to "
                              "go."));
}

void waiting() {
    ::dialog_show(NPC_EDDA, F("Look for the four marks in the ruin by the watchtower, by the "
                              "great oak in the southern lowlands, on the quarry's terrace, and "
                              "in the meadow north of town."));
}

void reading() {
    ::dialog_show(NPC_ALDEN, F("I've brought all four. Look where the rings break."));
    ::dialog_show(NPC_EDDA, F("Let me put the register beside them. Here's the same point, with "
                              "the ring still whole."));
    ::dialog_show(NPC_EDDA, F("These seals keep monsters out of our world. Someone opened all "
                              "four in exactly the same place."));
    ::dialog_show(NPC_ALDEN, F("Can you tell who did it?"));
    ::dialog_show(NPC_EDDA, F("I know where they learned that turn of the pen. Take these to "
                              "Brother Anselm in the abbey library."));
}

void farewell() {
    ::dialog_show(NPC_EDDA, F("Take the copies to Anselm in the abbey library. I'd like to hear "
                              "what he makes of them."));
}

void rub_east() {
    ::dialog_show(NPC_ALDEN, F("The soil's pushed up from underneath. Something was trying to "
                               "get out."));
}

void rub_oak() {
    ::dialog_show(NPC_ALDEN, F("There's a clean cut right across the groove. A root didn't do "
                               "that."));
}

void rub_quarry() {
    ::dialog_show(NPC_ALDEN, F("Just to the right of the point. That's where the other line "
                               "breaks, too."));
}

void rub_ruins() {
    ::dialog_show(NPC_ALDEN, F("The groove under the burn is worn smooth. Someone carved this "
                               "ring a long time ago."));
}

void rubbed_all() {
    ::dialog_show(NPC_ALDEN, F("Wait a minute."));
    ::dialog_show(NPC_ALDEN, F("That's where the line breaks on the others, too."));
}

void anselm_reads() {
    ::dialog_show(NPC_ALDEN, F("Brother Anselm, Edda at the Stonehaven Archive sent me. She "
                               "thought you might recognize the writing on these copies."));
    ::dialog_show(NPC_ANSELM, F("Edda? I haven't heard from her in years. Let me see what you've "
                                "brought."));
    ::dialog_show(NPC_ANSELM, F("See how the line turns here without lifting off the paper? We "
                                "teach our young monks to turn the pen that way when they finish "
                                "a border."));
    ::dialog_show(NPC_ANSELM, F("Whoever broke these seals must have studied here."));
}

void anselm_asks() {
    ::dialog_show(NPC_ALDEN, F("Do you have someone in mind?"));
    ::dialog_show(NPC_ANSELM, F("I do. Father Oswin should see these first."));
    ::dialog_show(NPC_ANSELM, F("Before we go, take this. You've come a long way to bring us "
                                "these copies."));
}

void anselm_thanks() {
    ::dialog_show(NPC_ANSELM, F("I'm glad Edda sent you to us."));
}

void copies_taken() {
    ::dialog_show(NPC_ANSELM, F("Come with me. We should show these to Father Oswin."));
    ::dialog_show(NPC_ALDEN, F("Where can we find him?"));
    ::dialog_show(NPC_ANSELM, F("At the church door. It's just across the court."));
}

void copies_arrive() {
    ::dialog_show(NPC_ANSELM, F("Father Oswin, could you look at these copies?"));
    ::dialog_show(NPC_OSWIN, F("Of course. Where did they come from?"));
}

void copies_read() {
    ::dialog_show(NPC_ANSELM, F("Malrec."));
}

void copies_charge() {
    ::dialog_show(NPC_OSWIN, F("I was afraid we'd hear from him again."));
}

void anselm_after() {
    ::dialog_show(NPC_ANSELM, F("Malrec was one of my pupils. Talk to Father Oswin at the church "
                                "door. He'll tell you what happened."));
}

void stone_hint() {
    ::dialog_show(NPC_ALDEN, F("The stone's covering part of the ring. There's room to push it "
                               "north."));
}

void stone_direction() {
    ::dialog_show(NPC_ALDEN, F("I'll have to get below it and push up."));
}

void root_hint() {
    ::dialog_show(NPC_ALDEN, F("The line runs under a root. I can see the other end by the trunk."));
}

TRACE trace() {
    ::dialog_show(NPC_ALDEN, F("There's an older groove here. Trace it on the corner of the "
                               "paper?"));
    static constexpr char PROGMEM TRACE_LABEL[] = "Trace the groove";
    static constexpr char PROGMEM LEAVE_LABEL[] = "Leave it";
    static constexpr char const PROGMEM* const PROGMEM OPTIONS[] = {
        TRACE_LABEL, LEAVE_LABEL};
    return (TRACE)::dialog_options_ex(NPC_ALDEN, OPTIONS, 2, true);
}

void trace_result() {
    ::dialog_show(NPC_ALDEN, F("The curve fits. I can line this up with the burn now."));
}

void root_ready() {
    ::dialog_show(NPC_ALDEN, F("I've got the curve. I'll lay the paper on the mark."));
}

void wet() {
    ::dialog_show(NPC_ALDEN, F("The water's washing the charcoal off. It's dripping from that "
                               "cart above the mark."));
}

BRAKE brake() {
    ::dialog_show(NPC_ALDEN, F("The chute's caught on the brake wheel. Turn it?"));
    static constexpr char PROGMEM TURN_LABEL[] = "Turn the wheel";
    static constexpr char PROGMEM LEAVE_LABEL[] = "Leave it";
    static constexpr char const PROGMEM* const PROGMEM OPTIONS[] = {
        TURN_LABEL, LEAVE_LABEL};
    return (BRAKE)::dialog_options_ex(NPC_ALDEN, OPTIONS, 2, true);
}

void diverted() {
    ::dialog_show(NPC_ALDEN, F("There. It's running down the other side of the track."));
}

void water_aside() {
    ::dialog_show(NPC_ALDEN, F("The paper should stay dry now."));
}

void rub_quarry_first() {
    ::dialog_show(NPC_ALDEN, F("The ring breaks just to the right of the point. I'd better get "
                               "that part clearly."));
}

void meadow_hint() {
    ::dialog_show(NPC_ALDEN, F("Three burns. Which one's got the cut around the point?"));
    ::dialog_show(NPC_NONE, F("Face into a ring and press A to examine it."));
}

void ash_west() {
    ::dialog_show(NPC_ALDEN, F("The grass is black. Under the ash there's just soft earth."));
}

void ash_east() {
    ::dialog_show(NPC_ALDEN, F("There's stone under this one. I can wipe the whole ring away "
                               "with my thumb."));
}

void ash_real() {
    ::dialog_show(NPC_ALDEN, F("The turf's turned up around the edge. I can feel a groove under "
                               "the point."));
}

CHOOSE_RING choose_ring() {
    ::dialog_show(NPC_ALDEN, F("Try a rubbing here?"));
    static constexpr char PROGMEM COPY_LABEL[] = "Make a copy";
    static constexpr char PROGMEM LEAVE_LABEL[] = "Look around";
    static constexpr char const PROGMEM* const PROGMEM OPTIONS[] = {
        COPY_LABEL, LEAVE_LABEL};
    return (CHOOSE_RING)::dialog_options_ex(NPC_ALDEN, OPTIONS, 2, true);
}

void ash_only() {
    ::dialog_show(NPC_ALDEN, F("All I've got is a smear of ash."));
}

void no_groove() {
    ::dialog_show(NPC_ALDEN, F("The charcoal hasn't picked up a single line."));
}

} // namespace rubbings

namespace serpent_ford {

bool ask() {
    ::dialog_show(NPC_HAMLIN, F("Shh! Don't move. Something enormous is nibbling."));
    return ::dialog_ask(NPC_HAMLIN, F("Hold the net while I reel it in?"));
}

void decline() {
    ::dialog_show(NPC_HAMLIN, F("Suit yourself. Don't come crying to me when you miss it."));
}

void bite() {
    ::dialog_show(NPC_HAMLIN, F("Steady... steady... wait for it..."));
}

void strike() {
    ::dialog_show(NPC_HAMLIN, F("NOW! Oh, that's heavy. Hold on. Hold ON!"));
}

void gone() {
    ::dialog_show(NPC_HAMLIN, F("MY ROD! It took my lucky rod!"));
    ::dialog_show(NPC_HAMLIN, F("Did you see the size of that thing? Longer than my arm!"));
    ::dialog_show(NPC_HAMLIN, F("It went upstream, under the bridge. I've only got the one pair "
                                "of dry boots."));
    ::dialog_show(NPC_HAMLIN, F("Get my rod back, will you?"));
}

void waiting() {
    ::dialog_show(NPC_HAMLIN, F("Any sign of my rod? That monster took it under the bridge."));
}

void waiting_float() {
    ::dialog_show(NPC_ALDEN, F("I found your float. The line's snapped clean off."));
    ::dialog_show(NPC_HAMLIN, F("Snapped! Then that monster is longer than the bridge."));
}

void waiting_located() {
    ::dialog_show(NPC_ALDEN, F("Piers says your rod's jammed in the stones across the river."));
    ::dialog_show(NPC_HAMLIN, F("Jammed! That monster must be longer than the river. Mind your "
                                "fingers."));
}

void float_found() {
    ::dialog_show(NPC_ALDEN, F("That's Hamlin's float, bitten clean off. The line trails "
                               "upstream."));
    ::dialog_show(NPC_ALDEN, F("Piers's bench is up that way. Maybe the ferryman saw something."));
}

void idle() {
    ::dialog_show(NPC_PIERS, F("Slow day on the river. I've counted the same duck twice."));
}

void asked() {
    ::dialog_show(NPC_ALDEN, F("Did a fishing rod come past here? Going upstream by itself?"));
    ::dialog_show(NPC_PIERS, F("Oh, I saw that. Never seen a rod in such a hurry."));
}

void shot() {
    ::dialog_show(NPC_PIERS, F("Shot under the bridge, cut across, and stuck fast in those "
                               "stones."));
}

void tugging() {
    ::dialog_show(NPC_PIERS, F("Look, it's still tugging. Whatever's on the other end hasn't let "
                               "go."));
}

void directions() {
    ::dialog_show(NPC_PIERS, F("Go round by the bridge and out along the stones. Watch your feet."));
}

void located() {
    ::dialog_show(NPC_PIERS, F("Over the bridge, then out along the stones. I don't chase "
                               "anything that steals tackle."));
}

bool pull() {
    return ::dialog_ask(NPC_NONE, F("Pull Hamlin's rod free?"));
}

void pull_declined() {
    ::dialog_show(NPC_ALDEN, F("Better not snap it. I'll get a good footing first."));
}

void heave() {
    ::dialog_show(NPC_PIERS, F("That's it! Heave! And mind your feet!"));
}

void surfaced() {
    ::dialog_show(NPC_ALDEN, F("That is definitely not a fish."));
}

void landed() {
    ::dialog_show(NPC_PIERS, F("Saw you pull that rod free. Take it back before Hamlin's monster "
                               "grows into a whale."));
}

void report() {
    ::dialog_show(NPC_HAMLIN, F("My lucky rod! Oh, you beauty."));
    ::dialog_show(NPC_HAMLIN, F("So what had hold of it? Something enormous, I bet."));
    ::dialog_show(NPC_ALDEN, F("A snake and a slime."));
    ::dialog_show(NPC_HAMLIN, F("Those little things? No, no. Those must have been its babies."));
}

void bead() {
    ::dialog_show(NPC_HAMLIN, F("Here, take my lucky bead. It came off the ferry rope, and it "
                                "did me no good today."));
}

void thanks() {
    ::dialog_show(NPC_HAMLIN, F("That monster was longer than the river. Ask anyone. Well, don't "
                                "ask Piers."));
}

void bench() {
    ::dialog_show(NPC_PIERS, F("Hamlin says his monster was longer than the river. I didn't "
                               "argue."));
}

} // namespace serpent_ford

namespace shop {

void welcome() {
    ::dialog_show(NPC_MAREN, F("Welcome in! I've got potions, elixirs, and a few other things. "
                               "Have a look."));
}

bool bandages() {
    return ::dialog_ask(NPC_MAREN, F("Eliza says the rat is gone. I owe you a favor. I rolled "
                                     "these soft bandages myself, and they're yours for 18 G. "
                                     "Will you take them?"));
}

void bandages_sold() {
    ::dialog_show(NPC_MAREN, F("There you are. Wrap them well, and drink your potions."));
}

void bandages_short() {
    ::dialog_show(NPC_MAREN, F("You're short, dear. Come back with 18 G."));
}

} // namespace shop

namespace shorter_road {

void pell() {
    ::dialog_show(NPC_PELL, F("The council agreed to pay for my sister's bridge after I took one "
                              "of them on my rounds. By the time we got back, he was asking when "
                              "we could start."));
}

bool offer_job() {
    ::dialog_show(NPC_TAMSIN, F("Are you heading for the village? That road on the far bank "
                                "leads straight there."));
    ::dialog_show(NPC_ALDEN, F("I could use a quicker way home. How far along is the bridge?"));
    return ::dialog_ask(NPC_TAMSIN, F("The crew's ready, and we've got the timber. If you give "
                                      "us a hand, we can get you across by supper. What do you "
                                      "say?"));
}

bool bell() {
    ::dialog_show(NPC_TAMSIN, F("I heard the bell. Do you need to get across?"));
    ::dialog_show(NPC_ALDEN, F("I thought I'd see how the bridge was coming along."));
    return ::dialog_ask(NPC_TAMSIN, F("We've got the timber ready on the other side. Want to "
                                      "help? I'll row you to the yard."));
}

void decline() {
    ::dialog_show(NPC_TAMSIN, F("All right. I'll keep the boat here in case you need it."));
}

void bugs() {
    ::dialog_show(NPC_TAMSIN, F("First we need to get those beetles off the timber stack just "
                                "east of here."));
    ::dialog_show(NPC_TAMSIN, F("Then push the logs toward each other until their ends are on "
                                "the white marks. The lever just west of the logs rolls them "
                                "back if you need to try again."));
}

void early() {
    ::dialog_show(NPC_TAMSIN, F("Thanks for clearing the beetles. We can get to the timber now."));
}

void instructions() {
    ::dialog_show(NPC_TAMSIN, F("Push the top log south and the bottom one north until both ends "
                                "line up with the white marks. The lever by the sign resets both "
                                "logs."));
}

void wrong() {
    ::dialog_show(NPC_TAMSIN, F("Try the other side. Push it toward the middle."));
}

void first() {
    ::dialog_show(NPC_TAMSIN, F("That one's lined up. Now do the other one."));
}

void second() {
    ::dialog_show(NPC_TAMSIN, F("Both runners are ready. Meet me down at the landing and I'll "
                                "get the boat."));
}

bool ride() {
    return ::dialog_ask(NPC_TAMSIN, F("Ready to take the line across?"));
}

void punt() {
    ::dialog_show(NPC_TAMSIN, F("Hang on to this end. I'll row you over, then come back to the "
                                "crew."));
    ::dialog_show(NPC_TAMSIN, F("Loop it around the stone post and turn the windlass. Keep "
                                "pulling till you hear me yell."));
    ::dialog_show(NPC_ALDEN, F("What if something goes wrong?"));
    ::dialog_show(NPC_TAMSIN, F("I'll yell louder."));
}

bool return_west() {
    return ::dialog_ask(NPC_TAMSIN, F("Need a ride back to the village bank?"));
}

bool return_east() {
    return ::dialog_ask(NPC_TAMSIN, F("Back to the work yard?"));
}

void wait() {
    ::dialog_show(NPC_TAMSIN, F("All right. Give me a shout when you're ready."));
}

void last() {
    ::dialog_show(NPC_TAMSIN, F("HOLD IT!"));
    ::dialog_show(NPC_ALDEN, F("Is it lined up?"));
    ::dialog_show(NPC_TAMSIN, F("Yes. Pin it there!"));
}

void inspect() {
    ::dialog_show(NPC_PELL, F("Is it safe?"));
    ::dialog_show(NPC_TAMSIN, F("I've just walked across it."));
}

bool recruit() {
    ::dialog_show(NPC_TAMSIN, F("My brother's taking this road alone tomorrow. I've seen tracks "
                                "along his route, and I'd like to find out what's leaving them."));
    ::dialog_show(NPC_ALDEN, F("Can you handle yourself if we run into one of those creatures?"));
    ::dialog_show(NPC_TAMSIN, F("I've spent years keeping my feet on wet decks. I can handle a "
                                "boat hook, too."));
    return ::dialog_ask(NPC_TAMSIN, F("Room for a boatwright?"));
}

bool again() {
    return ::dialog_ask(NPC_TAMSIN, F("The boat's tied up. Shall we go?"));
}

void full() {
    ::dialog_show(NPC_TAMSIN, F("You've got a full party. Look for me outside the boatwright's "
                                "in Stonehaven when you've got room."));
}

void stay() {
    ::dialog_show(NPC_TAMSIN, F("I'll be outside the boatwright's in Stonehaven if you need me."));
}

void join() {
    ::dialog_show(NPC_TAMSIN, F("I'll bring the hook."));
}

void postbag() {
    ::dialog_show(NPC_PELL, F("You're rather lighter than my postbag."));
    ::dialog_show(NPC_TAMSIN, F("Come on, then. I'll take one end."));
}

} // namespace shorter_road

namespace stolen_hour {

void frozen_entry() {
    ::dialog_show(NPC_HESPER, F("Thi--"));
    ::dialog_show(NPC_ALDEN, F("Hesper? How's that loaf staying up there?"));
}

void imp_runs() {
    ::dialog_show(NPC_ALDEN, F("Hey! Come back with that hourglass!"));
    ::dialog_show(NPC_ALDEN, F("It ran toward Corin's clock shop, southeast of here. I'll check "
                               "his workbench for more of those floury prints."));
}

void fight_cousin() {
    ::dialog_show(NPC_ALDEN, F("There's the hourglass on the bench! And now there are two of you?"));
}

void hesper_finish() {
    ::dialog_show(NPC_HESPER, F("--ef!"));
    ::dialog_show(NPC_HESPER, F("Oh! Nearly dropped the bread."));
}

void oven_stopped() {
    ::dialog_show(NPC_NONE, F("A loaf hangs over the oven. Even the sparks above the coals are "
                              "still."));
}

void oven_lit() {
    ::dialog_show(NPC_NONE, F("A fresh loaf is browning in the oven."));
}

void hesper_frozen() {
    ::dialog_show(NPC_NONE, F("Hesper's lips are still forming the first half of a word."));
}

void key() {
    ::dialog_show(NPC_NONE, F("Tiny footprints cross a page of Corin's notebook. A brass clock "
                              "key holds the page down."));
    ::dialog_show(NPC_NONE, F("\"A time imp can hide a stolen hour inside a clock. Watch the "
                              "hands. The imp will try to undo the last hour.\""));
    ::dialog_show(NPC_ALDEN, F("The prints go right up the north wall. I'll take the key and try "
                               "it on those clocks."));
}

void wall_locked() {
    ::dialog_show(NPC_NONE, F("The three clock cases are locked. Floury prints lead back to the "
                              "workbench on the left."));
}

WALL wall() {
    ::dialog_show(NPC_NONE, F("The clocks start ticking as you raise the key. Which one will you "
                              "open?"));
    static constexpr char PROGMEM FAST_LABEL[] = "The fast clock";
    static constexpr char PROGMEM SLOW_LABEL[] = "The slow clock";
    static constexpr char PROGMEM BACKWARD_LABEL[] = "The backward clock";
    static constexpr char PROGMEM SHAKE_LABEL[] = "Shake the wall";
    static constexpr char const PROGMEM* const PROGMEM OPTIONS[] = {
        FAST_LABEL, SLOW_LABEL, BACKWARD_LABEL, SHAKE_LABEL};
    return (WALL)::dialog_options_ex(NPC_NONE, OPTIONS, 4, true);
}

void wall_wrong() {
    ::dialog_show(NPC_NONE, F("The gears turn forward behind the dial. A giggle comes from "
                              "another clock."));
}

void wall_right() {
    ::dialog_show(NPC_NONE, F("You turn the key. The hands spring forward an hour, and the "
                              "hourglass tumbles onto the bench."));
}

void wall_shake() {
    ::dialog_show(NPC_NONE, F("The clocks swing on their hooks. Something inside bangs back."));
}

void wall_done() {
    ::dialog_show(NPC_NONE, F("All three clocks tick in time."));
}

void hesper_clear() {
    ::dialog_show(NPC_HESPER, F("I was just shouting for someone to catch that thief. How did "
                                "you get back so fast?"));
}

void hesper_thanks() {
    ::dialog_show(NPC_HESPER, F("I keep a closer eye on the bread now. And on the door."));
}

bool cleaver_offer() {
    return ::dialog_ask(NPC_HESPER, F("My grandfather's cleaver axe is hanging on the wall, and "
                                      "I only ever use it on kindling. Would you like it for 36 "
                                      "G?"));
}

void cleaver_sold() {
    ::dialog_show(NPC_HESPER, F("There you go. Go easy on the kindling."));
}

void cleaver_short() {
    ::dialog_show(NPC_HESPER, F("The cleaver axe costs 36 G."));
}

void cleaver_declined() {
    ::dialog_show(NPC_HESPER, F("It'll be on the wall when you want it."));
}

void corin_locked() {
    ::dialog_show(NPC_CORIN, F("I lent Hesper an hourglass for timing her bread. Now every clock "
                               "in my shop has stopped, and I can't get the door open."));
}

void corin_waiting() {
    ::dialog_show(NPC_ALDEN, F("Something stole Hesper's hourglass. It ran right into your shop."));
    ::dialog_show(NPC_CORIN, F("A time imp! I've dealt with one before. My notes and a key to "
                               "the clocks are on the workbench on the left."));
}

void corin_hint() {
    ::dialog_show(NPC_CORIN, F("Watch the hands on the north wall. Even a slow clock runs "
                               "forward. A time imp needs to go the other way."));
}

void corin_report() {
    ::dialog_show(NPC_ALDEN, F("I got the hour back. Your clocks are ticking again."));
    ::dialog_show(NPC_CORIN, F("I heard them strike one from here. And Hesper just shouted so "
                               "loud I heard her across the river!"));
    ::dialog_show(NPC_CORIN, F("The hourglass is yours. I'll make her another. Take this pendant "
                               "too, for getting her out of trouble."));
}

void corin_thanks() {
    ::dialog_show(NPC_CORIN, F("Hesper came by with a warm loaf this morning. She says it only "
                               "took a minute."));
}

} // namespace stolen_hour

namespace stonehaven {

void nim() {
    ::dialog_show(NPC_NIM, F("I put my initials inside every barrel I make. If one comes back "
                             "with a leak, I can tell whether it's mine."));
}

void alys() {
    ::dialog_show(NPC_ALYS, F("I've got potions and revives on the counter. Brother Cuthbert "
                              "would send you straight to bed, and sometimes he's right."));
    ::dialog_show(NPC_ALYS, F("Have a look if you need something for the road."));
}

void alys_draught() {
    ::dialog_show(NPC_ALYS, F("The quarry crew has me brew Fortifying Draughts now. Fourteen "
                              "gold, and you can carry two."));
    ::dialog_show(NPC_ALYS, F("Drink one before a fight. It puts three extra hit points on you, "
                              "and a hit takes those first."));
}

void alys_draught_guard() {
    ::dialog_show(NPC_ALYS, F("The gatehouse guards have me brew Fortifying Draughts now. "
                              "Fourteen gold, and you can carry two."));
    ::dialog_show(NPC_ALYS, F("Drink one before a fight. It puts three extra hit points on you, "
                              "and a hit takes those first."));
}

void orrin() {
    ::dialog_show(NPC_ORRIN, F("I'm writing a history of the town's weights and measures. I'm on "
                               "the chapter about the bushel."));
    ::dialog_show(NPC_ALDEN, F("How long have you been working on that chapter?"));
    ::dialog_show(NPC_ORRIN, F("Three years. I thought a bushel would take a week."));
}

} // namespace stonehaven

namespace trouble_close_to_home {

void report_rat() {
    ::dialog_show(NPC_ALDEN, F("Bram, there was a giant rat in Eliza's house. I got rid of it, "
                               "but I've never seen one that size."));
    ::dialog_show(NPC_BRAM, F("So Rook might've seen a giant bat after all. People have seen "
                              "creatures by the old mine, in the clearing southwest of the "
                              "village."));
    ::dialog_show(NPC_BRAM, F("I can't leave the bridge unguarded. Will you go and see what's "
                              "there?"));
    ::dialog_show(NPC_ALDEN, F("I'll take the path by the lake."));
}

void waiting() {
    ::dialog_show(NPC_BRAM, F("Follow the path south of the lake to the old mine in the "
                              "southwest clearing. Be careful when you get there."));
}

void marking() {
    ::dialog_show(NPC_ALDEN, F("Did that mark just flash?"));
    ::dialog_show(NPC_ALDEN, F("I'd better tell Bram what I saw."));
}

void report() {
    ::dialog_show(NPC_ALDEN, F("There was a giant bat and another giant rat by the mine. I drove "
                               "them off, then found a mark burned into the ground. It flashed "
                               "when I got close."));
    ::dialog_show(NPC_BRAM, F("I've never heard of anything like that. I'm glad you made it "
                              "back. Here, take this."));
}

void tracks() {
    ::dialog_show(NPC_ALDEN, F("Their tracks start here."));
    ::dialog_show(NPC_ALDEN, F("How did they get here without leaving any on the way in?"));
}

} // namespace trouble_close_to_home

namespace unbeatable {

void linus() {
    ::dialog_show(NPC_LINUS, F("Sir Bertram! He killed a terrible thing down at the Tarn, you "
                               "know. I walked past there last week. It's still making noises."));
    ::dialog_show(NPC_LINUS, F("He's at the inn in Stonehaven, if you want the story. You'll get "
                               "it either way."));
}

void bram() {
    ::dialog_show(NPC_BRAM, F("They say there's a knight at the inn in Stonehaven who's never "
                              "lost a fight. I asked him how he does it. He changed the subject."));
}

void dunn() {
    ::dialog_show(NPC_DUNN, F("The Ballad of Sir Bertram, one copper! It's got four verses. "
                              "Well, three and a bit."));
    ::dialog_show(NPC_DUNN, F("He's staying at the inn here in town. He'll sign it for you. "
                              "He'll sign anything."));
}

void greta_waiting() {
    ::dialog_show(NPC_GRETA, F("Sir Bertram? He went up to mend his coat, and I heard the "
                               "window. It's the room next to my counter."));
}

void greta_mop() {
    ::dialog_show(NPC_GRETA, F("He's got my mop again."));
}

void scene_tale() {
    ::dialog_show(NPC_BERTRAM, F("And there it was! The Terror of the Tarn! Ten feet tall, and "
                                 "black as night!"));
}

void scene_tale_struck() {
    ::dialog_show(NPC_BERTRAM, F("I struck it once. Politely."));
    ::dialog_show(NPC_BERTRAM, F("I don't really recall what happened next. But I woke up "
                                 "without a scratch, and it was gone!"));
}

void scene_tale_pell() {
    ::dialog_show(NPC_PELL, F("The Beast! The Beast is back on the Strand!"));
}

void scene_tale_counter() {
    ::dialog_show(NPC_BERTRAM, F("The Beast. Yes. Well. I'd go this minute, only I haven't got "
                                 "my gear."));
    ::dialog_show(NPC_BERTRAM, F("I left my helmet, my shield, and my sword at my three greatest "
                                 "victories. As a courtesy."));
    ::dialog_show(NPC_GRETA, F("The Tarn, the Tor, and the Crag. That's behind my counter, Sir "
                               "Bertram."));
    ::dialog_show(NPC_BERTRAM, F("You, there! You look sturdy. Meet me at any of them. I always "
                                 "go in first!"));
}

void board_order() {
    ::dialog_show(NPC_BERTRAM, F("Point me at something, and stand back!"));
}

void board_fine() {
    ::dialog_show(NPC_BERTRAM, F("Fine! Quite fine!"));
}

void board_door() {
    ::dialog_show(NPC_BERTRAM, F("After you! I'll hold the door."));
}

void board_door_linnet() {
    ::dialog_show(NPC_LINNET, F("Go on. I'll bring him."));
}

void scene_tarn() {
    ::dialog_show(NPC_BERTRAM, F("My helmet! One blow, that was all! The rest is a bit of a "
                                 "blur, but when I woke up, it had fled!"));
}

void scene_tor() {
    ::dialog_show(NPC_BERTRAM, F("My shield! He was a very large giant. I'm not really sure what "
                                 "happened, but when I came to, he was gone. So I must have won!"));
}

void scene_crag() {
    ::dialog_show(NPC_BERTRAM, F("My sword! I remember drawing it, and then I remember waking "
                                 "up. She must have run away in between!"));
}

void scene_woke_tarn() {
    ::dialog_show(NPC_BERTRAM, F("It's gone! Ha! I beat it!"));
}

void scene_woke_tor() {
    ::dialog_show(NPC_BERTRAM, F("Not a scratch on me, and no giant! I won!"));
}

void scene_woke_crag() {
    ::dialog_show(NPC_BERTRAM, F("Gone! I must have been magnificent."));
}

void scene_lunch() {
    ::dialog_show(NPC_LINNET, F("You're the one who's been walking him around. Good. He needs "
                                "the exercise."));
}

void scene_lunch_brother() {
    ::dialog_show(NPC_LINNET, F("He's my brother. He forgot his lunch."));
    ::dialog_show(NPC_LINNET, F("And he's out there in half a coat. I wasn't finished sewing it."));
    ::dialog_show(NPC_LINNET, F("That coat stops the blow that would've finished him. Every "
                                "time. Then it tears, and I mend it before he wakes up."));
    ::dialog_show(NPC_LINNET, F("He isn't lying, you know. He wakes up without a scratch, and "
                                "the monster's gone. He really thinks he won."));
}

void scene_verse() {
    ::dialog_show(NPC_BERTRAM, F("Beast! It is I, Sir Bertram! Prepare to be... oh, you're quite "
                                 "big."));
}

void scene_verse_clang() {
    ::dialog_show(NPC_LINNET, F("Leave him alone!"));
    ::dialog_show(NPC_LINNET, F("I didn't have a plan after that."));
    ::dialog_show(NPC_LINNET, F("Bertram, your coat's torn! It can't save you this time!"));
    ::dialog_show(NPC_BERTRAM, F("Save me? It was the coat? At the Tarn? At all of them?"));
    ::dialog_show(NPC_LINNET, F("All of them."));
}

void scene_verse_stand() {
    ::dialog_show(NPC_BERTRAM, F("Behind me, Linnet."));
}

void scene_story() {
    ::dialog_show(NPC_LINNET, F("Look out!"));
}

void scene_story_read() {
    ::dialog_show(NPC_BERTRAM, F("\"Here Sir Bertram slew the Beast.\""));
    ::dialog_show(NPC_BERTRAM, F("Oh. I did."));
}

void scene_truth() {
    ::dialog_show(NPC_BERTRAM, F("And it knocked me flat! On my back, like that! At the Tarn, at "
                                 "the Tor, and at the Crag!"));
}

void scene_truth_bow() {
    ::dialog_show(NPC_BERTRAM, F("Then I'd wake up, and the monster would be gone, and I thought "
                                 "I'd won!"));
    ::dialog_show(NPC_BERTRAM, F("But every single time, my coat took the worst of it, and "
                                 "somebody sewed it up again. I never once asked who."));
}

void scene_truth_coat() {
    ::dialog_show(NPC_LINNET, F("I finished the coat. There's more thread in it than coat now."));
    ::dialog_show(NPC_LINNET, F("It'll stop one blow in every fight that would've finished you. "
                                "After that, it's only a coat."));
    ::dialog_show(NPC_LINNET, F("You take it. He won't be needing it. He's going to learn to sew."));
    ::dialog_show(NPC_BERTRAM, F("It's like fencing, I'm told. Only you win."));
}

void table_bertram() {
    ::dialog_show(NPC_BERTRAM, F("Ow! Don't worry, that's just the needle. It got me fair and "
                                 "square."));
}

void table_linnet() {
    ::dialog_show(NPC_LINNET, F("He's made a sock. We're not sure what it goes on."));
}

} // namespace unbeatable

namespace vanishing_act {

void greta() {
    ::dialog_show(NPC_GRETA, F("Agnes, the weaver, comes in for stew every night. Twice now I've "
                               "carried it to her door, and she hasn't answered."));
}

void dunn() {
    ::dialog_show(NPC_DUNN, F("Funny thing. A man in a tall hat gave me a gold piece to point "
                              "out the weaver's door. A whole gold piece! I'd have done it for "
                              "six coppers."));
    ::dialog_show(NPC_DUNN, F("Nobody's seen her since. I don't feel good about that gold piece."));
}

void pell() {
    ::dialog_show(NPC_PELL, F("The weaver's post is piling up at the gate. One of the letters "
                              "has no name on it, only a rose in chalk."));
}

void hesper() {
    ::dialog_show(NPC_HESPER, F("Agnes hasn't come for her bread. Three loaves! I've never known "
                                "a weaver to let a loaf go stale."));
}

void iven() {
    ::dialog_show(NPC_IVEN, F("The weaver signs for her lamp oil every week. This week there's "
                              "no signature. In eleven years, there has always been a signature."));
}

void eliza() {
    ::dialog_show(NPC_ELIZA, F("I ordered a new tablecloth from the weaver in Stonehaven, after "
                               "the rat. It's never come. Look, she sent a corner to show me. "
                               "Isn't the rose lovely?"));
}

void maren() {
    ::dialog_show(NPC_MAREN, F("My cloth from Stonehaven is late. Agnes is never late. She once "
                               "sent a bolt through a flood."));
}

void simeon() {
    ::dialog_show(NPC_SIMEON, F("The weaver promised us an altar cloth by the new moon. I've "
                                "written twice. I hope she's well."));
}

void tessa() {
    ::dialog_show(NPC_TESSA, F("I sent to Stonehaven for ribbons, for the orchard gate. The "
                               "weaver hasn't answered. She always answers."));
}

void lowen() {
    ::dialog_show(NPC_LOWEN, F("I left a fleece on the weaver's step four days ago. It's still "
                               "there. Nobody leaves a good fleece in the rain."));
}

void piers() {
    ::dialog_show(NPC_PIERS, F("I count things, waiting here. On Monday there was a scarecrow by "
                               "the abbey bridge. On Tuesday, the same scarecrow stood out in a "
                               "field."));
    ::dialog_show(NPC_PIERS, F("And now they say the weaver's missing. I don't like it when "
                               "things move and people don't."));
}

void voss() {
    ::dialog_show(NPC_VOSS, F("Agnes? Quiet woman. She came to town a year after that business "
                              "with the showman."));
    ::dialog_show(NPC_VOSS, F("He put his girl in a cabinet, and she never came out. We ran him "
                              "off with torches. Thirty years ago, that was."));
}

void malrec() {
    ::dialog_show(NPC_HOODED_FIGURE, F("I can smell trade magic from down here. Someone is "
                                       "swapping people for furniture. Such sloppy work."));
}

void door() {
    ::dialog_show(NPC_ALDEN, F("Agnes?"));
}

void scene_field() {
    ::dialog_show(NPC_PETTIFER, F("Not here! You said she kept a cottage in this field!"));
    ::dialog_show(NPC_AGNES, F("I said she might have. It was thirty years ago. Try the old "
                               "sheepfold."));
}

void scene_field_seen() {
    ::dialog_show(NPC_ALDEN, F("Let her go!"));
    ::dialog_show(NPC_PETTIFER, F("An audience! Forgive me, sir, the show has moved on. Hold "
                                  "tight, madam!"));
}

void scene_act_open() {
    ::dialog_show(NPC_PETTIFER, F("Ladies and gentlemen! Tonight, before your very eyes, the "
                                  "lovely Rosalind will vanish!"));
}

void scene_act_empty() {
    ::dialog_show(NPC_PETTIFER, F("Behold! She's... Rosalind?"));
}

void scene_act_crowd() {
    ::dialog_show(NPC_VOSS, F("That's a scarecrow! Where's the girl?"));
    ::dialog_show(NPC_VOSS, F("He's killed her! Run him out of town!"));
}

void scene_agnes() {
    ::dialog_show(NPC_AGNES, F("You're not him. Good. Mind the cabinets, they pinch."));
    ::dialog_show(NPC_ALDEN, F("I'm taking you home."));
    ::dialog_show(NPC_AGNES, F("Gladly. All he wants is to know where Rosalind is. The old fool "
                               "looked me in the eye and didn't see it."));
}

void scene_agnes_taken() {
    ::dialog_show(NPC_PETTIFER, F("There you are! No more errands, madam. You'll tell the whole "
                                  "town, on the old fair green!"));
    ::dialog_show(NPC_AGNES, F("Oh, of all the people, you old..."));
}

void scene_finale() {
    ::dialog_show(NPC_PETTIFER, F("People of Stonehaven! For thirty years you've called me a "
                                  "murderer!"));
    ::dialog_show(NPC_PETTIFER, F("This weaver will tell you where Rosalind is!"));
    ::dialog_show(NPC_VOSS, F("You kidnapped our weaver?"));
}

void scene_finale_mask() {
    ::dialog_show(NPC_AGNES, F("She's right here, Pettifer. I've been selling you cloth all week."));
    ::dialog_show(NPC_PETTIFER, F("Rosalind?"));
    ::dialog_show(NPC_AGNES, F("You wouldn't hear me when I said I quit. So I did the trade, put "
                               "your hat down in the grass, and kept walking."));
}

void scene_finale_turn() {
    ::dialog_show(NPC_VOSS, F("So you didn't kill her. You only broke into her house and dragged "
                              "her across the country. The cell's still a cell."));
    ::dialog_show(NPC_PETTIFER, F("The show is over? Never! Come, my beauties!"));
}

void scene_after() {
    ::dialog_show(NPC_PETTIFER, F("My hat! Thirty years, and she was at the market the whole "
                                  "time."));
    ::dialog_show(NPC_VOSS, F("You can tell it to the wall. Walk."));
    ::dialog_show(NPC_AGNES, F("Get some spectacles, Pettifer."));
}

void scene_after_hat() {
    ::dialog_show(NPC_ALDEN, F("This is yours, I think."));
    ::dialog_show(NPC_AGNES, F("Oh, no. I quit once. You keep it, dear. It suits you."));
}

void home() {
    ::dialog_show(NPC_AGNES, F("My own loom, my own stool, and nobody asking me to vanish. "
                               "Greta's bringing stew."));
}

void home_rose() {
    ::dialog_show(NPC_AGNES, F("You found the mask, didn't you? I kept it to remind me. The "
                               "walking away was the best trick I ever did."));
}

void pettifer_cell() {
    ::dialog_show(NPC_PETTIFER, F("She was magnificent, you know. Thirty years, and nobody "
                                  "guessed. Best vanishing act there ever was."));
}

void pettifer_cell_again() {
    ::dialog_show(NPC_PETTIFER, F("They've given me spectacles. Did you know the ceiling has a "
                                  "crack in it? It's hideous."));
}

void cellmates() {
    ::dialog_show(NPC_HOODED_FIGURE, F("He rehearses. All night. He bows to the wall."));
    ::dialog_show(NPC_PETTIFER, F("The wall was a lovely audience!"));
}

} // namespace vanishing_act

namespace veteran {

void meet() {
    ::dialog_show(NPC_VOSS, F("Knock next time. What do you want?"));
    ::dialog_show(NPC_ALDEN, F("I heard a soldier from the garrison lived here."));
    ::dialog_show(NPC_VOSS, F("Used to be a soldier. I spent thirty years on the Keep wall with "
                              "the Old Garrison. The town gave me this bunk when they closed it "
                              "down."));
}

bool challenge() {
    ::dialog_show(NPC_VOSS, F("You leave yourself wide open with that blade. Come and see how "
                              "you do against someone who's had a bit of practice."));
    return ::dialog_ask(NPC_VOSS, F("Just you and me. No wager, and we'll stop as soon as one of "
                                    "us can't stand. Ready?"));
}

bool rematch() {
    return ::dialog_ask(NPC_VOSS, F("Ready to try again? Same terms as before, just you and me."));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'm ready."));
    ::dialog_show(NPC_VOSS, F("Draw when you're ready."));
}

void decline() {
    ::dialog_show(NPC_VOSS, F("Come back when you feel ready for a fight."));
}

void lost() {
    ::dialog_show(NPC_VOSS, F("Up you get. You held out longer than I expected."));
    ::dialog_show(NPC_VOSS, F("You stand too far from your enemy when you're on your own. Close "
                              "the gap and make them move."));
}

void won() {
    ::dialog_show(NPC_VOSS, F("Well fought. I haven't been knocked down in ten years."));
    ::dialog_show(NPC_VOSS, F("Show me how you got past my guard sometime, will you?"));
}

void home() {
    ::dialog_show(NPC_VOSS, F("I've been thinking about that last exchange. You fought well."));
}

bool join_offer() {
    return ::dialog_ask(NPC_VOSS, F("I could do with some time away from this bunk. Want an old "
                                    "soldier along?"));
}

void join_full() {
    ::dialog_show(NPC_VOSS, F("You've got a full party. I'll be here if a place opens."));
}

void join_yes() {
    ::dialog_show(NPC_VOSS, F("Let me get my kit. It's been ready for thirty years."));
}

void join_no() {
    ::dialog_show(NPC_VOSS, F("All right. I've got a sword to sharpen anyway."));
}

} // namespace veteran

namespace village {

void tilda() {
    ::dialog_show(NPC_TILDA, F("Another beautiful day!"));
    ::dialog_show(NPC_TILDA, F("I could stand out here all afternoon, watching the clouds go "
                               "over."));
}

void rook() {
    ::dialog_show(NPC_ROOK, F("The other night I could have sworn I saw a bat the size of a dog."));
    ::dialog_show(NPC_ROOK, F("It went flapping over the rooftops, and I haven't slept right "
                              "since."));
}

void rook_hunt() {
    ::dialog_show(NPC_ROOK, F("Bram says you're going after that giant bat. See? I told everyone "
                              "I wasn't dreaming!"));
}

void rook_relieved() {
    ::dialog_show(NPC_ROOK, F("So the giant bat was real, and now it's gone. I may finally get a "
                              "night's sleep."));
}

void willa() {
    ::dialog_show(NPC_WILLA, F("Someone keeps the torches by that old mine burning, and it "
                               "certainly isn't me."));
}

void willa_creatures() {
    ::dialog_show(NPC_WILLA, F("Something's been prowling around those torches by the old mine. "
                               "I'm keeping well away."));
}

void hamlin() {
    ::dialog_show(NPC_HAMLIN, F("The river's running high. I'd fish from the far bank, but "
                                "Bram's closed the bridge."));
}

void petra() {
    ::dialog_show(NPC_PETRA, F("Nobody's lived in that old house for years."));
    ::dialog_show(NPC_PETRA, F("Still, some nights I hear something heavy scraping across its "
                               "floor."));
}

} // namespace village

namespace wizards_familiar {

void warning() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Ah, a visitor. I'd be glad of the company, but whatever "
                                       "you do, don't say his name."));
    ::dialog_show(NPC_ALDEN, F("Whose name?"));
    ::dialog_show(NPC_HOODED_FIGURE, F("Exactly. Please don't."));
}

void bolted() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Oh, dear. He sneezes when he's cross, or when it's "
                                       "dusty, or when someone mentions the crown."));
    ::dialog_show(NPC_ALDEN, F("He was wearing a crown?"));
    ::dialog_show(NPC_HOODED_FIGURE, F("A small one. He's been very good about it. I expect he's "
                                       "gone back to the first bedroom I ever sent him to, the "
                                       "one with a dresser and a plant."));
    ::dialog_show(NPC_ALDEN, F("That sounds like Eliza's house. I'll go and look."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Do bring him back, if you like. Or leave him somewhere "
                                       "warm. I'm not particular."));
}

void waiting() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Still looking for him? He sneezes near dressers, so you "
                                       "should hear him before you see him."));
}

void nest() {
    ::dialog_show(NPC_ALDEN, F("There you are. I'd call you by name, but I was told not to."));
}

void sneeze() {
    ::dialog_show(NPC_ALDEN, F("Bless you."));
}

void summoned() {
    ::dialog_show(NPC_ALDEN, F("Two more rats. Is that how he calls for help?"));
}

void beaten() {
    ::dialog_show(NPC_ALDEN, F("That's the last of them. Now what am I going to do with you?"));
    ::dialog_show(NPC_ALDEN, F("Eliza has a plant pot, and Malrec has a hood. I'll ask them both."));
}

void eliza_rat() {
    ::dialog_show(NPC_ALDEN, F("Eliza, there's a rat asleep in your plant. He wears a tiny "
                               "crown, and he belongs to Malrec."));
    ::dialog_show(NPC_ELIZA, F("The little one? He sat on my foot until I gave him a crust. He's "
                               "very polite for a rat."));
}

bool eliza_ask() {
    return ::dialog_ask(NPC_ELIZA, F("Could he stay with me? I'd keep him out of the dresser."));
}

void eliza_keeps() {
    ::dialog_show(NPC_ELIZA, F("Then he's mine. I'll call him Crumb."));
    ::dialog_show(NPC_ALDEN, F("That's a different name, so it should be safe."));
}

void eliza_declines() {
    ::dialog_show(NPC_ELIZA, F("Of course. He should go home to his wizard. Tell Malrec I only "
                               "gave him the one crust."));
}

void eliza_crumb() {
    ::dialog_show(NPC_ELIZA, F("Crumb's asleep in the plant. Have another slice, but if you hear "
                               "a sneeze, duck."));
}

void malrec_return_abbey() {
    ::dialog_show(NPC_ALDEN, F("I brought him back. He was asleep in Eliza's plant."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Splendid! Brother Gilbert will want him to sweep. He's "
                                       "rather short, so we'll start him on the corners."));
}

void malrec_return_keep() {
    ::dialog_show(NPC_ALDEN, F("I brought him back. He was asleep in Eliza's plant."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Splendid! Now the guards can write one rat in the cell "
                                       "register. My letter of complaint has a new paragraph."));
}

void malrec_home_abbey() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Gilbert has given him a very small broom. He holds it "
                                       "like a scepter."));
}

void malrec_home_keep() {
    ::dialog_show(NPC_HOODED_FIGURE, F("He sneezed on the guard, and the guard has gone for a "
                                       "long walk."));
}

void malrec_eliza_abbey() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Eliza kept him? Good. She'll feed him better than "
                                       "Brother Hugh would. Hugh counts the crusts."));
}

void malrec_eliza_keep() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Eliza kept him? Good. A cell is no place for a rat of "
                                       "his standing. I plan to be out by spring."));
}

} // namespace wizards_familiar

} // namespace dialog
