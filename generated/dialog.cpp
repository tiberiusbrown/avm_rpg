// Generated from assets/dialog by tools/compile_dialog.py; do not edit.
#include "dialog.h"

#include "rpg.h"

namespace dialog {

namespace abandoned_house {

void stuck() {
    ::dialog_show(NPC_ALDEN, F("It won't budge from this side. Long scratches run across the "
                               "floor beside it...."));
}

} // namespace abandoned_house

namespace abbey {

void oswin() {
    ::dialog_show(NPC_OSWIN, F("Welcome, traveler. You have walked a long road to reach us."));
    ::dialog_show(NPC_OSWIN, F("Rest in our gardens as long as you like. You will find nothing "
                               "here but quiet."));
}

void perrin() {
    ::dialog_show(NPC_PERRIN, F("Listen to that water. It rises from a deep spring, cold even in "
                                "high summer."));
}

void hollis() {
    ::dialog_show(NPC_HOLLIS, F("Beans, leeks, cabbages. A garden never asks you to hurry, only "
                                "to come back."));
}

void wendel() {
    ::dialog_show(NPC_WENDEL, F("Step softly near the hives. The bees are gentle if you are."));
    ::dialog_show(NPC_WENDEL, F("Their wax gives us light, and their honey sweetens our bread."));
}

void colm() {
    ::dialog_show(NPC_COLM, F("There's bread cooling and broth on the fire. No one leaves this "
                              "house hungry."));
}

void ambrose() {
    ::dialog_show(NPC_AMBROSE, F("The brothers who came before us rest here. I keep their stones "
                                 "clean."));
    ::dialog_show(NPC_AMBROSE, F("We still say each of their names."));
}

void linus() {
    ::dialog_show(NPC_LINUS, F("I walk this path to and fro all day. My best thoughts come "
                               "halfway along it."));
}

void benet() {
    ::dialog_show(NPC_BENET, F("Our houses are plain, but the roofs are sound and the evenings "
                               "are very still."));
}

void simeon() {
    ::dialog_show(NPC_SIMEON, F("I trim the wicks before the altar every morning and every "
                                "night, so it is never dark in here."));
    ::dialog_show(NPC_SIMEON, F("Stay as long as you like. The quiet belongs to anyone who comes "
                                "in."));
}

void matthias() {
    ::dialog_show(NPC_MATTHIAS, F("Forgive me, my mind was elsewhere. May your road be a safe "
                                  "one."));
}

void odo() {
    ::dialog_show(NPC_ODO, F("One bell for morning, one for noon, and one when the light goes. "
                             "My arms keep better time than my head does."));
}

void gilbert() {
    ::dialog_show(NPC_GILBERT, F("We eat in silence, so I do all my talking beforehand. There is "
                                 "always room at this table."));
}

void hugh() {
    ::dialog_show(NPC_HUGH, F("Mind the pot. Colm bakes, I stew, and we have not agreed about "
                              "salt in seven years."));
    ::dialog_show(NPC_HUGH, F("There's a spare place laid at the end of Gilbert's table. The cup "
                              "is yours, if you're hungry. I wasn't supposed to say so."));
}

void fabian() {
    ::dialog_show(NPC_FABIAN, F("Five beds, and not one of them quiet. I sweep while the others "
                                "are out, to have the room to myself."));
}

void anselm() {
    ::dialog_show(NPC_ANSELM, F("I am copying an old herbal, one leaf a day. Please don't lean "
                                "on the desk."));
}

void bede() {
    ::dialog_show(NPC_BEDE, F("Some of these books are older than the roof over them. We mend "
                              "the roof so that the books will keep."));
}

void cuthbert() {
    ::dialog_show(NPC_CUTHBERT, F("Willow bark for fevers, honey for cuts, and sleep for nearly "
                                  "everything else. Wendel brings me the honey."));
}

} // namespace abbey

namespace bell_of_the_dead {

void complaint() {
    ::dialog_show(NPC_CUTHBERT, F("Willow bark for fevers, honey for cuts, and sleep for nearly "
                                  "everything else. Except this."));
    ::dialog_show(NPC_CUTHBERT, F("Somebody rings the old bell every midnight. We have no bell "
                                  "ringer. I checked, twice, in my nightshirt."));
    ::dialog_show(NPC_CUTHBERT, F("Brother Odo swears it isn't him, and Odo has never lied about "
                                  "a bell."));
}

bool ask() {
    return ::dialog_ask(NPC_CUTHBERT, F("The ringing seems to start in the graveyard. Would you "
                                        "go and look into it? The oldest grave is the one with "
                                        "the rusted sword."));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll go and have a look."));
    ::dialog_show(NPC_CUTHBERT, F("Thank you. Knock softly. Whatever is down there may be a "
                                  "light sleeper."));
}

void decline() {
    ::dialog_show(NPC_CUTHBERT, F("Of course. I'll be here, listening to the bell and not "
                                  "sleeping."));
}

void waiting() {
    ::dialog_show(NPC_CUTHBERT, F("Still every midnight, and still nobody. The oldest grave in "
                                  "the graveyard, with the rusted sword on it."));
}

bool knock() {
    return ::dialog_ask(NPC_NONE, F("The oldest stone in the yard has no name left, only a "
                                    "rusted sword laid across it and a bell carved at its head. "
                                    "The soil is warm. Knock on it?"));
}

void knock_decline() {
    ::dialog_show(NPC_NONE, F("You leave the stone alone. It does not seem to mind."));
}

void rising() {
    ::dialog_show(NPC_AMBROSE, F("Stand back! That is the knight of the oldest grave. I scrub "
                                 "his stone every spring, and he has never once said thank you."));
}

void book() {
    ::dialog_show(NPC_AMBROSE, F("The burial book says that his funeral was announced, and the "
                                 "invitation went to the wrong abbey. Not one guest came."));
    ::dialog_show(NPC_AMBROSE, F("So he rings our bell at midnight, to have somebody notice that "
                                 "he was buried."));
    ::dialog_show(NPC_ALDEN, F("Then I'll notice him."));
}

void guard() {
    ::dialog_show(NPC_AMBROSE, F("And here is his honor guard. Two hundred years late, but in "
                                 "good order."));
}

void farewell() {
    ::dialog_show(NPC_AMBROSE, F("That was a salute. I believe it was also an apology."));
    ::dialog_show(NPC_AMBROSE, F("He has left something on his stone, and taken the bell with "
                                 "him, thank heaven."));
}

void ambrose_quiet() {
    ::dialog_show(NPC_AMBROSE, F("The stone is quiet, and so is the bell. I keep waiting for it, "
                                 "and I miss the company a little."));
}

void odo_quiet() {
    ::dialog_show(NPC_ODO, F("The rope hangs still. I pulled it myself at noon, to see whether "
                             "it remembered how."));
}

void reward() {
    ::dialog_show(NPC_CUTHBERT, F("The bell is quiet. I slept until the proper bell, and I'm not "
                                  "sure how I feel about it."));
    ::dialog_show(NPC_CUTHBERT, F("Take this for the trouble. Sleep would be worth more, but I "
                                  "can't hand that over."));
}

void substitute() {
    ::dialog_show(NPC_CUTHBERT, F("Brother Wilfrid has come from the abbey over the hills, the "
                                  "one that was sent the knight's invitation. He means to "
                                  "apologize, and has nothing to do until he has, so I have "
                                  "given him my beds."));
}

void thanks() {
    ::dialog_show(NPC_CUTHBERT, F("Quiet nights, now. I keep waking up to check."));
}

bool recruit_offer() {
    return ::dialog_ask(NPC_CUTHBERT, F("Wilfrid has the beds, and the willow bark, and an "
                                        "apology to deliver. I would like to see something of "
                                        "the road. Shall I come along?"));
}

void recruit_join() {
    ::dialog_show(NPC_CUTHBERT, F("Good. I'll bring the honey. It is for cuts, not for you."));
}

void recruit_full() {
    ::dialog_show(NPC_CUTHBERT, F("I'd come, but your party is full. I'll be here in the "
                                  "infirmary, being tired at nothing. Ask again when there's a "
                                  "place."));
}

void recruit_decline() {
    ::dialog_show(NPC_CUTHBERT, F("Then I'll be here, with the willow bark. Ask whenever you "
                                  "like."));
}

void wilfrid() {
    ::dialog_show(NPC_WILFRID, F("I am Brother Wilfrid, from the abbey over the hills. Our "
                                 "porter signed for a funeral invitation two hundred years ago, "
                                 "and it hung on our board as a menu."));
    ::dialog_show(NPC_WILFRID, F("I came to apologize. Brother Cuthbert gave me his beds, which "
                                 "is a kind of forgiveness."));
}

void wilfrid_cabinet() {
    ::dialog_show(NPC_WILFRID, F("I opened the cabinet to count the bandages, and found this "
                                 "behind them. A mercy blade, for finishing things gently. It is "
                                 "no use to a man who only counts bandages. Take it."));
}

void wilfrid_after() {
    ::dialog_show(NPC_WILFRID, F("Three beds, one cabinet, and no bell. It is the quietest abbey "
                                 "I have ever been sent to. I may stay."));
}

void jerome() {
    ::dialog_show(NPC_JEROME, F("Welcome to the workshop. Tonics, tinctures, and a lid that does "
                                "not fit the cauldron."));
    ::dialog_show(NPC_JEROME, F("Mind the cauldron. It was boiling when I came, and nobody will "
                                "tell me what."));
}

bool pillow() {
    return ::dialog_ask(NPC_NONE, F("The nearest bed is made as neatly as a bed can be, except "
                                    "for a muddy pillow in the middle of it. Lift the pillow?"));
}

void pillow_lifted() {
    ::dialog_show(NPC_NONE, F("Under the pillow lies a clean pair of boots, wrapped in a "
                              "pillowcase. They are spotless, and a little smug."));
}

void pillow_left() {
    ::dialog_show(NPC_NONE, F("You leave the pillow where it lies. The bed looks relieved."));
}

void fabian_boots() {
    ::dialog_show(NPC_FABIAN, F("You found the boots. A guest was told to keep his muddy boots "
                                "off the beds, and took it very seriously."));
    ::dialog_show(NPC_FABIAN, F("The boots are the only clean thing in that house now. We have "
                                "decided not to ask."));
}

bool pendant_offer() {
    return ::dialog_ask(NPC_ALYS, F("Brother Wilfrid has the infirmary, so I have an hour to "
                                    "spare for a commission. A pendant of dried willow and "
                                    "honey-wax, worn against the heart. It lends the wearer four "
                                    "more hit points. It is 60 G, and I do not make claims that "
                                    "I cannot test."));
}

void pendant_sold() {
    ::dialog_show(NPC_ALYS, F("There. Wear it, and tell me honestly whether it itches."));
}

void pendant_short() {
    ::dialog_show(NPC_ALYS, F("Come back with 60 G. The willow keeps."));
}

void pendant_declined() {
    ::dialog_show(NPC_ALYS, F("It will be on the shelf, drying, whenever you want it."));
}

} // namespace bell_of_the_dead

namespace beneath_stonehaven {

void unlock() {
    ::dialog_show(NPC_EDDA, F("Here we are. The vault's open. Straight through the arch behind "
                              "me, then the door between the lamps."));
    ::dialog_show(NPC_EDDA, F("The long case against the back wall. Clean hands, please."));
}

void receipt() {
    ::dialog_show(NPC_ALDEN, F("It's empty. Wait, there's a slip of paper."));
    ::dialog_show(NPC_ALDEN, F("\"One map, five seals. Removed to the Keep's undercroft on "
                               "account of rain. Received by Iven, Quartermaster.\""));
    ::dialog_show(NPC_ALDEN, F("\"Condition on receipt: slightly damp.\""));
}

void empty() {
    ::dialog_show(NPC_ALDEN, F("Just the mark where the paper lay."));
}

void lead() {
    ::dialog_show(NPC_EDDA, F("Oh, that leak. We had a bucket under it for so long someone gave "
                              "it a shelf number."));
    ::dialog_show(NPC_EDDA, F("Iven minds the tollkeeper's office now. Northeast of the Keep."));
}

void greeting() {
    ::dialog_show(NPC_IVEN, F("If you're here about the toll, you'll want Dara. If you've paid "
                              "it and want proof, you've come to the right man."));
}

void request() {
    ::dialog_show(NPC_ALDEN, F("Did you move a map of the five seals to the Keep?"));
    ::dialog_show(NPC_IVEN, F("I might have. Have you got a receipt?"));
    ::dialog_show(NPC_ALDEN, F("Yes."));
    ::dialog_show(NPC_IVEN, F("Oh, splendid. Nobody ever does."));
}

void boots() {
    ::dialog_show(NPC_VOSS, F("While you're looking, Iven, you owe me a pair of boots."));
    ::dialog_show(NPC_IVEN, F("You signed for a pair thirty years ago."));
    ::dialog_show(NPC_VOSS, F("I signed for the left one."));
    ::dialog_show(NPC_IVEN, F("And the right?"));
    ::dialog_show(NPC_VOSS, F("You're wearing it."));
}

void key() {
    ::dialog_show(NPC_IVEN, F("Here. The key to the undercroft. Enter the Keep and turn right at "
                              "the long tables. The door's behind the armory counter."));
    ::dialog_show(NPC_IVEN, F("Push a stone under each gate when it rises. Watch the spikes. And "
                              "if anything in the storeroom squeaks, it isn't the hinges."));
}

void waiting() {
    ::dialog_show(NPC_IVEN, F("East wing of the Keep, behind the counter. Mind the spikes."));
}

void returned() {
    ::dialog_show(NPC_IVEN, F("I'll need a receipt for that map."));
    ::dialog_show(NPC_ALDEN, F("Can you give me a receipt for the receipt?"));
    ::dialog_show(NPC_IVEN, F("I was hoping you'd ask."));
}

void bars() {
    ::dialog_show(NPC_ALDEN, F("I can slide this under the gate when the bars lift."));
}

void guard() {
    ::dialog_show(NPC_ALDEN, F("I'd better clear the room before I unroll anything."));
}

void dry() {
    ::dialog_show(NPC_ALDEN, F("The map! Dry as a bone. Even the ink's good."));
    ::dialog_show(NPC_ALDEN, F("\"One bucket, badly rusted.\" He's put a receipt in here, too."));
}

void reading() {
    ::dialog_show(NPC_EDDA, F("Hold that corner down. Now, here's the fifth seal."));
    ::dialog_show(NPC_EDDA, F("A small lake. A clearing. An old mine with two torches beside the "
                              "entrance."));
    ::dialog_show(NPC_ALDEN, F("Wait a minute..."));
    ::dialog_show(NPC_EDDA, F("You know the place?"));
    ::dialog_show(NPC_ALDEN, F("That's practically in my backyard!"));
    ::dialog_show(NPC_ALDEN, F("There's a burn by that mine. I saw it myself."));
    ::dialog_show(NPC_EDDA, F("Look at the depth marked here. The seal is well below the "
                              "clearing. Malrec's already tried to get at it from above."));
    ::dialog_show(NPC_EDDA, F("You can still beat him home. Who keeps the lamps lit at that mine?"));
    ::dialog_show(NPC_ALDEN, F("Sella. She taught Bram to stand watch. I'll find her by the lake."));
    ::dialog_show(NPC_EDDA, F("Then you'd better get moving."));
}

void road() {
    ::dialog_show(NPC_EDDA, F("Take the north road. Cross the river and follow the bend west to "
                              "the bridge works."));
    ::dialog_show(NPC_ALDEN, F("That brings me to the wrong bank."));
    ::dialog_show(NPC_EDDA, F("Yes. Tamsin is doing something about that."));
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
    ::dialog_show(NPC_EDDA, F("You have the key? Good. Try the armory in the east wing of the "
                              "Keep."));
}

} // namespace beneath_stonehaven

namespace bram {

void blocked() {
    ::dialog_show(NPC_BRAM, F("Sorry, I can't let you pass right now. There's some strange "
                              "creatures beyond the river... nasty kinds."));
}

void rat_reply() {
    ::dialog_show(NPC_ALDEN, F("I know! I just fought a giant rat in Eliza's house. I'd never "
                               "seen anything like it!"));
}

} // namespace bram

namespace briar_queen {

bool rumor() {
    ::dialog_show(NPC_LOWEN, F("Tessa's orchard, out in the east meadow past the bridge works, "
                               "has lost its apples. And its ladder."));
    ::dialog_show(NPC_LOWEN, F("And, for an afternoon, her brother-in-law. Whatever took them "
                               "has a lot of legs and no manners."));
    return ::dialog_ask(NPC_LOWEN, F("Will you go and have a look? Tessa has a pruning hook, and "
                                     "she is running out of ladders."));
}

void rumor_accept() {
    ::dialog_show(NPC_ALDEN, F("I'll go and look."));
    ::dialog_show(NPC_LOWEN, F("Follow the road past the bridge works. The orchard is behind a "
                               "fence, a little way off the road."));
}

void rumor_decline() {
    ::dialog_show(NPC_LOWEN, F("I'll tell the sheep. They're the only ones who listen."));
}

void rumor_waiting() {
    ::dialog_show(NPC_LOWEN, F("Tessa's orchard is out in the east meadow, past the bridge "
                               "works. Look for the fence, and whatever apples are left."));
}

void fang() {
    ::dialog_show(NPC_LOWEN, F("Tessa's brother-in-law is out of the tree and into a bad mood, "
                               "and the orchard has its apples back. That's your doing."));
    ::dialog_show(NPC_LOWEN, F("Here. A wolf's fang. It was my father's, and it has never once "
                               "been useful on a sheep."));
}

void horn() {
    ::dialog_show(NPC_LOWEN, F("There's a ram's horn lying by the gate of the upper meadow, east "
                               "of the road. Nobody wants it. The ram least of all."));
}

void complaint() {
    ::dialog_show(NPC_TESSA, F("Something is eating my apples. And my ladder. And, briefly, my "
                               "brother-in-law."));
    ::dialog_show(NPC_TESSA, F("He's fine. He's insulted."));
    ::dialog_show(NPC_TESSA, F("It lives in the old trees at the back. It drops out of the "
                               "branches, and it chews."));
}

bool ask() {
    return ::dialog_ask(NPC_TESSA, F("Will you go in and have it out with it? I'll keep the gate."));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll go in."));
    ::dialog_show(NPC_TESSA, F("Mind the branches. And my ladder, if you find it. It's the long "
                               "one."));
}

void decline() {
    ::dialog_show(NPC_TESSA, F("Take your time. It'll still be eating when you get back."));
}

void waiting() {
    ::dialog_show(NPC_TESSA, F("Whatever it is, it's still in the trees at the back. I'll keep "
                               "the gate."));
}

void fall() {
    ::dialog_show(NPC_TESSA, F("Above you!"));
}

void mushrooms() {
    ::dialog_show(NPC_TESSA, F("Those mushrooms weren't there yesterday. I'd swear it on my "
                               "pruning hook."));
}

void reward() {
    ::dialog_show(NPC_TESSA, F("It's gone. The apples are still here, mostly, and so is the gate."));
    ::dialog_show(NPC_TESSA, F("Take this. It's the rosette from the orchard show, the year I "
                               "won it. My brother-in-law says it was a pity vote."));
}

void thanks() {
    ::dialog_show(NPC_TESSA, F("The trees are quiet. I can hear them thinking about apples."));
}

bool armor_offer() {
    return ::dialog_ask(NPC_TESSA, F("My old work coat hangs on the rack, a thorn-cut leather "
                                     "one that nothing has bitten through. It's 48 G, and it's "
                                     "yours if you like."));
}

void armor_sold() {
    ::dialog_show(NPC_TESSA, F("There. It knows what a bite feels like, and it has opinions."));
}

void armor_short() {
    ::dialog_show(NPC_TESSA, F("Come back with 48 G. The coat will wait, and so will I."));
}

void armor_declined() {
    ::dialog_show(NPC_TESSA, F("It's on the rack when you want it."));
}

bool recruit_offer() {
    return ::dialog_ask(NPC_TESSA, F("I know a sick tree from a hungry one, and I'm tired of "
                                     "being the one who stays at the gate. Shall I come along?"));
}

void recruit_join() {
    ::dialog_show(NPC_TESSA, F("Good. I'll bring the hook. Don't stand under any branches."));
}

void recruit_full() {
    ::dialog_show(NPC_TESSA, F("I'd come, but your party is full. I'll be here by the gate. Ask "
                               "again when there's a place."));
}

void recruit_decline() {
    ::dialog_show(NPC_TESSA, F("Then I'll be here by the gate, with the hook, and the apples."));
}

} // namespace briar_queen

namespace chains_below {

bool offer() {
    ::dialog_show(NPC_HALE, F("Shh. Do you hear that? Three knocks up the lift shaft. A pause. "
                              "Three more."));
    ::dialog_show(NPC_HALE, F("That's my sister Marit's signal. She rode the cage down an hour "
                              "ago to see why the ore carts stopped, and she hasn't come up."));
    ::dialog_show(NPC_HALE, F("It means \"come get me.\" She says it like an order, but I'm sure "
                              "she means it nicely."));
    return ::dialog_ask(NPC_HALE, F("I can't go. Somebody has to work the winch, and the last "
                                    "time I let go of it, a cart left without me. Will you ride "
                                    "the cage down and bring her up?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll go down and get her."));
    ::dialog_show(NPC_HALE, F("Bless you. The hoist is east of the work yard. Face it, tell me "
                              "you're ready, and I'll lower the cage. Mind the chains."));
}

void decline() {
    ::dialog_show(NPC_HALE, F("Then I'll go on knocking back. Come and find me if you change "
                              "your mind."));
}

void waiting() {
    ::dialog_show(NPC_HALE, F("The hoist is east of the work yard. Face it, and I'll lower the "
                              "cage. Three knocks is \"come get me.\" Two is \"I'm working on it.\""));
}

bool ride() {
    return ::dialog_ask(NPC_NONE, F("Step into the cage? Hale will work the winch."));
}

void descent_ready() {
    ::dialog_show(NPC_ALDEN, F("Ready, Hale!"));
    ::dialog_show(NPC_HALE, F("Hold the bars, and don't touch the chains! I mean it, they're "
                              "loud!"));
}

void descent_call() {
    ::dialog_show(NPC_ALDEN, F("Marit? Marit, your brother sent me!"));
}

void reunion_arrive() {
    ::dialog_show(NPC_MARIT, F("About time. I picked this lock ten minutes ago and have been "
                               "sitting here ever since."));
    ::dialog_show(NPC_ALDEN, F("Why not walk to the lift?"));
    ::dialog_show(NPC_MARIT, F("Because the goblins were in the way. I'm stubborn, not stupid."));
    ::dialog_show(NPC_ALDEN, F("They're not in the way now."));
    ::dialog_show(NPC_MARIT, F("So I heard. Come on, before their friends turn up."));
}

void reunion_meet() {
    ::dialog_show(NPC_HALE, F("Marit! You're alive!"));
    ::dialog_show(NPC_MARIT, F("Of course I'm alive. Did you work the winch properly, or did you "
                               "let go again?"));
    ::dialog_show(NPC_HALE, F("Define \"let go.\""));
}

void reward() {
    ::dialog_show(NPC_HALE, F("She's up, she's fed, and she's telling Brenna how the winch ought "
                              "to be run. I owe you more than words."));
    ::dialog_show(NPC_HALE, F("Take this apron. I wore it in the shaft until the goblins started "
                              "throwing things. It has seen worse than you."));
}

void thanks() {
    ::dialog_show(NPC_HALE, F("Marit said thank you. She has never said that before. I'm writing "
                              "down the date."));
}

} // namespace chains_below

namespace clear_the_mine {

bool offer() {
    ::dialog_show(NPC_BRENNA, F("Hey! You're not one of my crew. What are you doing here? Who "
                                "sent you?"));
    ::dialog_show(NPC_ALDEN, F("Nobody sent me! I just wanted to know what's going on here.... "
                               "The miners outside seem restless."));
    ::dialog_show(NPC_BRENNA, F("We've worked the old mine in the cliff for years. Good ore, if "
                                "we can get at it."));
    ::dialog_show(NPC_BRENNA, F("But recently, strange creatures have come up from the deep ores "
                                "and driven us out. I've never seen the like."));
    return ::dialog_ask(NPC_BRENNA, F("You look like you can fight. Will you clear them out of "
                                      "the mine?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll clear them out."));
    ::dialog_show(NPC_BRENNA, F("Bless you. The entrance is in the cliff just west of here."));
}

void decline() {
    ::dialog_show(NPC_BRENNA, F("Then keep clear of the mine. Come back if you change your mind."));
}

void waiting() {
    ::dialog_show(NPC_BRENNA, F("The mine is in the cliff just west of the dwelling. Our ore is "
                                "still down there with the creatures."));
}

void already_clear() {
    ::dialog_show(NPC_ALDEN, F("I've been in your mine already. I've defeated all of the "
                               "creatures."));
    ::dialog_show(NPC_BRENNA, F("All of them? Then my crew can go back to work!"));
}

void report() {
    ::dialog_show(NPC_ALDEN, F("The mine is clear, Brenna. The creatures are all gone."));
    ::dialog_show(NPC_BRENNA, F("Gone! Then my crew can go back to work. I can't thank you "
                                "enough."));
    ::dialog_show(NPC_BRENNA, F("Here, take something for your trouble."));
}

void wick() {
    ::dialog_show(NPC_BRENNA, F("And this is the best I own. It's a lantern wick that burns slow "
                                "and bright. Down a mine, it saves lives."));
}

void thanks() {
    ::dialog_show(NPC_BRENNA, F("The crew is back in the galleries. Thank you again."));
}

bool recruit_offer() {
    return ::dialog_ask(NPC_BRENNA, F("My crew can mind the mine. I'd like to find out what "
                                      "drove those creatures up from below. Have you room for me?"));
}

void recruit_full() {
    ::dialog_show(NPC_BRENNA, F("I'd like to travel with you, but you've a full crew. Come find "
                                "me if a place opens."));
}

void recruit_join() {
    ::dialog_show(NPC_BRENNA, F("I'll fetch my pick. It's good for more than breaking rock."));
}

void recruit_decline() {
    ::dialog_show(NPC_BRENNA, F("Fair enough. I'll be here if you change your mind."));
}

void tobin() {
    ::dialog_show(NPC_TOBIN, F("We can't work the seam with those things down there. The foreman "
                               "is inside the dwelling. Talk to her."));
}

void tobin_started() {
    ::dialog_show(NPC_TOBIN, F("So Foreman Brenna sent you. The entrance is in the cliff just "
                               "west of us."));
}

void tobin_clear() {
    ::dialog_show(NPC_TOBIN, F("Quiet again, down the mine. I'd forgotten how good that sounds."));
}

void hale() {
    ::dialog_show(NPC_HALE, F("We can't go in the mine any more... something came up out of "
                              "nowhere. Talk to the foreman inside the dwelling if you want."));
}

void hale_wheel() {
    ::dialog_show(NPC_HALE, F("That big wheel? Borrowed it from the mill. Promised to bring it "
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
    ::dialog_show(NPC_ULF, F("Mind the sparks. Hm. You're not from the Keep, and you're not here "
                             "for a horseshoe."));
    ::dialog_show(NPC_ALDEN, F("I'm traveling south. People tell me you're the best smith for a "
                               "day in any direction."));
    ::dialog_show(NPC_ULF, F("The only smith for a day in any direction, so that's no great "
                             "praise. And it's no good to me today either."));
    ::dialog_show(NPC_ULF, F("My iron comes out soft. It bends, it chips, it won't hold an edge "
                             "against what's crawling up out of the ground these days."));
    return ::dialog_ask(NPC_ULF, F("What I need is cold iron: ore from the deep seams, which has "
                                   "never seen the sun. The miners at the old quarry pulled some "
                                   "from the southern mine. Will you fetch me a sack?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll ask them."));
    ::dialog_show(NPC_ULF, F("Ask for Tobin. He keeps the ore sacks at the old quarry, west of "
                             "the road, back past the landslide. Tell him Ulf sent you. He owes "
                             "me for a hundred picks."));
}

void decline() {
    ::dialog_show(NPC_ULF, F("Then I'll go on making horseshoes. Come back if you change your "
                             "mind."));
}

void waiting() {
    ::dialog_show(NPC_ULF, F("Ask Tobin at the old quarry, west of the road, back past the "
                             "landslide. A sack of cold iron ore, mind. Dark, and heavy as a "
                             "grudge."));
}

void from_tobin() {
    ::dialog_show(NPC_ALDEN, F("Ulf sent me. He says you owe him for a hundred picks, and he "
                               "needs cold iron ore."));
    ::dialog_show(NPC_TOBIN, F("A hundred and four! That old thief. Well, we've a sack of the "
                               "deep seam's ore set aside, from before those things came up."));
    ::dialog_show(NPC_TOBIN, F("Dark, heavy, and it rings when you strike it. Take it to him, "
                               "and tell him we're square."));
}

void forge() {
    ::dialog_show(NPC_ULF, F("That's the stuff. It rings like a bell. Give me a moment at the "
                             "forge."));
}

void forged() {
    ::dialog_show(NPC_ULF, F("There. Look at that: the grain runs true. A fang of cold iron. It "
                             "will bite where nothing else will."));
    ::dialog_show(NPC_ULF, F("Take it. I'd rather it went with someone who is heading into "
                             "trouble than sit on my wall."));
}

void thanks() {
    ::dialog_show(NPC_ULF, F("Good work in the forge, and worth the wait. Cold iron, and an old "
                             "smith is useful again."));
    ::dialog_show(NPC_ULF, F("The wards were pinned with it, the Archive's books say, in the "
                             "days before the wall fell. Now I understand why."));
}

void farewell() {
    ::dialog_show(NPC_ULF, F("There's a fire in the forge again. Come back when you need an edge."));
}

bool iron_mail() {
    return ::dialog_ask(NPC_ULF, F("One more thing. There was cold iron left over, so I hammered "
                                   "it into a mail shirt: 54 G, and it's yours. Will you take it?"));
}

void iron_mail_sold() {
    ::dialog_show(NPC_ULF, F("Wear it snug. It's heavy, and forgives nothing, so it will forgive "
                             "you."));
}

void iron_mail_short() {
    ::dialog_show(NPC_ULF, F("I can't give it away. Come back with 54 G."));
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
    ::dialog_show(NPC_OSWIN, F("Matthias is inside, between the pews. Give him a moment. "
                               "Sometimes he's quite a long way away."));
}

void clue() {
    ::dialog_show(NPC_MATTHIAS, F("Malrec? We used to stay up all night trying to make a candle "
                                  "burn underwater."));
    ::dialog_show(NPC_ALDEN, F("Did it work?"));
    ::dialog_show(NPC_MATTHIAS, F("Once. We set the pond on fire."));
    ::dialog_show(NPC_MATTHIAS, F("He kept working after I went to bed. I'd hear his footsteps "
                                  "right under my pillow."));
    ::dialog_show(NPC_ALDEN, F("The dormitory has a cellar?"));
    ::dialog_show(NPC_MATTHIAS, F("No. Oh. That is odd."));
    ::dialog_show(NPC_MATTHIAS, F("Try the dormitory southwest of the church. His bed was the "
                                  "last on the right. Check the floor beside it."));
}

void search() {
    ::dialog_show(NPC_ALDEN, F("These scratches lead under the bed. One loose board and... "
                               "stairs!"));
}

void locked() {
    ::dialog_show(NPC_ALDEN, F("A crystal lock. I need to turn the mirrors to get the light over "
                               "here."));
}

void notebook() {
    ::dialog_show(NPC_ALDEN, F("Malrec's notebook. \"My Plan for World Domination.\""));
    ::dialog_show(NPC_ALDEN, F("\"Step one. Summon an enormous dragon.\" He's underlined "
                               "\"enormous\" six times."));
    ::dialog_show(NPC_ALDEN, F("There's a drawing of a castle on an island. Tall spires, a "
                               "wooden bridge..."));
    ::dialog_show(NPC_ALDEN, F("Four seals crossed out. And a much bigger fifth one. \"FIND THIS "
                               "ONE!\""));
    ::dialog_show(NPC_ALDEN, F("I'll show Anselm in the scriptorium. I should tell Matthias at "
                               "the church, too."));
}

void found() {
    ::dialog_show(NPC_ALDEN, F("I've got the notebook."));
}

bool recruit() {
    ::dialog_show(NPC_MATTHIAS, F("He used to draw those dragons in the margins of my books. I "
                                  "thought he just liked dragons."));
    ::dialog_show(NPC_MATTHIAS, F("I'd like to help put this right. I've been practicing a few "
                                  "spells of my own."));
    ::dialog_show(NPC_ALDEN, F("Are they safe?"));
    ::dialog_show(NPC_MATTHIAS, F("Considerably safer than Malrec's."));
    return ::dialog_ask(NPC_MATTHIAS, F("Shall I come with you?"));
}

void full() {
    ::dialog_show(NPC_MATTHIAS, F("I'd like to help. Come back to the pews when you've room for "
                                  "a spellcaster."));
}

void decline() {
    ::dialog_show(NPC_MATTHIAS, F("I'll be here. Now, where did I put that candle?"));
}

void join() {
    ::dialog_show(NPC_MATTHIAS, F("I'll bring the dry matches."));
}

void anselm() {
    ::dialog_show(NPC_ANSELM, F("Those spires! That's Venlor, the castle on the island to the "
                                "northeast. So that's where Malrec's hiding."));
    ::dialog_show(NPC_ALDEN, F("What about this last seal?"));
    ::dialog_show(NPC_ANSELM, F("He's still looking for it. If we get there first, we can stop "
                                "him breaking it."));
    ::dialog_show(NPC_ANSELM, F("The castle can wait. Ask Edda at the Stonehaven Archive for a "
                                "map of the five seals."));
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

} // namespace fallen_brother

namespace fifth_seal {

void rook() {
    ::dialog_show(NPC_ROOK, F("The bat's back."));
    ::dialog_show(NPC_ALDEN, F("The same one?"));
    ::dialog_show(NPC_ROOK, F("Well, I didn't get its name the first time."));
}

void maren() {
    ::dialog_show(NPC_MAREN, F("I've got slime in the storeroom. Take all the time you like. I'm "
                               "in no hurry to go back in there."));
}

void eliza() {
    ::dialog_show(NPC_ELIZA, F("I've nailed my bedroom window shut."));
    ::dialog_show(NPC_ALDEN, F("Another rat?"));
    ::dialog_show(NPC_ELIZA, F("No. This one knocked."));
}

void willa() {
    ::dialog_show(NPC_WILLA, F("I did it! I got up before the sun and followed that lantern all "
                               "the way to the mine."));
    ::dialog_show(NPC_ALDEN, F("Who was carrying it?"));
    ::dialog_show(NPC_WILLA, F("Sella. She caught me following her and made me carry it back. "
                               "She's down by the lake."));
}

void watch() {
    ::dialog_show(NPC_SELLA, F("Bram says you're looking for a way under the old mine."));
    ::dialog_show(NPC_ALDEN, F("I thought the miners closed it."));
    ::dialog_show(NPC_SELLA, F("They did. Things kept coming up at the end of the shift that "
                               "hadn't gone down at the start."));
    ::dialog_show(NPC_SELLA, F("My first morning on watch, they gave me a spear, a flask of oil, "
                               "and two orders. Keep the road clear. Keep both lights burning."));
    ::dialog_show(NPC_ALDEN, F("What happens if one goes out?"));
    ::dialog_show(NPC_SELLA, F("Well, lad, I'm eighty-three. Shall we find out?"));
    ::dialog_show(NPC_SELLA, F("Meet me at the mine, west of the village. Try the torch on the "
                               "right."));
}

void hint() {
    ::dialog_show(NPC_SELLA, F("The one on the right, lad. Give it a good tug."));
}

void shortcut() {
    ::dialog_show(NPC_SELLA, F("There you are. I've been keeping an eye on that light since I "
                               "saw the grass burn."));
    ::dialog_show(NPC_ALDEN, F("Is there a way down?"));
    ::dialog_show(NPC_SELLA, F("Stand back a bit."));
}

void latch() {
    ::dialog_show(NPC_SELLA, F("Lift the torch out of its bracket, and there's your catch."));
    ::dialog_show(NPC_ALDEN, F("Stairs! How far down do they go?"));
    ::dialog_show(NPC_SELLA, F("Far enough that Bram was a boy when I sent him down for a look."));
    ::dialog_show(NPC_ALDEN, F("How long was he down there?"));
    ::dialog_show(NPC_SELLA, F("About six seconds."));
}

void below() {
    ::dialog_show(NPC_SELLA, F("Mind the first step. The rest of them aren't much better."));
}

} // namespace fifth_seal

namespace giant_rat {

void greeting() {
    ::dialog_show(NPC_ELIZA, F("Alden! I've been looking for you everywhere! Please, I really "
                               "need your help!"));
}

void plea() {
    ::dialog_show(NPC_ELIZA, F("Alden... you have to help me! There's a giant rat inside my "
                               "home... bigger than anything I've ever seen! Please get rid of "
                               "it!"));
    ::dialog_show(NPC_ALDEN, F("A giant rat? Leave it to me."));
}

void thanks() {
    ::dialog_show(NPC_ELIZA, F("Thank you so much! I'll just wait here.... You're a much better "
                               "fighter than I am."));
}

void waiting() {
    ::dialog_show(NPC_ELIZA, F("I'll just wait here.... You're a much better fighter than I am."));
}

void sighting() {
    ::dialog_show(NPC_ALDEN, F("Wow! That must be the giant rat Eliza mentioned. I've never seen "
                               "a rat so big!"));
    ::dialog_show(NPC_ALDEN, F("I wonder how effective my fighting style would be against such a "
                               "beast...."));
}

void party_hint() {
    ::dialog_show(NPC_NONE, F("Press B to access the Party menu, which gives information on each "
                              "party member's classes, perks, equipment, and special abilities."));
}

void report() {
    ::dialog_show(NPC_ALDEN, F("The rat is gone, Eliza."));
    ::dialog_show(NPC_ELIZA, F("Oh, thank goodness! I knew you could do it."));
    ::dialog_show(NPC_ELIZA, F("Where on earth did a rat that size come from?"));
    ::dialog_show(NPC_ALDEN, F("I don't know. What have you been feeding it?"));
    ::dialog_show(NPC_ELIZA, F("Alden!"));
    ::dialog_show(NPC_ELIZA, F("I hope you didn't get too scratched up in the fight. Here, take "
                               "this potion, just in case."));
}

void advice() {
    ::dialog_show(NPC_ELIZA, F("You should tell Bram about this. He's been fretting over strange "
                               "creatures for days."));
}

void supplies_hint() {
    ::dialog_show(NPC_NONE, F("Press B to access the Supplies menu, where you can use potions "
                              "and other items to restore your party."));
}

void grateful() {
    ::dialog_show(NPC_ELIZA, F("Thank you again, Alden. That giant rat was really scary, but now "
                               "I can tend my garden in peace."));
    ::dialog_show(NPC_ELIZA, F("If you're ever worn out, Corwin lets rooms at the inn. Don't "
                               "push yourself too hard."));
}

} // namespace giant_rat

namespace go_home {

void waking() {
    ::dialog_show(NPC_ALDEN, F("Wow, I sure slept a while...."));
}

void which_way() {
    ::dialog_show(NPC_ALDEN, F("Now which way was home again?"));
}

void journal_hint() {
    ::dialog_show(NPC_NONE, F("Press B to pause the game and access your journal."));
}

void boulders() {
    ::dialog_show(NPC_ALDEN, F("Hey! Those boulders must have rolled while I slept. The way out "
                               "is blocked! Maybe I can push them back?"));
    ::dialog_show(NPC_NONE, F("Press A while facing something to interact with it."));
}

} // namespace go_home

namespace hollow_mountain {

void meeting() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Who dares interrupt the great Malrec?!"));
    ::dialog_show(NPC_ALDEN, F("I'm Alden."));
    ::dialog_show(NPC_HOODED_FIGURE, F("..."));
    ::dialog_show(NPC_HOODED_FIGURE, F("That was a rhetorical question."));
}

void triumph() {
    ::dialog_show(NPC_HOODED_FIGURE, F("YES! At last! My magnificent, terrible..."));
}

void disappointment() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Oh, for goodness' sake."));
}

void key() {
    ::dialog_show(NPC_ALDEN, F("There's something in the puddle."));
    ::dialog_show(NPC_ALDEN, F("A key! It's got Venlor's crest on it. Malrec must've dropped it."));
}

void escape() {
    ::dialog_show(NPC_ALDEN, F("They're heading up the rails! That's the way to the village!"));
}

void alarm() {
    ::dialog_show(NPC_ALDEN, F("Bram! There's a whole pack coming up from the mine!"));
    ::dialog_show(NPC_BRAM, F("How many?"));
    ::dialog_show(NPC_ALDEN, F("I counted twelve before I had to get out of the way."));
    ::dialog_show(NPC_BRAM, F("Right. I'll ring the bell. Get everyone indoors!"));
}

void hurry() {
    ::dialog_show(NPC_SELLA, F("Six seconds, lad. That's all it took them to get up those "
                               "stairs. Go warn Bram!"));
}

} // namespace hollow_mountain

namespace hungry_mirror {

bool offer() {
    ::dialog_show(NPC_PETRA, F("And I went in there anyway, to look at that old mirror. There "
                               "was a girl in the glass, so I waved at her."));
    ::dialog_show(NPC_PETRA, F("She waved back. Then my sandwich was gone."));
    return ::dialog_ask(NPC_PETRA, F("Will you go and look at the mirror for me?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll see who's in the glass."));
    ::dialog_show(NPC_PETRA, F("Bless you. It's on the north wall of the old house, by the "
                               "window. Don't bring a sandwich."));
}

void decline() {
    ::dialog_show(NPC_PETRA, F("Then I'll eat my lunch indoors, and keep my hands in my pockets."));
}

void waiting() {
    ::dialog_show(NPC_PETRA, F("The mirror is on the north wall of the old house, by the window. "
                               "Press up to it and say hello. Don't wave first."));
}

void ripple() {
    ::dialog_show(NPC_ALDEN, F("The glass ripples like water. Something inside is waving."));
    ::dialog_show(NPC_ALDEN, F("...I'd better wave back."));
}

void sandwich() {
    ::dialog_show(NPC_MIRRA, F("Oh! It worked. Nobody ever turns the mirrors the right way round."));
    ::dialog_show(NPC_MIRRA, F("I only wanted one bite. Then another. I am so sorry about the "
                               "sandwich."));
    ::dialog_show(NPC_MIRRA, F("Here. It has a bite out of it. Tell the lady the jam was lovely."));
    ::dialog_show(NPC_ALDEN, F("I'll tell her."));
}

void reward() {
    ::dialog_show(NPC_ALDEN, F("I found the girl in the glass. She said she was sorry, and gave "
                               "me this."));
    ::dialog_show(NPC_PETRA, F("With a bite out of it? Keep it. I couldn't."));
    ::dialog_show(NPC_PETRA, F("Take this instead. It's moonweave, and it has sat in my chest "
                               "for years, waiting for someone who walks about at night."));
}

void thanks() {
    ::dialog_show(NPC_PETRA, F("From now on I'll have my lunch indoors. The girl can have the "
                               "crusts."));
}

} // namespace hungry_mirror

namespace inn {

bool offer() {
    ::dialog_show(NPC_CORWIN, F("Welcome to the inn, traveler."));
    return ::dialog_ask(NPC_CORWIN, F("A room for the night is 10 gold. Would you like one?"));
}

void directions() {
    ::dialog_show(NPC_CORWIN, F("Thank you kindly. Yours is the only free room: the last one "
                                "down the hall, at the east end."));
}

void declined() {
    ::dialog_show(NPC_CORWIN, F("Another time, then."));
}

void short_of_gold() {
    ::dialog_show(NPC_CORWIN, F("I'm afraid that isn't quite enough. A room is 10 gold."));
}

void reserved() {
    ::dialog_show(NPC_CORWIN, F("Your room is waiting: the last one down the hall, at the east "
                                "end. Get some rest."));
}

void unpaid() {
    ::dialog_show(NPC_ALDEN, F("I should pay Corwin for a room before I use a bed here."));
}

void taken() {
    ::dialog_show(NPC_ALDEN, F("Someone else is staying here. I'd better leave their bed alone."));
}

void rested() {
    ::dialog_show(NPC_ALDEN, F("Ahh... that's much better. We're all rested up."));
}

void isolde() {
    ::dialog_show(NPC_ISOLDE, F("I only meant to stay one night. Then the bridge closed, and "
                                "here I still am."));
}

void isolde_open() {
    ::dialog_show(NPC_ISOLDE, F("I hear the bridge is open again. With creatures like that "
                                "about, I'm in no hurry to cross it."));
}

void fenn() {
    ::dialog_show(NPC_FENN, F("I can't settle. I walked all day to get here, and my feet haven't "
                              "heard that we've stopped."));
}

void fenn_coat() {
    ::dialog_show(NPC_FENN, F("That coat in the hall? I wore it here. Come winter, whoever walks "
                              "farthest gets it next."));
    ::dialog_show(NPC_FENN, F("Me? I sleep in my leather jerkin. It adds 3 to my maximum HP, but "
                              "it's the rest that fills them."));
}

void odile() {
    ::dialog_show(NPC_ODILE, F("I came to study old writing. My books speak of a shrine to the "
                               "study of magic somewhere near this village."));
    ::dialog_show(NPC_ODILE, F("If its inscriptions survive, I doubt ordinary light would show "
                               "them."));
}

} // namespace inn

namespace inscription_shrine {

void lantern() {
    ::dialog_show(NPC_ALDEN, F("A magic lantern.... Wait, what's happening?"));
    ::dialog_show(NPC_NONE, F("Magical light swirls around you!"));
}

} // namespace inscription_shrine

namespace last_crossing {

void orders() {
    ::dialog_show(NPC_BRAM, F("Alden! Rook ran into the barn. There's a bat the size of a pony "
                              "in the lane."));
    ::dialog_show(NPC_ALDEN, F("I know whose bat that is."));
    ::dialog_show(NPC_BRAM, F("Get it out of the way and get them to the inn!"));
}

void find() {
    ::dialog_show(NPC_BRAM, F("The lane's clear. Try the barn. If I know Rook, they'll be behind "
                              "the crates."));
}

void shelter() {
    ::dialog_show(NPC_ELIZA, F("Four families in my front room and six children in my bed."));
    ::dialog_show(NPC_ALDEN, F("Where are you sleeping?"));
    ::dialog_show(NPC_ELIZA, F("Alden, there's a mushroom trying to get in through the chimney. "
                               "Nobody's sleeping."));
}

void beds() {
    ::dialog_show(NPC_CORWIN, F("I've put the mattresses on the floor. Anyone who can walk gets "
                                "a blanket. Anyone who can't gets my bed."));
}

void hidden() {
    ::dialog_show(NPC_ROOK, F("Shut the door! It'll see us!"));
    ::dialog_show(NPC_ALDEN, F("Stay down. I'll clear the lane."));
}

void found() {
    ::dialog_show(NPC_ALDEN, F("Rook? You can come out. The bat's gone."));
    ::dialog_show(NPC_ROOK, F("Did you see it?"));
    ::dialog_show(NPC_ALDEN, F("Everybody saw it."));
    ::dialog_show(NPC_ROOK, F("Even Bram?"));
    ::dialog_show(NPC_ALDEN, F("Bram rang a bell."));
    ::dialog_show(NPC_ROOK, F("I've been telling him about that bat for weeks."));
    ::dialog_show(NPC_ALDEN, F("Tell him later. Straight to the inn, now. I'll meet him at the "
                               "bridge."));
}

void safe() {
    ::dialog_show(NPC_ROOK, F("Corwin's given me a blanket. I'm keeping it over my head for a "
                              "bit."));
}

void thanks() {
    ::dialog_show(NPC_ROOK, F("Bram says he's sorry he didn't believe me about the bat."));
    ::dialog_show(NPC_ALDEN, F("Good."));
    ::dialog_show(NPC_ROOK, F("Now, about that second bat."));
}

void pledge() {
    ::dialog_show(NPC_BRAM, F("First time you came down this road, I told you to turn around."));
    ::dialog_show(NPC_ALDEN, F("I remember."));
    ::dialog_show(NPC_BRAM, F("Today I'm asking you to stand here with me."));
}

void inn_open() {
    ::dialog_show(NPC_BRAM, F("There's a goblin heading for the inn. Tell Brenna when you've "
                              "cleared the southern mine and her crew can block the lane."));
}

void inn_guarded() {
    ::dialog_show(NPC_BRAM, F("You cleared the mine. Brenna's crew can spare the timber to stop "
                              "that goblin at the inn."));
}

void pond_open() {
    ::dialog_show(NPC_BRAM, F("A slime's coming round the pond. Once Jory's out of the sunken "
                              "hall, tell Nessa he's safe. Then he can net it for us."));
}

void pond_guarded() {
    ::dialog_show(NPC_BRAM, F("Nessa says you got Jory home. He's got a net ready for that slime "
                              "by the pond."));
}

void duel() {
    ::dialog_show(NPC_BRAM, F("Beat Voss in a duel in Stonehaven and he'll take the next watch. "
                              "We'll all be back to full strength for the next fight."));
}

void relief() {
    ::dialog_show(NPC_BRAM, F("Voss says anyone who can beat him deserves a rest. He'll take the "
                              "next watch so we're all back to full strength."));
}

void smith_offer() {
    ::dialog_show(NPC_BRAM, F("Help Ulf in Stonehaven forge that cold iron fang and he'll send "
                              "medicine for us after the first fight."));
}

void smith_ready() {
    ::dialog_show(NPC_BRAM, F("Ulf sent a parcel for helping him forge that fang. Says to open "
                              "it after the first fight."));
}

bool defend() {
    return ::dialog_ask(NPC_BRAM, F("That brute and the snake are ours either way. Ready to "
                                    "stand with me?"));
}

void east_open() {
    ::dialog_show(NPC_BRAM, F("A giant bat's coming in from the east. Finish Tamsin's bridge and "
                              "Pell can get here in time to take it off our hands."));
}

void east_guarded() {
    ::dialog_show(NPC_BRAM, F("Thanks to that bridge you built with Tamsin, Pell can get here in "
                              "time to stop the bat. That leaves us the giant."));
}

void wait() {
    ::dialog_show(NPC_BRAM, F("Go on, then. I'll stay here till you're ready."));
}

void pell() {
    ::dialog_show(NPC_PELL, F("Stonehaven watch! Take the east road!"));
    ::dialog_show(NPC_BRAM, F("Thank goodness! Tell your sister that bridge was worth every nail."));
}

void miners() {
    ::dialog_show(NPC_BRENNA, F("Put the long beams across the lane to the inn. Wedge the little "
                                "ones underneath."));
    ::dialog_show(NPC_BRAM, F("Will that hold?"));
    ::dialog_show(NPC_BRENNA, F("It held up a mountain."));
}

void pond() {
    ::dialog_show(NPC_JORY, F("Bram! Two wakes on the pond, coming round behind us!"));
    ::dialog_show(NPC_BRAM, F("Get a net across the shallows!"));
}

void watch() {
    ::dialog_show(NPC_VOSS, F("You two, take the watch. Everyone who's hurt goes indoors. If you "
                              "can argue with me, you can walk."));
}

void charge() {
    ::dialog_show(NPC_BRAM, F("Let them crowd onto the planks. They can't all get at us at once."));
}

void rumble() {
    ::dialog_show(NPC_ALDEN, F("Why's the bridge still shaking?"));
    ::dialog_show(NPC_BRAM, F("Look up the road."));
    ::dialog_show(NPC_ALDEN, F("Is that a hill?"));
    ::dialog_show(NPC_BRAM, F("It was a lot farther away a minute ago."));
}

void supplies() {
    ::dialog_show(NPC_BRAM, F("Here's Ulf's parcel. Two potions, a revive, and a note."));
    ::dialog_show(NPC_ALDEN, F("\"Try ducking.\""));
}

void aid() {
    ::dialog_show(NPC_VOSS, F("Fresh watch is here. Get yourselves patched up."));
}

bool ready() {
    return ::dialog_ask(NPC_BRAM, F("One stone giant. One perfectly good bridge. Shall we try to "
                                    "keep the bridge?"));
}

void late() {
    ::dialog_show(NPC_PELL, F("Stonehaven watch, reporting for duty!"));
    ::dialog_show(NPC_BRAM, F("You're late."));
    ::dialog_show(NPC_PELL, F("We ran all the way round by the quarry!"));
    ::dialog_show(NPC_BRAM, F("Good. You'll be warmed up for clearing the road."));
}

void held() {
    ::dialog_show(NPC_ALDEN, F("Are you all right?"));
    ::dialog_show(NPC_BRAM, F("Ask me when I've stopped shaking."));
    ::dialog_show(NPC_BRAM, F("Edda's here. She's on the north bank, waving a book at us."));
}

void bank() {
    ::dialog_show(NPC_BRAM, F("Go on. Edda's waiting just up the road."));
}

void quiet() {
    ::dialog_show(NPC_BRAM, F("First time in years I've been pleased to see an empty road."));
}

void notebook() {
    ::dialog_show(NPC_EDDA, F("I found it! Look at the bottom of the page."));
    ::dialog_show(NPC_ALDEN, F("A drawing of Malrec riding a dragon?"));
    ::dialog_show(NPC_EDDA, F("The other page."));
    ::dialog_show(NPC_EDDA, F("A rat, a bat, a giant. Different spells, but every one starts in "
                              "the same circle. It's on the floor of his chamber at Venlor."));
    ::dialog_show(NPC_ALDEN, F("So if I break the circle..."));
    ::dialog_show(NPC_EDDA, F("He can't summon so much as a flea. The trouble is getting into "
                              "the keep."));
    ::dialog_show(NPC_ALDEN, F("Will this do?"));
    ::dialog_show(NPC_EDDA, F("Where did you get his key?"));
    ::dialog_show(NPC_ALDEN, F("It was in a puddle."));
    ::dialog_show(NPC_EDDA, F("I'm going to leave that bit out of the history."));
}

} // namespace last_crossing

namespace lost_explorer {

void barn() {
    ::dialog_show(NPC_NESSA, F("Oh! Forgive me. I can't stand still today."));
}

void call() {
    ::dialog_show(NPC_NESSA, F("Wait! Please, wait a moment!"));
}

void returned() {
    ::dialog_show(NPC_NESSA, F("You went south of the river and came back safe. You might be "
                               "just who I need."));
}

void request() {
    ::dialog_show(NPC_NESSA, F("My friend Jory is an adventurer. He's always off exploring "
                               "around the village."));
    ::dialog_show(NPC_NESSA, F("He crossed the southern bridge before the creatures started to "
                               "appear, and he hasn't come back."));
    ::dialog_show(NPC_NESSA, F("Will you find him? Please."));
    ::dialog_show(NPC_ALDEN, F("I'll find him."));
    ::dialog_show(NPC_NESSA, F("Thank you. He talked about some fallen stones south of the "
                               "river, not far from the road to the old watchtower."));
}

void waiting() {
    ::dialog_show(NPC_NESSA, F("Any sign of Jory? He talked about fallen stones south of the "
                               "river."));
}

void report() {
    ::dialog_show(NPC_ALDEN, F("I found Jory. He was shut in a cell under those fallen stones, "
                               "but he's safe now."));
    ::dialog_show(NPC_NESSA, F("He's alive! Oh, thank you. I've hardly slept."));
    ::dialog_show(NPC_NESSA, F("Here. It isn't much, but you've earned it."));
}

void farewell() {
    ::dialog_show(NPC_NESSA, F("Jory's safe, and that's what matters. Thank you again."));
}

void bars() {
    ::dialog_show(NPC_JORY, F("Hello? Someone's there! I'm Jory. The bars came down behind me."));
    ::dialog_show(NPC_JORY, F("Those nine plates must work them. I couldn't try them from in "
                              "here."));
}

void freed() {
    ::dialog_show(NPC_JORY, F("The bars! You've done it! Hold on, I'm coming out."));
}

void thanks() {
    ::dialog_show(NPC_JORY, F("I thought I'd grow old in that cell. Thank you. I'm Jory."));
    ::dialog_show(NPC_ALDEN, F("I'm Alden. Nessa sent me to find you."));
    ::dialog_show(NPC_JORY, F("Nessa! Of course she did. I came down to map this place, and the "
                              "gate dropped behind me."));
    ::dialog_show(NPC_JORY, F("There's a chest in the cell. Take what's in it; you've earned it."));
    ::dialog_show(NPC_JORY, F("You got past the stones, the spiders, and that light. You're a "
                              "far better adventurer than I am."));
}

bool offer() {
    return ::dialog_ask(NPC_JORY, F("I'm handy with a bow, and quick on my feet. Will you let me "
                                    "come with you?"));
}

void full() {
    ::dialog_show(NPC_JORY, F("I'd travel with you, but your company is full. Find me at home if "
                              "a place opens."));
}

void join() {
    ::dialog_show(NPC_JORY, F("Wonderful. Lead the way, and I'll watch your back."));
}

void decline() {
    ::dialog_show(NPC_JORY, F("I understand. I'll head home to the village. Come find me if you "
                              "change your mind."));
}

void leaving() {
    ::dialog_show(NPC_JORY, F("Go on. I know the way out now. Come see me at home."));
}

void home() {
    ::dialog_show(NPC_JORY, F("Good to see you! I've had enough of cells, but not of exploring."));
}

} // namespace lost_explorer

namespace madness {

void treasure() {
    ::dialog_show(NPC_ALDEN, F("One gold piece. And a crown the size of a washbasin."));
    ::dialog_show(NPC_ALDEN, F("It's nailed to the cushion."));
}

void aligned() {
    ::dialog_show(NPC_ALDEN, F("That one's looking at the throne."));
}

void opened() {
    ::dialog_show(NPC_ALDEN, F("There. Three people who think Malrec should be king. All of them "
                               "Malrec."));
}

void cleared() {
    ::dialog_show(NPC_ALDEN, F("The bars are up. What's that scratching downstairs?"));
}

void missing() {
    ::dialog_show(NPC_ALDEN, F("That cage says \"DRAGONS\"."));
    ::dialog_show(NPC_ALDEN, F("It's empty. Good."));
}

void challenge() {
    ::dialog_show(NPC_HOODED_FIGURE, F("You again?!"));
    ::dialog_show(NPC_ALDEN, F("You've caused enough trouble, Malrec."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Trouble? TROUBLE?!"));
    ::dialog_show(NPC_HOODED_FIGURE, F("I am on the verge of conquering the entire world!"));
    ::dialog_show(NPC_ALDEN, F("You haven't even conquered my village."));
    ::dialog_show(NPC_HOODED_FIGURE, F("..."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Get him!"));
}

void again() {
    ::dialog_show(NPC_HOODED_FIGURE, F("I have an endless supply of monsters!"));
    ::dialog_show(NPC_ALDEN, F("You've got your finger in the book to keep your place."));
    ::dialog_show(NPC_HOODED_FIGURE, F("It's a very long book."));
}

void myself() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Fine! I'll do it myself!"));
    ::dialog_show(NPC_ALDEN, F("That's the first sensible thing you've said."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Try hitting me when I'm over HERE!"));
}

void underline() {
    ::dialog_show(NPC_HOODED_FIGURE, F("One last spell."));
    ::dialog_show(NPC_ALDEN, F("You've underlined that one."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Seven times."));
}

void triumph() {
    ::dialog_show(NPC_HOODED_FIGURE, F("A DRAGON! I DID IT!"));
    ::dialog_show(NPC_HOODED_FIGURE, F("Now, my magnificent beast! Destroy my enemies!"));
}

void wrong_way() {
    ::dialog_show(NPC_HOODED_FIGURE, F("...I'm over here. He's over there."));
    ::dialog_show(NPC_HOODED_FIGURE, F("Oh, dear."));
}

void angry() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Oh, dear."));
    ::dialog_show(NPC_ALDEN, F("What?"));
    ::dialog_show(NPC_HOODED_FIGURE, F("He's stopped playing."));
}

void pause() {
    ::dialog_show(NPC_ALDEN, F("He's turning the page. I've got a moment to catch my breath."));
}

void fallen() {
    ::dialog_show(NPC_ALDEN, F("Malrec? Put the book down."));
}

void victory() {
    ::dialog_show(NPC_ALDEN, F("That was a dragon."));
    ::dialog_show(NPC_HOODED_FIGURE, F("A rather good one, too."));
    ::dialog_show(NPC_ALDEN, F("Stay there. I'm breaking that circle."));
}

void quiet() {
    ::dialog_show(NPC_ALDEN, F("There."));
    ::dialog_show(NPC_HOODED_FIGURE, F("..."));
    ::dialog_show(NPC_ALDEN, F("Hear that?"));
    ::dialog_show(NPC_HOODED_FIGURE, F("I can't hear anything."));
    ::dialog_show(NPC_ALDEN, F("Exactly."));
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
    ::dialog_show(NPC_ALDEN, F("You're going back to the abbey. Gilbert's got a list of jobs for "
                               "you."));
    ::dialog_show(NPC_HOODED_FIGURE, F("How long is it?"));
    ::dialog_show(NPC_ALDEN, F("He had to borrow a second roll of paper."));
}

void prison() {
    ::dialog_show(NPC_ALDEN, F("Stonehaven. There's a cell under the Keep with your name on it."));
    ::dialog_show(NPC_HOODED_FIGURE, F("I shall write a letter of complaint."));
    ::dialog_show(NPC_ALDEN, F("You'll have time."));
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

} // namespace madness

namespace missing_watchman {

void send() {
    ::dialog_show(NPC_BRAM, F("I sent Garrick the watchman to look into sightings like these."));
    ::dialog_show(NPC_BRAM, F("He left for the old watchtower beyond the river, but he hasn't "
                              "come back yet."));
    ::dialog_show(NPC_BRAM, F("I see that you can handle yourself against these creatures, so "
                              "I'm asking you: please find Garrick. I'll stand aside and let you "
                              "cross."));
    ::dialog_show(NPC_ALDEN, F("I'll find him."));
}

void bridge_open() {
    ::dialog_show(NPC_BRAM, F("Follow the south road; the old watchtower isn't far."));
    ::dialog_show(NPC_BRAM, F("We villagers aren't warriors, but if you've found any old armor "
                              "or weapons, I suggest you use them."));
}

void waiting() {
    ::dialog_show(NPC_BRAM, F("Garrick went to the old watchtower, a short way down the south "
                              "road. Please find him."));
}

void found() {
    ::dialog_show(NPC_GARRICK, F("Who's there? Oh, thank goodness. Did Bram send you?"));
    ::dialog_show(NPC_ALDEN, F("Yes, Bram sent me. My name's Alden. You must be Garrick; are you "
                               "hurt?"));
    ::dialog_show(NPC_GARRICK, F("Yeah, I got clawed up bad. I came to look into the sightings, "
                                 "but... well, they're everywhere! They closed in around the "
                                 "tower."));
    ::dialog_show(NPC_GARRICK, F("Whenever I try to slip away, they're on me again. A walking "
                                 "skeleton and a giant bat! What infernal magic is this?"));
    ::dialog_show(NPC_ALDEN, F("Stay here. I'll deal with them."));
}

void found_clear() {
    ::dialog_show(NPC_GARRICK, F("Who's there? Oh, thank goodness. Did Bram send you? Was that "
                                 "you fighting outside?"));
    ::dialog_show(NPC_ALDEN, F("Yes, Bram sent me. Those creatures around the tower are gone. My "
                               "name's Alden. You must be Garrick; are you hurt?"));
    ::dialog_show(NPC_GARRICK, F("Yeah, I got clawed up bad. I owe you my life, Alden. With my "
                                 "injuries, I couldn't get past them."));
}

void still_there() {
    ::dialog_show(NPC_GARRICK, F("I've seen some strange things on watch, but I've never seen a "
                                 "skeleton walk around without anyone inside it."));
    ::dialog_show(NPC_GARRICK, F("Use my cot if you need to rest first."));
}

void cleared() {
    ::dialog_show(NPC_ALDEN, F("That's the last of them. I should tell Garrick it's safe to "
                               "leave."));
}

void cleared_unmet() {
    ::dialog_show(NPC_ALDEN, F("Those creatures were circling the old tower. Someone might be "
                               "inside."));
}

void lead() {
    ::dialog_show(NPC_GARRICK, F("They're gone.... Well done. Before we head back to the "
                                 "village, there's something you need to see."));
    ::dialog_show(NPC_GARRICK, F("East of here is a ruin. I saw those things appear there out of "
                                 "thin air. Follow me and I'll show you."));
}

void walking() {
    ::dialog_show(NPC_GARRICK, F("The ruin isn't far. Stay close."));
}

void flash() {
    ::dialog_show(NPC_GARRICK, F("This is where I saw them. There was a flash of light, and "
                                 "then..."));
}

void slime() {
    ::dialog_show(NPC_GARRICK, F("...that."));
}

void ruins() {
    ::dialog_show(NPC_ALDEN, F("Look, a mark is burned into the ground. It's just like the one "
                               "in the clearing west of the village!"));
    ::dialog_show(NPC_GARRICK, F("That's how they get here! I've seen stones like these all over "
                                 "the region."));
    ::dialog_show(NPC_GARRICK, F("Bram needs to hear this. We need to go back now."));
}

void at_bridge() {
    ::dialog_show(NPC_GARRICK, F("Go on, tell Bram what you saw. I'll back you up."));
}

void report() {
    ::dialog_show(NPC_BRAM, F("Garrick told me what you found. Creatures stepping out of thin "
                              "air, and the same marks burned into the ground."));
    ::dialog_show(NPC_BRAM, F("These aren't just overgrown animals, are they? Some far worse "
                              "magic is involved."));
    ::dialog_show(NPC_GARRICK, F("There are monuments like that ruin all over, Bram. Someone in "
                                 "a neighboring settlement may know more. Stonehaven, southeast "
                                 "along the south road, is the nearest town."));
    ::dialog_show(NPC_BRAM, F("Then that's where to look. For now, you've both earned a rest. "
                              "Take this, Alden."));
}

void report_leave() {
    ::dialog_show(NPC_GARRICK, F("I'm going home to patch up this leg. Come by if you'd like "
                                 "some company."));
    ::dialog_show(NPC_GARRICK, F("The key to my locker at the tower is in the lock. There are "
                                 "brass knuckles inside. They're no use to a man with a bad leg, "
                                 "so take them."));
}

void home() {
    ::dialog_show(NPC_GARRICK, F("My leg's mending well. Those marks still bother me, though."));
    ::dialog_show(NPC_GARRICK, F("Old monuments like that ruin stand all over the region. "
                                 "Someone in Stonehaven, southeast along the south road, may "
                                 "know what they are."));
}

void carried_home() {
    ::dialog_show(NPC_GARRICK, F("Those tracks at the camp are mine. A little lad fell asleep on "
                                 "my shoulder as I carried him home."));
    ::dialog_show(NPC_GARRICK, F("He woke up just long enough to ask if his horse could stay and "
                                 "keep watch."));
}

bool offer() {
    return ::dialog_ask(NPC_GARRICK, F("Want me to come along and help you find out?"));
}

void join() {
    ::dialog_show(NPC_GARRICK, F("Good. Let's get to the bottom of this."));
}

void decline() {
    ::dialog_show(NPC_GARRICK, F("As you like. You know where to find me."));
}

void farewell() {
    ::dialog_show(NPC_BRAM, F("I'll watch over the village. If you learn anything about those "
                              "marks, come and tell me."));
}

void rest() {
    ::dialog_show(NPC_ALDEN, F("A short rest on Garrick's cot will do me good."));
}

void rested() {
    ::dialog_show(NPC_ALDEN, F("Much better. All rested up."));
}

} // namespace missing_watchman

namespace moon_hunt {

bool ask() {
    ::dialog_show(NPC_ISOLDE, F("Do you hear that? A hunting horn, out on the south road. No "
                                "hunter blows a horn that badly."));
    ::dialog_show(NPC_ISOLDE, F("That's a merchant. He's shouting prices at something with teeth."));
    return ::dialog_ask(NPC_ISOLDE, F("There are torn pennants all down the road to his wagon. "
                                      "Will you go and see?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll go and see."));
    ::dialog_show(NPC_ISOLDE, F("Follow the pennants south from the fork. Whatever you do, don't "
                                "haggle."));
}

void decline() {
    ::dialog_show(NPC_ISOLDE, F("Somebody should. The horn will go on until someone listens, or "
                                "the wolves get hoarse."));
}

void waiting() {
    ::dialog_show(NPC_ISOLDE, F("The pennants start at the fork, south of the bridge, and the "
                                "shouting is easy to follow."));
}

void prices() {
    ::dialog_show(NPC_DUNN, F("Six for the lot, and not a copper less!"));
    ::dialog_show(NPC_DUNN, F("Did you hear that? It's an excellent offer, and they won't even "
                              "look at it."));
    ::dialog_show(NPC_ALDEN, F("They're wolves."));
    ::dialog_show(NPC_DUNN, F("Then they have no taste. Would you mind discussing it with them?"));
}

void thanks() {
    ::dialog_show(NPC_DUNN, F("You... did you just... they've gone. And I'm down, if you're "
                              "wondering. I climbed down while you fought. It took three tries."));
    ::dialog_show(NPC_DUNN, F("Ten gold, and don't spend it all in one town. One of my carriers "
                              "will run on to the inn and tell them I'm alive."));
    ::dialog_show(NPC_DUNN, F("My hall in Stonehaven is open to you. Say my name, and mind the "
                              "prices."));
}

void knife() {
    ::dialog_show(NPC_ISOLDE, F("Dunn's carrier came through an hour ago. He was out of breath, "
                                "and out of sandwiches, and full of your name."));
    ::dialog_show(NPC_ISOLDE, F("You've earned this. It's a pathfinder's knife, for stepping out "
                                "of cover with some manners."));
}

void knife_again() {
    ::dialog_show(NPC_ISOLDE, F("The road's quieter since the horn stopped. I miss it already."));
}

void shawl() {
    ::dialog_show(NPC_ISOLDE, F("Garrick's home? Then you've done more for this town than the "
                                "bridge ever did."));
    ::dialog_show(NPC_ISOLDE, F("Here. It's my spare blanket, and it is warmer than it looks."));
}

void ribbon() {
    ::dialog_show(NPC_FENN, F("That was my cousin's wagon you saved. He's the one who blew the "
                              "horn, and he's never been so loud, or so late."));
    ::dialog_show(NPC_FENN, F("Here. They tie these on whoever walks home. It's yours."));
}

void ribbon_again() {
    ::dialog_show(NPC_FENN, F("My cousin says he'll stand you a drink. I told him it'd be a very "
                              "small drink."));
}

void hall() {
    ::dialog_show(NPC_DUNN, F("Welcome to the carriers' hall. We carry anything, to anyone, for "
                              "a fee. Mostly for a fee."));
}

void totem() {
    ::dialog_show(NPC_DUNN, F("Before I forget. The carriers have a rule: whoever sees a wagon "
                              "home gets one of these. It's been round every town I've ever sold "
                              "in."));
}

bool boots() {
    return ::dialog_ask(NPC_DUNN, F("And I'll let a pair of road boots go for 48 G, which is "
                                    "nearly what I paid. Will you take them?"));
}

void boots_sold() {
    ::dialog_show(NPC_DUNN, F("There you go. They've walked further than you have, and they know "
                              "a few shortcuts."));
}

void boots_short() {
    ::dialog_show(NPC_DUNN, F("Come back with 48 G. I don't haggle, which is the first time I've "
                              "said that."));
}

void boots_declined() {
    ::dialog_show(NPC_DUNN, F("They're on the shelf when you want them."));
}

void hall_again() {
    ::dialog_show(NPC_DUNN, F("Anything else? No? Then I'll go back to shouting at the ledger."));
}

bool recruit_offer() {
    return ::dialog_ask(NPC_ISOLDE, F("The horn has stopped and the bridge is open. I plan the "
                                      "way out before the way in. Shall I come along?"));
}

void recruit_full() {
    ::dialog_show(NPC_ISOLDE, F("I'd come, but your party is full. I'm in the first room down "
                                "the hall at the west end of the inn. Ask again when there's a "
                                "place."));
}

void recruit_join() {
    ::dialog_show(NPC_ISOLDE, F("Good. I've already found three ways out of this inn."));
}

void recruit_decline() {
    ::dialog_show(NPC_ISOLDE, F("Suit yourself. I'll be in the first room down the hall, with "
                                "the door ajar."));
}

void fenn_travels() {
    ::dialog_show(NPC_FENN, F("Isolde went with you? She counted the doors on her first night, "
                              "and the windows. I think she'll like a road."));
}

void unmarked_stop() {
    ::dialog_show(NPC_ISOLDE, F("Dunn, your route board lists every stop but one. There's a peg "
                                "with no name."));
    ::dialog_show(NPC_DUNN, F("That's the unmarked stop. It's where the wagon goes when a "
                              "customer wants a refund."));
    ::dialog_show(NPC_ISOLDE, F("Good. A hall should have one exit that doesn't ask questions."));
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

namespace reader_of_marks {

void start() {
    ::dialog_show(NPC_BRAM, F("Stonehaven lies southeast of here, at the far end of the south "
                              "road. Ask there who can make sense of these marks."));
    ::dialog_show(NPC_BRAM, F("Somebody there must read old writing, or know who does. Go "
                              "carefully, and come back if you find nothing."));
}

void odile() {
    ::dialog_show(NPC_ALDEN, F("Odile, a neighbor in Stonehaven said you read old writing. I "
                               "need to know what burned rings and a pointed figure mean."));
    ::dialog_show(NPC_ODILE, F("Rings and a pointed figure? Those are wards, or what is left of "
                               "them. I have seen the like only in a register, in Stonehaven."));
    ::dialog_show(NPC_ODILE, F("The Register of Wards is in the Archive, on the east bank of the "
                               "river. Its keeper is Edda, and she reads that hand better than "
                               "anyone I know."));
    ::dialog_show(NPC_ODILE, F("Tell her I sent you. And mind where you go, Alden. Wards are "
                               "drawn for a reason."));
}

void joss() {
    ::dialog_show(NPC_JOSS, F("Rings burned into the grass? My horses shy at one on the east "
                              "road."));
    ::dialog_show(NPC_JOSS, F("Ask Edda at the Archive. I cart her books across the river to the "
                              "east bank."));
}

void hesper() {
    ::dialog_show(NPC_HESPER, F("Burned marks? Edda keeps the old books in the Archive. Cross "
                                "the river and look for the sign."));
}

void lowen() {
    ::dialog_show(NPC_LOWEN, F("One of those burned rings turned my flock off the east meadow, "
                               "and they would not go back."));
    ::dialog_show(NPC_LOWEN, F("I told Edda about it. She keeps a book of those rings at the "
                               "Archive, east of the river."));
}

void pell() {
    ::dialog_show(NPC_PELL, F("I carry the post across the river, and Odile's letters from the "
                              "village inn pass through my hands."));
    ::dialog_show(NPC_PELL, F("She writes to the Archive, so she must know old writing. Ask her "
                              "about your marks."));
}

void dara() {
    ::dialog_show(NPC_DARA, F("Burned marks? The Town Hall has put up a notice about them, on "
                              "the council table."));
    ::dialog_show(NPC_DARA, F("The Archive keeps the register of old wards, east of the river. "
                              "Edda keeps it, and nobody else in town reads that hand."));
}

void corin() {
    ::dialog_show(NPC_CORIN, F("Burned rings, in the meadow? The Archive keeps the old registers "
                               "of marks and wards, if anyone does."));
    ::dialog_show(NPC_CORIN, F("Ask Edda, over the east bridge. Tell her I sent you, and mind "
                               "you touch nothing."));
}

} // namespace reader_of_marks

namespace rubbings {

void greeting() {
    ::dialog_show(NPC_EDDA, F("Quiet, please. Hm. You smell of smoke and a long road. What "
                              "brings a traveler to the Archive?"));
    ::dialog_show(NPC_ALDEN, F("I'm looking for anyone who can tell me what the burned marks in "
                               "the ground are. Rings, a pointed figure, small symbols. "
                               "Creatures step out of them."));
}

bool offer() {
    ::dialog_show(NPC_EDDA, F("Marks. Yes. The Register of Wards has drawings like that, though "
                              "the damp has eaten most of them. I can't judge a ring from a "
                              "description, though. A ring drawn a hair off is another ring."));
    return ::dialog_ask(NPC_EDDA, F("I have paper and charcoal. Press the paper to a burn and "
                                    "rub, the way you would copy a gravestone. Four marks, no "
                                    "fewer; one alone proves nothing. Will you bring me copies?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll bring you copies."));
    ::dialog_show(NPC_EDDA, F("Good. You know the one in the ruin by the watchtower. Look for "
                              "the others by the great oak in the southern lowlands, on the "
                              "terrace above the quarry's river, and in the meadow east of the "
                              "road, north of town."));
    ::dialog_show(NPC_EDDA, F("Stand on a burn, lay the paper flat and rub until the charcoal "
                              "takes. Keep your shadow off it. And be careful: whatever burned "
                              "those has not finished with them."));
}

void decline() {
    ::dialog_show(NPC_EDDA, F("Then you will go on guessing. Come back when you want an answer "
                              "more than you want a rest."));
}

void waiting() {
    ::dialog_show(NPC_EDDA, F("Four copies, mind: the ruin, the great oak, the quarry's terrace "
                              "and the meadow north of here. Copies, not memories."));
}

void reading() {
    ::dialog_show(NPC_ALDEN, F("I have all four."));
    ::dialog_show(NPC_EDDA, F("Let me see. Hm. Hold the corner while I fetch the register."));
    ::dialog_show(NPC_EDDA, F("These are seals. Old magic, meant to keep monsters out of our "
                              "world."));
    ::dialog_show(NPC_ALDEN, F("They don't seem to be working very well."));
    ::dialog_show(NPC_EDDA, F("Someone has broken every one of them."));
    ::dialog_show(NPC_ALDEN, F("Can you tell who?"));
    ::dialog_show(NPC_EDDA, F("Someone who learned to write at the abbey. I'd recognize that "
                              "flourish anywhere."));
    ::dialog_show(NPC_EDDA, F("Take these to Brother Anselm, in the abbey's scriptorium, and "
                              "tell him I sent you. He keeps the abbey's own register."));
}

void farewell() {
    ::dialog_show(NPC_EDDA, F("Brother Anselm will know more of that stroke than I do. Hm. Come "
                              "and tell me what he says."));
}

void rub_east() {
    ::dialog_show(NPC_ALDEN, F("Rings and a pointed figure, burned into the meadow. Time to "
                               "record this marking."));
}

void rub_oak() {
    ::dialog_show(NPC_ALDEN, F("Another one, right under the great oak. I'd better get the "
                               "rubbing for this marking."));
}

void rub_quarry() {
    ::dialog_show(NPC_ALDEN, F("The burn has cracked the quarry stone. Time to take a careful "
                               "rubbing of this marking."));
}

void rub_ruins() {
    ::dialog_show(NPC_ALDEN, F("An older ring is carved under the burn. Edda will want both in "
                               "the rubbing."));
}

void rubbed_all() {
    ::dialog_show(NPC_ALDEN, F("That makes four. Edda will want to see these."));
}

void anselm_reads() {
    ::dialog_show(NPC_ALDEN, F("Brother Anselm, Edda of Stonehaven sent me. She says you keep "
                               "the abbey's register, and that you will know a stroke when you "
                               "see it."));
    ::dialog_show(NPC_ANSELM, F("Edda? I have not heard that name in years. Hm. Show me."));
    ::dialog_show(NPC_ANSELM, F("Rings, and a pointed figure, and each ring broken in the same "
                                "place."));
    ::dialog_show(NPC_ANSELM, F("This is no scrawl. The stroke that closes each ring is how we "
                                "teach novices to finish a border: turn the pen, and never lift "
                                "it. Whoever broke these learned to write in this house."));
}

void anselm_asks() {
    ::dialog_show(NPC_ALDEN, F("Who?"));
    ::dialog_show(NPC_ANSELM, F("I have a very good idea. Father Oswin ought to see these."));
    ::dialog_show(NPC_ANSELM, F("Here, for your trouble."));
}

void anselm_thanks() {
    ::dialog_show(NPC_ANSELM, F("Thank you, traveler. You've saved me a very long walk."));
}

void copies_taken() {
    ::dialog_show(NPC_ANSELM, F("Come along. Let's show the abbot."));
    ::dialog_show(NPC_ALDEN, F("Where do we find him?"));
    ::dialog_show(NPC_ANSELM, F("At the church door. This way."));
}

void copies_arrive() {
    ::dialog_show(NPC_ANSELM, F("Father Abbot, I believe we have a problem."));
    ::dialog_show(NPC_OSWIN, F("Is it the bees again?"));
}

void copies_read() {
    ::dialog_show(NPC_ANSELM, F("Malrec."));
}

void copies_charge() {
    ::dialog_show(NPC_OSWIN, F("Oh, dear. I was rather hoping it was the bees."));
}

void anselm_after() {
    ::dialog_show(NPC_ANSELM, F("Malrec was one of my pupils. I wish he'd stuck to copying "
                                "books. Talk to Father Oswin at the church door."));
}

} // namespace rubbings

namespace serpent_ford {

bool ask() {
    ::dialog_show(NPC_HAMLIN, F("See the man on the rock out past the bridge? He's been waving "
                                "at me for an hour."));
    ::dialog_show(NPC_HAMLIN, F("I thought he was being friendly. Then his boat started spinning "
                                "in the reeds."));
    return ::dialog_ask(NPC_HAMLIN, F("Will you go out and see what he wants?"));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("I'll go and wave back."));
    ::dialog_show(NPC_HAMLIN, F("He's on the south bank, on the stones that reach out into the "
                                "river. Mind the reeds."));
}

void decline() {
    ::dialog_show(NPC_HAMLIN, F("Fair enough. I'll wave at him some more."));
}

void waiting() {
    ::dialog_show(NPC_HAMLIN, F("He's on the south bank, out on the stones past the bridge. "
                                "Still waving, last I looked."));
}

void report() {
    ::dialog_show(NPC_HAMLIN, F("Piers has poled in to his bench, soaked, and swearing he was "
                                "never in danger."));
    ::dialog_show(NPC_HAMLIN, F("He says he was between customers. I've known him twenty years, "
                                "and he has never had one."));
    ::dialog_show(NPC_HAMLIN, F("Here. It's a bead off his ferry rope, for luck. He wanted you "
                                "to have it."));
}

void thanks() {
    ::dialog_show(NPC_HAMLIN, F("The ferry runs again. Piers says the river is the same as ever, "
                                "only quieter."));
}

void rock() {
    ::dialog_show(NPC_PIERS, F("Hello! Wave back, would you? Nobody waves back. They look, and "
                               "then they walk on."));
}

bool ready() {
    ::dialog_show(NPC_PIERS, F("I'm perfectly well. It's only that my boat has gone for a spin, "
                               "and the water is, ah, occupied."));
    ::dialog_show(NPC_PIERS, F("Please don't make any sudden moves."));
    return ::dialog_ask(NPC_PIERS, F("Would you keep me company for a moment, while I think of "
                                     "what to do?"));
}

void ready_declined() {
    ::dialog_show(NPC_PIERS, F("Of course. Take your time. I have all day. I have, it seems, "
                               "nothing but day."));
}

void warning() {
    ::dialog_show(NPC_PIERS, F("Alden. Lovely. Whatever you do, don't look at the rock beside "
                               "you."));
}

void after() {
    ::dialog_show(NPC_PIERS, F("That's what I was waving at. I did say that I was between "
                               "customers."));
}

void rescued() {
    ::dialog_show(NPC_PIERS, F("Rescued? I was never in danger. I was between customers."));
    ::dialog_show(NPC_PIERS, F("Hamlin will want to thank you. He worries. Tell him I'm dry. "
                               "Tell him I'm nearly dry."));
}

void bench() {
    ::dialog_show(NPC_PIERS, F("The ferry is running. Same price as ever, and slightly fewer "
                               "snakes."));
}

} // namespace serpent_ford

namespace shop {

void welcome() {
    ::dialog_show(NPC_MAREN, F("Welcome in! Potions, elixirs and the like. Have a look."));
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
    ::dialog_show(NPC_PELL, F("I got the council to pay for my sister's bridge."));
    ::dialog_show(NPC_ALDEN, F("How?"));
    ::dialog_show(NPC_PELL, F("Took a councilman on my rounds. He voted yes on the way out. On "
                              "the way back he voted yes twice."));
}

bool offer_job() {
    ::dialog_show(NPC_TAMSIN, F("Village? See that bit of road across the water?"));
    ::dialog_show(NPC_ALDEN, F("I can almost see Bram from here."));
    ::dialog_show(NPC_TAMSIN, F("Walk the long way and he'll have a beard by the time you get "
                                "there."));
    return ::dialog_ask(NPC_TAMSIN, F("Give me a hand and we'll be across by supper. What do you "
                                      "say?"));
}

bool bell() {
    ::dialog_show(NPC_TAMSIN, F("You rang?"));
    ::dialog_show(NPC_ALDEN, F("That was quick."));
    ::dialog_show(NPC_TAMSIN, F("I've had two springs to practice."));
    return ::dialog_ask(NPC_TAMSIN, F("Want to help build the bridge? I'll row you over to the "
                                      "yard."));
}

void decline() {
    ::dialog_show(NPC_TAMSIN, F("I'll be here. At this rate, so will my grandchildren."));
}

void bugs() {
    ::dialog_show(NPC_TAMSIN, F("First, get those beetles off the stack just east of here. I've "
                                "got enough holes in my timber."));
    ::dialog_show(NPC_TAMSIN, F("Then roll the two logs toward each other onto the white marks. "
                                "The lever just west of the logs rolls them back."));
}

void early() {
    ::dialog_show(NPC_TAMSIN, F("You got rid of the beetles! Good. I was running out of things "
                                "to throw at them."));
}

void instructions() {
    ::dialog_show(NPC_TAMSIN, F("Push the top log south and the bottom one north. Line both up "
                                "with the white marks. The lever by the sign resets them."));
}

void wrong() {
    ::dialog_show(NPC_TAMSIN, F("Other side! Push toward the middle."));
}

void first() {
    ::dialog_show(NPC_TAMSIN, F("Straight as a die. Now the other one."));
}

void second() {
    ::dialog_show(NPC_TAMSIN, F("That's both! Come down to the landing. I'll get the boat."));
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
    ::dialog_show(NPC_ALDEN, F("Was that the loud one?"));
    ::dialog_show(NPC_TAMSIN, F("No. That's perfect. Pin it there!"));
}

void inspect() {
    ::dialog_show(NPC_TAMSIN, F("That's half a day's walk down to six steps."));
    ::dialog_show(NPC_ALDEN, F("Seven."));
    ::dialog_show(NPC_TAMSIN, F("Pell takes longer strides."));
}

bool recruit() {
    ::dialog_show(NPC_TAMSIN, F("My brother's going to walk this road alone tomorrow. I'd like a "
                                "word with whatever's been leaving those tracks."));
    ::dialog_show(NPC_ALDEN, F("Can you fight?"));
    ::dialog_show(NPC_TAMSIN, F("Ever tried to get between two boats in a swell? I can keep my "
                                "feet."));
    return ::dialog_ask(NPC_TAMSIN, F("Room for a boatwright?"));
}

bool again() {
    return ::dialog_ask(NPC_TAMSIN, F("My boat's tied up and my boots are on. Shall we go?"));
}

void full() {
    ::dialog_show(NPC_TAMSIN, F("Full up, eh? Come find me outside the boatwright's in "
                                "Stonehaven when you've got room."));
}

void stay() {
    ::dialog_show(NPC_TAMSIN, F("I'll be outside the boatwright's in Stonehaven. Mind the wet "
                                "paint."));
}

void join() {
    ::dialog_show(NPC_TAMSIN, F("I'll bring the hook."));
}

} // namespace shorter_road

namespace stonehaven {

void nim() {
    ::dialog_show(NPC_NIM, F("I carve my initials inside every barrel. A signed barrel is a "
                             "proud barrel."));
    ::dialog_show(NPC_ALDEN, F("Who sees them in there?"));
    ::dialog_show(NPC_NIM, F("The fish. Every one of them, and not one has ever said a word."));
}

void alys() {
    ::dialog_show(NPC_ALYS, F("Potions and revives, the honest kind. Cuthbert at the abbey will "
                              "tell you otherwise."));
    ::dialog_show(NPC_ALYS, F("He's wrong about everything except sleep. Have a look."));
}

void orrin() {
    ::dialog_show(NPC_ORRIN, F("I'm writing a history of the town's weights and measures. I've "
                               "reached the bushel."));
    ::dialog_show(NPC_ALDEN, F("How long have you been at the bushel?"));
    ::dialog_show(NPC_ORRIN, F("Three years. Nobody warned me how deep it goes."));
}

} // namespace stonehaven

namespace trouble_close_to_home {

void report_rat() {
    ::dialog_show(NPC_ALDEN, F("Bram, I just chased a giant rat out of Eliza's house. I'd never "
                               "seen anything like it!"));
    ::dialog_show(NPC_BRAM, F("A giant rat? Then maybe Rook wasn't dreaming about that bat the "
                              "size of a dog."));
    ::dialog_show(NPC_BRAM, F("Folks say other creatures are prowling by the old mine, in the "
                              "clearing southwest of the village."));
    ::dialog_show(NPC_BRAM, F("I can't leave my post, Alden. Will you go and take a look? Be "
                              "careful out there."));
    ::dialog_show(NPC_ALDEN, F("I'll see what's out there."));
}

void waiting() {
    ::dialog_show(NPC_BRAM, F("The old mine is in the southwest clearing. Follow the path south "
                              "of the lake, and watch yourself."));
}

void marking() {
    ::dialog_show(NPC_ALDEN, F("What in the world...?"));
    ::dialog_show(NPC_ALDEN, F("I think I'd better tell Bram about this."));
}

void report() {
    ::dialog_show(NPC_ALDEN, F("There was a giant bat by the old mine, Bram, and it wasn't "
                               "alone. They're gone now."));
    ::dialog_show(NPC_ALDEN, F("There's something else. Strange markings are burned into the "
                               "ground there."));
    ::dialog_show(NPC_BRAM, F("Burned markings? I've never seen anything like that. And Garrick "
                              "should have been back by now."));
    ::dialog_show(NPC_BRAM, F("You handled yourself well, Alden. Here, you've earned this."));
}

} // namespace trouble_close_to_home

namespace veteran {

void meet() {
    ::dialog_show(NPC_VOSS, F("Knock next time. Hm. No, you're no thief. They knock too."));
    ::dialog_show(NPC_ALDEN, F("I was told a soldier lives here. A man who served in the "
                               "garrison."));
    ::dialog_show(NPC_VOSS, F("Served. The Old Garrison, at the Keep. Thirty years on that wall, "
                              "before the town let it go to pigeons."));
    ::dialog_show(NPC_VOSS, F("They kept me in a bunk at the end of the road and called it a "
                              "pension. Now what do you want?"));
}

bool challenge() {
    ::dialog_show(NPC_VOSS, F("I'll tell you what I think. You carry that blade like someone who "
                              "has been lucky. Luck runs out on the wall."));
    return ::dialog_ask(NPC_VOSS, F("Let's see what you have without your friends to stand "
                                    "behind. One duel. No coin, no glory, and I'll stop when you "
                                    "can't stand. Well?"));
}

bool rematch() {
    return ::dialog_ask(NPC_VOSS, F("Back for another? Same terms: just you and me, and nothing "
                                    "at stake but your pride."));
}

void accept() {
    ::dialog_show(NPC_ALDEN, F("One duel."));
    ::dialog_show(NPC_VOSS, F("Good. Draw when you're ready. I'll go easy on you for the first "
                              "moment."));
}

void decline() {
    ::dialog_show(NPC_VOSS, F("Hm. Walk about a little. Come back when your legs stop asking "
                              "questions."));
}

void lost() {
    ::dialog_show(NPC_VOSS, F("Up. You did well to last that long. Nobody's hurt who can't get "
                              "up."));
    ::dialog_show(NPC_VOSS, F("You stand too far away from your enemy and too close to your "
                              "friends. Think about that."));
}

void won() {
    ::dialog_show(NPC_VOSS, F("Ha! Well fought. You've the legs and you've the nerve, which is "
                              "most of it."));
    ::dialog_show(NPC_VOSS, F("I haven't been put down in ten years. That was a good lesson, and "
                              "I'm glad it was you who gave it."));
}

void home() {
    ::dialog_show(NPC_VOSS, F("Back for another look at the old man? Hm. I haven't stopped "
                              "thinking of that last exchange."));
}

bool join_offer() {
    return ::dialog_ask(NPC_VOSS, F("This bunk was never a home. Take an old soldier along, and "
                                    "I'll show you what thirty years on a wall teaches."));
}

void join_full() {
    ::dialog_show(NPC_VOSS, F("I'd march with you, but you have a full company. Come find me "
                              "when there's a place."));
}

void join_yes() {
    ::dialog_show(NPC_VOSS, F("Let me fetch my kit. It's still in good order. I've kept it that "
                              "way for thirty years."));
}

void join_no() {
    ::dialog_show(NPC_VOSS, F("Hm. As you like. I'll be here, polishing the same sword."));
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
    ::dialog_show(NPC_HAMLIN, F("The river's running high. With nobody allowed over the bridge, "
                                "the fish have the far bank all to themselves."));
}

void hamlin_open() {
    ::dialog_show(NPC_HAMLIN, F("So Bram's opened the bridge. The fish were getting used to "
                                "having the far bank to themselves."));
}

void petra() {
    ::dialog_show(NPC_PETRA, F("Nobody's lived in that old house for years."));
    ::dialog_show(NPC_PETRA, F("Still, some nights I hear something heavy scraping across its "
                               "floor."));
}

} // namespace village

} // namespace dialog
