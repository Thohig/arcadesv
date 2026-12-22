/* English texts (UTF-8), the web's other language (docs/planer/PLAN_ENGELSKA.md): the same ids as
   strings_sv.c. A text not here is shown in Swedish (str_get). */
#include "strings.h"

const char *const STRINGS_EN[STR_COUNT] = {
    [STR_NONE] = "",
    [STR_ALMOST] = "Almost!",
    [STR_ESCAPED] = "He got away again …",
    [STR_MOSS_SCARED] = "Scared!",
    [STR_WATCH] = "The pocket watch! Time stands still",
    [STR_WATCH_GRAB] = "A sound out of the sack!",
    [STR_BONUS_FLOWERS] = "Five kinds of flowers! A bonus level awaits when this one is done.",
    [STR_DANDELION] = "Fffooo …",
    [STR_LASSE_RESPAWN] = "Dad catches his breath …",
    [STR_MAJKEN_RESPAWN] = "Majken catches her breath …",
    [STR_BERRY] = "Wild strawberry! +1 Dala horse",
    [STR_ALREADY_HAVE] = " (already have)",
    [STR_ALL_FLOWERS] = "Seven kinds of flowers! All the Dala horses are back.",
    [STR_SOUND_FOUND] = "+1 sound",
    [STR_CHURCHBELL_FOUND] = "The church bell! The mountain troll can't stand bells.",
    [STR_HUD_VERY_NEAR] = "He is very close …",
    [STR_HUD_BELLS] = "Bells ringing",
    [STR_NIGHT_DUSK] = "Dusk",
    [STR_NIGHT_MIDNIGHT] = "Midnight",
    [STR_NIGHT_LATE] = "Late night",
    [STR_NIGHT_DAWN] = "Nearly dawn",
    [STR_NIGHT_HURRY] = "Trail going cold",
    [STR_DAWN_CAME] = "The trail went cold … Try again!",
    [STR_CREATURE_SLEEP] = "zzz",
    [STR_CREATURE_FALL] = "* * *",
    [STR_CREATURE_SCARED] = "Eeek!",
    [STR_FLOWER_0] = "Oxeye daisy",
    [STR_FLOWER_1] = "Red clover",
    [STR_FLOWER_2] = "Harebell",
    [STR_FLOWER_3] = "Wood cranesbill",
    [STR_FLOWER_4] = "Water avens",
    [STR_FLOWER_5] = "Tufted vetch",
    [STR_FLOWER_6] = "Bird's-foot trefoil",
    [STR_NAME_LASSE] = "Dad",
    [STR_NAME_MAJKEN] = "Majken",
    [STR_NAME_MOSS] = "Mosslurk",
    [STR_TITLE] = "The Thief of Midsummer Night",
    [STR_PRESS_START] = "Press Space to play",
    [STR_KEYS_LASSE] = "Dad: attack swings the key, down in the air belly-flops, attack with Majken on his shoulders throws her.",
    [STR_KEYS_MAJKEN] = "Majken: attack blows dandelion seeds, down while running slides. Jump down onto Dad: up on his shoulders, jump high, down to get off.",
    [STR_PAUSED] = "Paused – press Esc",
    [STR_CATCH_MAJKEN] = "Majken grabbed his tail … but it was only a tuft of moss!",
    [STR_CATCH_LASSE] = "He crawled through a crack – too narrow for Dad!",
    [STR_BOTH_OUT] = "Both catch their breath … Try again!",
    [STR_CONTINUE] = "Enter: continue the chase",
    [STR_PAGE_NEXT] = "Jump or attack: turn the page",
    [STR_STORY_INTRO_TITLE] = "Midsummer Eve",
    [STR_STORY_INTRO] =
        "While the family danced around the maypole, someone crept out through the house. It was Mosslurk, "
        "the lonely creature of the forest, and under his arm he carried Grandma's music box.\n\n"
        "He had taken other sounds that night too: bells, a cowbell and a whistle – everything that "
        "rang and chimed. Dad took Grandpa's steel key and pocket watch, and Majken picked a big dandelion. "
        "A trail of moss led out into the night. The music box had to be home before sunrise – "
        "or it would stay under his hill forever.",
    [STR_STORY_TJARNEN_TITLE] = "The Tarn",
    [STR_STORY_TJARNEN] =
        "The forest opened onto a tarn, and the moon lay in the water. Far away, across the water, "
        "a fiddle was playing. Fallen logs lay along the shore, and the hill folk were awake.\n\n"
        "Somewhere ahead the stolen bells were ringing, and Mosslurk's tracks showed in the mud.",
    [STR_STORY_DAWN_TITLE] = "The trail went cold",
    [STR_STORY_DAWN] =
        "While they lingered, the moss dried, and Mosslurk's trail faded away. But stories can be "
        "read again: Dad and Majken start over where this part of the night began, and the night is "
        "just as young as it was then.",
    [STR_STORY_END_TITLE] = "Home again",
    [STR_STORY_END] =
        "And so the music box came home at last. Mosslurk had not been wicked, only lonely, and the "
        "silence of the forest had been too big for him.\n\n"
        "That evening he danced around the maypole with Dad and Majken, and all the sounds he "
        "had taken played along.",
    [STR_RIDE_ROCK] = "Bang! Right into the rock – everything spins like a top",
    [STR_RIDE_BRANCH] = "Right into a mossy branch … pfft!",
    [STR_RIDE_WHIRL] = "Round and round and round …",
    [STR_RIDE_LOG] = "Boom! Over the log – backwards",
    [STR_RIDE_END] = "He jumped off! After him!",
    [STR_BOAT_IN_TIME] = "In time! The boat flies along!",
    [STR_BOAT_START] = "Both row with jump! Whoever rows alone turns the boat.",
    [STR_NACK_SILENT] = "The fiddle goes quiet … now!",
    [STR_NACK_HIT] = "Splash! The steel binds the Nix",
    [STR_NACK_LAUGH] = "The Nix laughs and plays on",
    [STR_NACK_GIVES] = "The Nix lets go of a stolen bell!",
    [STR_NACK_NEAR] = "Close to the rock – bound twice over!",
    [STR_NACK_TIP] = "Strike the key in the water when the fiddle goes quiet.",
    [STR_STORY_NACKEN_TITLE] = "The Nix",
    [STR_STORY_NACKEN] =
        "The brook ran out into another tarn, and there the Nix sat on a rock, playing. "
        "Mosslurk crept past behind him – but one of the stolen bells had got caught "
        "in the Nix's hair.\n\n"
        "Grandpa used to say that steel in the water binds the Nix, but only when the fiddle goes quiet. "
        "Majken promised to keep the notes away.",
    [STR_STORY_BACKEN_TITLE] = "The Brook",
    [STR_STORY_BACKEN] =
        "Where the tarn ended, a brook ran out into the forest, and Mosslurk sat down on a big "
        "lily pad and let the current carry him off.\n\n"
        "Dad and Majken each took a pad and followed, like rafts. Mind the rocks, the branches and the whirlpools – "
        "and pick up the sounds that float by!",
    [STR_MENU_CONTINUE] = "Continue the chase",
    [STR_MENU_NEW] = "New chase",
    [STR_MENU_RESUME] = "Continue",
    [STR_MENU_RESTART] = "Restart the level",
    [STR_MENU_REREAD] = "Read the page again (the level restarts)",
    [STR_MENU_PLAYERS_TWO] = "Players: two",
    [STR_MENU_PLAYERS_LASSE] = "Players: one, as Dad",
    [STR_MENU_PLAYERS_MAJKEN] = "Players: one, as Majken",
    [STR_MENU_SOUND_ON] = "Sound: on",
    [STR_MENU_SOUND_OFF] = "Sound: off",
    [STR_MENU_DETAIL_FULL] = "Detail: full",
    [STR_MENU_DETAIL_LOW] = "Detail: low",
    [STR_MENU_FULLSCREEN] = "Full screen",
    [STR_MENU_KEYS] = "Keys",
    [STR_MENU_TITLE] = "To the title (the chase is saved)",
    [STR_MENU_QUIT] = "Quit",
    [STR_MENU_NEW_ASK] = "The Gnome scratches his beard: \"Start over at the gate? Are you sure? Then I'll forget where you were.\"",
    [STR_MENU_YES] = "Yes, start over",
    [STR_MENU_NO] = "No, wait",
    [STR_MENU_BACK] = "Back",
    [STR_MENU_PAUSE] = "Pause",
    [STR_MENU_HELP] = "↑ ↓ choose · ← → change · Space or Enter · Esc back",
    [STR_MENU_SOLO_NOTE] = "With one player the computer plays the other, and both sets of keys control your character.",
    [STR_MENU_SHELL_KEYS] = "Esc menu · R restart level · F1 debug · F2 detail",
    [STR_MENU_NET] = "Play over the internet",
    [STR_MENU_NET_HELP] = "Each of you plays on your own computer. Whoever invites chooses in the storybook which two sneak out and who they are. Players and rooms get made-up names.",
    [STR_MENU_NET_WAIT] = "Waiting for the other player …",
    [STR_MENU_NET_NONE] = "Can't connect for online play right now. Try again in a little while.",
    [STR_MENU_NET_GONE] = "The connection to the other player was lost.",
    [STR_MENU_NET_OTHER] = "The other player has a different version of the game. Reload the page on both computers.",
    [STR_MENU_NET_TITLE] = "To the title",
    [STR_MENU_NET_HOST] = "Wait for a Mac nearby",
    [STR_MENU_NET_WITH] = "Play with ",
    [STR_MENU_NET_MAC_HELP] = "Invite or join with a code to play over the internet, also against the web. Macs on the same AppleTalk network show up here right away.",
    [STR_MENU_NET_LOOKING] = "Looking for other Macs …",
    [STR_MENU_NET_HOSTING] = "Waiting for another player. The other Macs can see you in their list now.",
    [STR_MENU_NET_CONNECTING] = "Connecting …",
    [STR_MENU_NET_NO_APPLETALK] = "AppleTalk is not turned on. Turn it on in the Chooser.",
    [STR_MENU_NET_NO_TCP] = "This Mac has no MacTCP or TCP/IP.",
    [STR_MENU_NET_NO_REPLY] = "No relay answers at that address.",
    [STR_MENU_NET_BAD_ADDRESS] = "Write the address in numbers, for example 192.168.1.20 or 192.168.1.20:8661.",
    [STR_MENU_NET_DESYNC] = "The games on the two computers drifted apart. That is a bug in the game, and a report about it has been sent so it can be fixed.",
    [STR_LEVEL] = "Level",
    [STR_SHOULDER_THROW] = "Up you go!",
    [STR_PIP] = "tee-cher!",
    [STR_HORSE] = "The brook horse! Jump off before the water!",
    [STR_TOMTE_0] = "The Gnome: The tufts of moss are his trail. Follow them! Dad walks with {L0} {L1} and Majken with {M0} {M1}.",
    [STR_TOMTE_1] = "The Gnome: Up on the hay rack! Dad jumps with {L2} and Majken with {M2}.",
    [STR_TOMTE_2] = "The Gnome: Hold down a walking key for a moment, and you'll run.",
    [STR_TOMTE_3] = "The Gnome: A hill sprite! Dad swings the steel key, {L4}, and Majken blows sleepy dandelion seeds with {M4}.",
    [STR_TOMTE_4] = "The Gnome: Majken, jump down onto Dad's shoulders! From there you reach high with {M2}, and Dad's {L4} throws you.",
    [STR_TOMTE_5] = "The Gnome: Dad, press {L3} in the air for a belly flop. It fills in holes and loosens stuck stones.",
    [STR_TOMTE_6] = "The Gnome: Majken runs and presses {M3} to slide under low things.",
    [STR_TOMTE_7] = "The Gnome: Wild strawberries give back a Dala horse. And pick the Midsummer flowers, all seven!",
    [STR_TOMTE_8] = "The Gnome: There he is! He never stands still, so stay close behind him – the night races on.",
    [STR_TOMTE_9] = "The Gnome: The sign points the wrong way – the log paths go in circles. Follow the moss on the ground, and stay together: the wood-wife lures anyone who walks alone.",
    [STR_TOMTE_10] = "The Gnome: The lily pads sink in time. Wait until they float up, then jump!",
    [STR_TOMTE_11] = "The Gnome: Take the lantern; whoever carries it has one hand free. The will-o'-the-wisps fall asleep at Majken's dandelion seeds, {M4}.",
    [STR_TOMTE_12] = "The Gnome: Dad lifts stones with {L3}. If a stone is stuck, his belly flop shakes it loose – but not under the cave roof!",
    [STR_TOMTE_13] = "The Gnome: Here are frames for the sounds you got back. Stand by one and press {L3} or {M3}, and the sound opens the way.",
    [STR_TOMTE_14] = "The Gnome: Here the tunnel splits. One goes up on the ledge and one down by the floor – the plates on one side open the hatches on the other.",
    [STR_TOMTE_15] = "The Gnome: Jump down on the creatures from above, and they fall asleep and you bounce up! The toadstools throw you high – hold {L2} or {M2} to go even higher.",
    [STR_TOMTE_16] = "The Gnome: At the badger's den, whoever is small enough crawls in with {L3} or {M3} and comes up further on.",
    [STR_TOMTE_17] = "The Gnome: The logs here move back and forth – wait for them. The rotten ones crumble when you stand on them, so run across fast!",
    [STR_TOMTE_18] = "The Gnome: Mind the gaps, and jump over the rolling stones. The seesaw: one stands on the low end, and the other jumps down hard on the high end!",
    [STR_CHASE_TIP] = "He's running for the forest! Hit him with the key or the dandelion seeds.",
    [STR_CHASE_HIT] = "Splat!",
    [STR_CHASE_GIVES] = "He dropped something!",
    [STR_CHASE_FOREST] = "Into the forest …",
    [STR_STORY_TRADGARDEN_TITLE] = "The Garden",
    [STR_STORY_TRADGARDEN] =
        "The maypole still stood in the meadow with its garlands, and the fiddles had gone quiet. In the grass lay "
        "a tuft of moss, and another, all the way to the barn. By the gate the farm's Gnome stood waiting with "
        "his lantern.\n\n"
        "\"He went through the garden,\" he said. \"Come, I'll show you.\"",
    [STR_STORY_JAKT_TITLE] = "The chase across the meadow",
    [STR_STORY_JAKT] =
        "Behind the barn they caught sight of him. Mosslurk was running across the meadow with the music box under "
        "his arm, throwing moss at them.\n\n"
        "At the edge of the meadow the dark forest waited. If he got there, he would be hard to find in the dark.",
    [STR_MENU_KEY_RESET] = "Default keys",
    [STR_MENU_KEY_PRESS] = "Press the new key (Esc cancels)",
    [STR_MENU_KEY_TAKEN] = "That key can't be used in the game. Choose another (Esc cancels)",
    [STR_KEY_LEFT] = "Left",
    [STR_KEY_RIGHT] = "Right",
    [STR_KEY_JUMP] = "Jump",
    [STR_KEY_DOWN] = "Down",
    [STR_KEY_ATTACK] = "Attack",
    [STR_KEY_SPACE] = "Space",
    [STR_MENU_WEB_KEYS] = "Esc menu · R restart level · M sound · F full screen · F1 debug",
    [STR_RADE_SING] = "Someone is singing among the trees …",
    [STR_RADE_LURE_LASSE] = "Dad walks toward her as if in a dream …",
    [STR_RADE_LURE_MAJKEN] = "Majken walks toward her as if in a dream …",
    [STR_RADE_HAND] = "A hand to hold – awake again!",
    [STR_RADE_HAS] = "She laughs and is gone. She took a Dala horse!",
    [STR_RADE_TURNED] = "She turned around – her back is hollow!",
    [STR_RADE_TIP] = "The wood-wife is luring! Run up and take the other's hand, or hit her with the key or the dandelion seeds.",
    [STR_RADE_MEET_TIP] = "Only her back is hollow. One holds her gaze, the other sneaks up behind her.",
    [STR_RADE_LAUGH] = "She sees it coming and laughs …",
    [STR_RADE_HIT] = "Hollow as a rotten stump!",
    [STR_RADE_LISTEN] = "She is listening to the forest …",
    [STR_NACK_FASTER] = "The Nix plays faster! The pads dance at double speed.",
    [STR_NACK_CHOIR] = "The frog choir sings with the Nix! Scare the frogs away, or he'll play another round.",
    [STR_NACK_FROGS_DIVE] = "Splash! The frogs dived. Now the fiddle can go quiet.",
    [STR_RADE_TWIN] = "Two wood-wives? One is only a glamour – it flutters like leaves.",
    [STR_RADE_SKEN] = "Only a glamour of leaves! The wood-wife laughs.",
    [STR_RADE_GIVES] = "She flees into the forest and drops the cowbell!",
    [STR_WRONG_PATH] = "The path went in a circle! The moss on the ground shows the way.",
    [STR_SEED_TAKEN] = "A giant dandelion seed!",
    [STR_SEED_GONE] = "The seed blew away.",
    [STR_CHECKPOINT] = "A lantern lights up. If you both catch your breath, you start again here.",
    [STR_CHECKPOINT_BACK] = "Back at the lantern!",
    [STR_LANTERN_TAKEN] = "The lantern lights up the bog!",
    [STR_LANTERN_TIP] = "Whoever carries the lantern can't attack. Attack puts it down, and whoever walks up to it picks it up.",
    [STR_SEED_TIP] = "Hold jump in the air to glide under the seed. The updraft lifts you. Attack lets go.",
    [STR_STORY_SKOGEN_TITLE] = "The Forest",
    [STR_STORY_SKOGEN] =
        "Inside the forest the night was light and purple. The paths kept splitting, and a sign "
        "pointed uphill, toward the hill. But the tufts of moss still lay on the ground.\n\n"
        "Someone was singing among the spruces, so beautifully that you wanted to go there and never stop listening.",
    [STR_STORY_MYREN_TITLE] = "The Bog",
    [STR_STORY_MYREN] =
        "Beyond the tarn the forest ended, and the bog spread out in the dark. There the night was so "
        "black that you couldn't see your own feet, for the mist lay thick over the moss. At the start of the path "
        "a lantern stood shining.\n\n"
        "\"Tread carefully,\" said Dad. \"The moss sways, and if you stand still too long you sink. And whoever "
        "carries the lantern has no hand left for fighting.\"\n\n"
        "Out over the water little lights were dancing. They were lovely, but Majken remembered what Grandma used to "
        "say: never follow a will-o'-the-wisp.",
    [STR_STORY_BERGET_TITLE] = "The Mountain",
    [STR_STORY_BERGET] =
        "The whistle lay safe in Majken's pocket, but Mosslurk's tracks led on, up "
        "toward the mountain. That was where the hill folk, who had been running about all night, had their tunnels, and deepest "
        "inside lived the mountain troll. Someone had hidden the church bell there.\n\n"
        "\"Speak softly in the caves,\" said Dad. \"The hill folk can't stand noise, and the roof is old.\"\n\n"
        "The path was full of stones. Dad spat on his hands and lifted the first one.",
    [STR_STONE_LIFTED] = "Dad lifts the stone!",
    [STR_STONE_STUCK] = "It's stuck in the mountain – a belly flop, maybe?",
    [STR_STONE_LOOSE] = "The stone came loose!",
    [STR_STONE_TIP] = "Dad lifts a stone with down, throws it with attack and puts it down with down again. Set it down as a step, or on the flat slab by the gate.",
    [STR_CAVE_CREAK] = "The roof is creaking …",
    [STR_STONE_TOWER] = "Dad lifts the stone – with Majken on it!",
    [STR_ROOTS_GONE] = "The roots pull back for good!",
    [STR_HELP_PLATE] = "The great tit: One stays on the slab, and the other goes under the hatch!",
    [STR_HELP_HIGH] = "The great tit: Too high to jump! Carry a stone over to stand on, or look for a higher place to jump from.",
    [STR_HELP_STUCK] = "The great tit: Try another way! Jump with a run-up, slide with {M3} or help each other up.",
    [STR_HELP_SHOW] = "The great tit: Here! Tweet tweet – look where I'm sitting.",
    [STR_MENU_HELPER_ON] = "Help when we're stuck: on",
    [STR_MENU_HELPER_OFF] = "Help when we're stuck: off",
    [STR_SPLIT_TIP] = "One up on the ledge and one down below! The plates on one path open the hatches on the other.",
    [STR_TOWER_TIP] = "The slab on the ledge opens the roots. Majken on a stone – and Dad lifts the stone!",
    [STR_BONUS_START] = "Pick Midsummer strawberries before the hourglass runs out!",
    [STR_BONUS_ROUND] = "Five strawberries! A new voice in the tune",
    [STR_BONUS_HORSE] = "Ten strawberries! A spare Dala horse",
    [STR_BONUS_LOST] = "The strawberries rolled away!",
    [STR_BONUS_TIME] = "The hourglass has run out",
    [STR_SPARE_HORSE] = "The spare horse comes running!",
    [STR_BONUS_VOICES] = "New voices: ",
    [STR_BONUS_SPARES] = "Spare horses: ",
    [STR_DREAM_BEGINS] = "The Mare rode into your dream. Run!",
    [STR_DREAM_WOKE] = "You woke with a start. It was only a dream.",
    [STR_DREAM_VOICE] = "A dream note! The music box got a new voice.",
    [STR_MARA_NEAR] = "Can you hear the hooves?",
    [STR_STORY_BONUS_TRADGARDEN_TITLE] = "Around the maypole",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Seven kinds of flowers lay in Majken's bunch, and then something happened. The maypole in the yard "
        "began to spin all by itself, and the garlands on its arms swung round like a merry-go-round. In "
        "the grass below, Midsummer strawberries glowed, more than anyone could count.\n\n"
        "\"Just for a little while,\" said Dad. \"Mosslurk can't run far in half a minute.\"\n\n"
        "But the Gnome's cat was already sitting there waiting, and it likes strawberries too.",
    [STR_STORY_BONUS_SKOGEN_TITLE] = "In the treetops",
    [STR_STORY_BONUS_SKOGEN] =
        "Out among the spruces the dandelion seeds stood so thick that it looked like snow. The wind picked up, and the seeds rose toward the treetops, where the strawberries glowed like little lanterns.\n\n\"Just half a minute,\" said Dad. \"Then we'll run after Mosslurk again.\"",
    [STR_STORY_BONUS_TJARNEN_TITLE] = "The lily pad dance",
    [STR_STORY_BONUS_TJARNEN] =
        "The tarn lay smooth as glass, and in the middle of it the lily pads were dancing, up and down, twice as fast as before. On every pad lay a strawberry.\n\n\"They're dancing for us,\" said Majken. \"Come on!\"",
    [STR_STORY_BONUS_MYREN_TITLE] = "The wisps' strawberries",
    [STR_STORY_BONUS_MYREN] =
        "In the dark of the bog the will-o'-the-wisps lit up, one after another, and where they floated lay strawberries.\n\n\"Not all of them,\" said Dad. \"Some of them only want to lure us into the pools.\"\n\nDad took the lantern and held it high.",
    [STR_STORY_BONUS_BERGET_TITLE] = "The stone stairs",
    [STR_STORY_BONUS_BERGET] =
        "Under the mountain the stones lay in heaps, and up on the cliffs strawberries grew in every crack.\n\n\"I'll build a staircase,\" said Dad, lifting the first stone. \"You pick.\"\n\nBut the roof above them creaked when he dropped it.",
    [STR_STORY_BONUS_KULLEN_TITLE] = "Among the stolen things",
    [STR_STORY_BONUS_KULLEN] =
        "On the hill lay everything Mosslurk had taken, on shelves and in heaps. Strawberries grew between the kettles and the spinning wheels.\n\n\"Careful,\" whispered Majken. \"The hill folk are keeping watch.\"",
    [STR_STORY_BATEN_TITLE] = "The boat across the tarn",
    [STR_STORY_BATEN] =
        "Where the brook ran out into the tarn, an old rowing boat was tied to an alder. Far out on the "
        "black water Mosslurk glided along on his pad, toward the place where the fiddle was playing.\n\n"
        "\"You take the right oar,\" said Dad. \"I'll take the left.\"\n\n"
        "\"And what if only one of us rows?\" asked Majken.\n\n"
        "\"Then we go round in circles,\" said Dad. \"So we'll have to row in time.\"",
    [STR_STORY_GANGARNA_TITLE] = "The tunnels split",
    [STR_STORY_GANGARNA] =
        "Inside the mountain the tunnel split in two, one up on a ledge and one down by the floor. "
        "Between them the rock was thick, and each tunnel was closed off by hatches.\n\n"
        "\"A plate up there opens a hatch down here,\" said Dad, pointing.\n\n"
        "\"Then I'll take the top one,\" said Majken. \"And we'll open the way for each other.\"",
    [STR_SECRET_FOUND] = "A hidden music box! It plays a tune no one has ever heard.",
    [STR_STORY_SECRET1_TITLE] = "The music box in the grass",
    [STR_STORY_SECRET1] =
        "It was a long time ago. One Midsummer night a child had dropped a little music box in the grass behind the barn, "
        "and no one came back to look for it.\n\n"
        "Mosslurk found it. He turned the little crank, and it played a tune so lovely that he sat "
        "quite still in the moss.\n\n"
        "\"This one is mine now,\" he whispered. \"Nobody else wanted it.\"",
    [STR_STORY_SECRET2_TITLE] = "Under the spruces",
    [STR_STORY_SECRET2] =
        "Every Midsummer Mosslurk heard the dancing from the meadow, the fiddles and the laughter. But nobody invited him.\n\n"
        "So he sat under the spruces and turned his music box instead.\n\n"
        "The tune had grown shorter. Every year it lost a note, like a falling leaf.",
    [STR_STORY_SECRET3_TITLE] = "By the water",
    [STR_STORY_SECRET3] =
        "One night he sat down by the tarn where the Nix was playing. He held up the music box and tried to play along.\n\n"
        "But the little tune drowned in the fiddle, and the Nix never noticed him.\n\n"
        "Mosslurk walked home through the reeds and was quiet the whole way.",
    [STR_STORY_SECRET4_TITLE] = "The lights over the bog",
    [STR_STORY_SECRET4] =
        "Over the bog the will-o'-the-wisps danced in a ring, and Mosslurk watched them from a tussock.\n\n"
        "\"If I had a whole Midsummer night in my music box,\" he thought, \"then I could dance too.\"\n\n"
        "The music box played only three notes now. Then it went quiet.",
    [STR_STORY_SECRET5_TITLE] = "The echo",
    [STR_STORY_SECRET5] =
        "Up on the mountain he called out into the night:\n\n"
        "\"Is there anyone who wants to listen?\"\n\n"
        "\"… listen … listen,\" answered the mountain. It was only his own echo.\n\n"
        "That was when he made up his mind. He would gather all the sounds of Midsummer night in his sack, so that the music box would never "
        "go quiet again.",
    [STR_STORY_SECRET6_TITLE] = "The last note",
    [STR_STORY_SECRET6] =
        "Now he sits on the hill with his sack full of sounds, and the music box in his lap.\n\n"
        "He thinks that whoever has all the sounds will never be lonely.\n\n"
        "But somewhere in the forest, two are running after him. A dad and a girl who have not given up. "
        "Perhaps that is just what he has been waiting for.",
    [STR_MENU_EASY_ON] = "Easy mode: on",
    [STR_MENU_EASY_OFF] = "Easy mode: off",
    [STR_MENU_JUL_AUTO] = "Christmas: November–December",
    [STR_MENU_JUL_ON] = "Christmas: always",
    [STR_MENU_JUL_OFF] = "Christmas: never",
    [STR_STINA_RESPAWN] = "Stina catches her breath …",
    [STR_CATCH_STINA] = "Stina grabbed his tail … but it was only a tuft of moss!",
    [STR_RADE_LURE_STINA] = "Stina walks toward her as if in a dream …",
    [STR_STINA_CALL] = "Peeeep!",
    [STR_NAME_STINA] = "Stina",
    [STR_NET_LIST] = "Waiting for someone to play with right now:",
    [STR_NET_WAITED] = ", waited ",
    [STR_NET_MINUTES] = " min",
    [STR_NET_JUST_NOW] = ", just now",
    [STR_NET_TAKEN] = "Someone got there first. Choose another.",
    [STR_NET_QUICK] = "Quick game",
    [STR_NET_INVITE_CODE] = "Invite – with a code only",
    [STR_NET_INVITE_OPEN] = "Invite – visible to everyone",
    [STR_NET_SEEN_AS] = "Everyone can see you as ",
    [STR_NET_SEEKING] = "Looking for another player … ",
    [STR_NET_QUICK_NO] = "Quick game isn't possible right now. Try again in a little while.",
    [STR_NET_HIDDEN_LEFT] = "You are no longer in the list, because the window was hidden.",
    [STR_NET_QUICK_ASK] = "Nobody has come yet. Keep waiting, or play with the computer?",
    [STR_NET_QUICK_WAIT] = "Keep waiting",
    [STR_NET_QUICK_BOT] = "Play with the computer",
    [STR_BOOK_TITLE] = "Before the night begins",
    [STR_BOOK_INTRO] = "It was Midsummer night, and Mosslurk had stolen the sounds from the garden.",
    [STR_BOOK_SAVED_PRE] = "Last time they fell asleep ",
    [STR_BOOK_WHERE1] = "in the Garden,",
    [STR_BOOK_WHERE2] = "in the Forest,",
    [STR_BOOK_WHERE3] = "by the Tarn,",
    [STR_BOOK_WHERE4] = "on the Bog,",
    [STR_BOOK_WHERE5] = "on the Mountain,",
    [STR_BOOK_WHERE6] = "on the Hill,",
    [STR_BOOK_SAVED_GO] = "and now they wake up there again",
    [STR_BOOK_SAVED_NEW] = "but now they start over at the gate",
    [STR_BOOK_SAVED_BONUS1] = "but first they pick strawberries around the maypole",
    [STR_BOOK_SAVED_BONUS2] = "but first they pick strawberries in the treetops",
    [STR_BOOK_SAVED_BONUS3] = "but first they dance among the water lilies",
    [STR_BOOK_SAVED_BONUS4] = "but first they pick strawberries among the will-o'-the-wisps",
    [STR_BOOK_SAVED_BONUS5] = "but first they pick strawberries on the stone stairs",
    [STR_BOOK_SAVED_BONUS6] = "but first they pick strawberries among the stolen things",
    [STR_BOOK_PAIR_PRE] = "Out through the gate crept",
    [STR_BOOK_PAIR0] = "Dad and Majken.",
    [STR_BOOK_PAIR1] = "Dad and little Stina.",
    [STR_BOOK_PAIR2] = "Majken and little Stina.",
    [STR_BOOK_HOW_PRE] = "The players:",
    [STR_BOOK_HOW_TWO] = "two, at the same keyboard.",
    [STR_BOOK_HOW_ONE] = "only one, and the computer helped.",
    [STR_BOOK_HOW_NET] = "two, but each at their own computer.",
    [STR_BOOK_HOW_TV] = "a few by the TV, each with a phone.",
    [STR_BOOK_ME_PRE] = "And you were",
    [STR_BOOK_FRIEND_PRE] = "Your friend",
    [STR_BOOK_FRIEND_INVITE] = "got a secret code from you.",
    [STR_BOOK_FRIEND_CODE] = "had already given you a code.",
    [STR_BOOK_FRIEND_QUICK] = "was anyone who wanted to play.",
    [STR_BOOK_FRIEND_LIST] = "was already waiting somewhere.",
    [STR_BOOK_FRIEND_NEAR] = "sat at a Mac very close by.",
    [STR_BOOK_EASY_PRE] = "And they felt",
    [STR_BOOK_EASY_ON] = "a little jittery (easy mode).",
    [STR_BOOK_EASY_OFF] = "as brave as mountain trolls.",
    [STR_BOOK_TURN] = "Turn the page →",
    [STR_BOOK_ASK_SAVED] = "The Gnome yawns: \"Will you wake up where you fell asleep, or start over?\"",
    [STR_BOOK_ASK_PAIR] = "The Gnome wonders: \"Which two are sneaking out tonight?\"",
    [STR_BOOK_ASK_HOW] = "The Gnome counts on his fingers: \"How many of you are chasing Mosslurk?\"",
    [STR_BOOK_ASK_ME] = "The Gnome points: \"And who do you want to be?\"",
    [STR_BOOK_ASK_FRIEND] = "The Gnome peeks behind the stone: \"Where is your friend hiding?\"",
    [STR_BOOK_ASK_EASY] = "The Gnome winks: \"How brave do you feel tonight?\"",
    [STR_BOOK_ASK_TURN] = "The Gnome nods: \"Well then! Turn the page, and the story begins.\"",
    [STR_BOOK_BLANK] = "…",
    [STR_BOOK_HELP] = "↑ ↓ choose line · ← → change word · Enter turn page · Esc back",
    [STR_MENU_KEYCARD] = "Key card",
    [STR_TIP_NIGHT] = "The Gnome: See the pocket watch at the top? If you don't get there before the night is over, the trail goes cold. Hurry!",
    [STR_TIP_HORSE] = "Ouch! A creature took a Dala horse. A wild strawberry gives it back.",
    [STR_TIP_FLOWER] = "A Midsummer flower! Five kinds in the same level open a secret …",
    [STR_STOMP] = "Boing!",
    [STR_MUSH_BOUNCE] = "The toadstool throws you high!",
    [STR_PIT_FALL] = "Down the drop … back in a bubble!",
    [STR_LOG_CREAKS] = "It's creaking – the log is rotten!",
    [STR_SEESAW_THROW] = "Off you go on the seesaw!",
    [STR_NEST_BUMP] = "There was something in the nest box!",
    [STR_BURROW_IN] = "Down into the den …",
    [STR_BURROW_LOOT] = "The badger's pantry!",
    [STR_ROLL_COMES] = "Stones rolling – jump!",
    [STR_PINE_FALLS] = "The pine cone comes loose!",
    [STR_BOOK_JUL_PRE] = "It was",
    [STR_BOOK_JUL_ON] = "Christmas night,",
    [STR_BOOK_JUL_OFF] = "Midsummer night,",
    [STR_BOOK_JUL_POST] = "and Mosslurk had stolen the sounds from the garden.",
    [STR_BOOK_HELPER_PRE] = "If they got stuck",
    [STR_BOOK_HELPER_ON] = "the great tit whispered good advice.",
    [STR_BOOK_HELPER_OFF] = "they had to puzzle it out themselves.",
    [STR_BOOK_ASK_JUL] = "The Gnome looks out of the window: \"Is it Christmas in the story tonight, or Midsummer?\"",
    [STR_BOOK_ASK_HELPER] = "The Gnome scratches his beard: \"Shall the great tit whisper advice when you get stuck?\"",
    [STR_BOOK_ASK_KEYS] = "The Gnome holds up his hands: \"Here it says which keys do what. You can change them here too.\"",
    [STR_BOOK_KEYS_FM] = "F full screen · M sound on or off",
    [STR_BOOK_KEYS_F] = "F full screen",
    [STR_BOOK_KEYS_M] = "M sound on or off",
    [STR_BERRY_SPARE] = "Wild strawberry! A spare Dala horse",
    [STR_BERRY_FULL] = "Yum! All the Dala horses are already here.",
    [STR_BOOK_LANG_PRE] = "The story is told in",
    [STR_BOOK_LANG_SV] = "svenska.",
    [STR_BOOK_LANG_EN] = "English.",
    [STR_BOOK_ASK_LANG] = "The Gnome scratches his beard: \"Which language do you speak?\" (Tomten frågar vilket språk ni pratar.)",
    [STR_BOOK_EASY_BRAVE] = "the bravest in the whole parish (matches).",
    [STR_MENU_BRAVE_ON] = "Brave mode: on",
    [STR_MATCH_LEFT3] = "A match flares up, and the lantern shines again. The box still rattles.",
    [STR_MATCH_LEFT2] = "A match flares up, and the lantern shines again. Two matches left in the box.",
    [STR_MATCH_LEFT1] = "A match flares up, and the lantern shines again. Only one match left!",
    [STR_MATCH_LAST] = "The very last match! Take good care of the lantern now.",
    [STR_MATCH_FOUND] = "There was a match in the birch-bark box too. Into the matchbox it goes!",
    [STR_STORY_MATCHES_TITLE] = "The box is empty",
    [STR_STORY_MATCHES] =
        "The matchbox didn't rattle any more. The lantern went out, and the dark closed in "
        "around them.\n\n"
        "Far away Mosslurk sat on a stone counting the stolen sounds, one at a time, and he "
        "smiled in the dark.\n\n"
        "But stories can be read again. In a barn they found a new box with three matches, and they "
        "started over where this part of the night began.",
    [STR_HOLJE_TIP] = "The bog hole has no bottom … but in a dream there is always a way. Dare to stand still!",
    [STR_DREAM_BRIDGE] = "The mist from the dream still lies over the bog hole!",
    [STR_STORY_MYREN_BRAVE] = "\"And those who dream on the bog,\" said Grandma, \"go where no one awake can walk.\"",
    [STR_BOOK_PAIR_ALL] = "all three: Dad, Majken and little Stina.",
    [STR_MENU_RESTART_MATCH] = "Restart the level (costs a match)",
    [STR_MENU_REREAD_MATCH] = "Read the page again (costs a match)",
    [STR_REC_FLOWERS] = "Flowers missing here – ",
    [STR_REC_MISSED] = "Flowers you walked past – ",
    [STR_REC_ALL_FOUND] = "You have found all seven kinds in this level.",
    [STR_REC_AT_START] = "at the start: ",
    [STR_REC_AT_MIDDLE] = "in the middle: ",
    [STR_REC_AT_END] = "near the end: ",
    [STR_REC_WREATH] = "Wreath: all the flowers and all the stolen sounds in one and the same level.",
    [STR_REC_SECRETS] = "Hidden music boxes: ",
    [STR_STORY_NET_TITLE] = "The mist between them",
    [STR_STORY_NET] =
        "The mist rolled in from the forest, thick as wool, and for a while they couldn't see each other.\n\n"
        "\"Dad?\" called Majken.\n\n"
        "\"Majken?\" called Dad.\n\n"
        "When the mist lifted they stood side by side again. But one of them walked a little stiffly, as if asleep, "
        "and the great tit looked at them, puzzled.\n\n"
        "\"We'll keep going anyway,\" they said. \"Mosslurk mustn't get away.\"\n\n"
        "(The other player left the game. The computer now plays that character, and nothing is saved.)",
    [STR_STORY_RING_TITLE] = "The lantern men",
    [STR_STORY_RING] =
        "Out in the middle of the bog the lantern men were dancing in a ring. There were five of them, small and crooked, and each "
        "one carried its own light – they were the will-o'-the-wisps. From one of the lights came the sound of a "
        "whistle, the one Mosslurk had taken from the herd girl.\n\n"
        "\"Keep your eyes on the one that whistles,\" whispered Majken. \"They change places when they dance.\"\n\n"
        "\"And in the lantern's light you can see which ones are lying,\" said Dad.",
    [STR_RING_SHOW] = "The lantern men dance. Follow the light that whistles!",
    [STR_RING_ON] = "Nobody chose. They dance again …",
    [STR_RING_TURN] = "They turn! Keep your eyes on the right one.",
    [STR_RING_LAUGH] = "They laugh and dance on …",
    [STR_RING_WRONG] = "Wrong light! The lantern men laugh.",
    [STR_RING_RIGHT] = "Right light! It whistles.",
    [STR_RING_GIVES] = "The lantern men scatter and drop the whistle!",
    [STR_RING_TIP] = "Bring the lantern close: the false lights grin. The other hits the true one.",
    [STR_TROLL_ROARS] = "The troll bends down and roars!",
    [STR_TROLL_EARS] = "The bell! The troll covers its ears and backs away.",
    [STR_TROLL_VITTRA] = "A hill sprite sneaks after the bell! Scare her away.",
    [STR_TROLL_VITTRA_BELL] = "The hill sprite runs off with the bell!",
    [STR_TROLL_FAR] = "Too far away! The troll laughs.",
    [STR_TROLL_LAUGH] = "The troll laughs: it isn't roaring now.",
    [STR_TROLL_FLEES] = "The troll flees into the mountain and drops the birch-bark horn!",
    [STR_TROLL_TIP] = "Dad carries the bell close to the troll. When it roars: ring it with the key or a dandelion seed!",
    [STR_BELL_LIFTED] = "Dad lifts the church bell. It's heavy!",
    [STR_CART_RAS] = "Cave-in! The track ends.",
    [STR_CART_BEAM] = "Ouch! Dad bumped his head on the beam.",
    [STR_CART_GAP] = "The cart bumps down into the gap!",
    [STR_CART_VITTRA] = "A hill sprite on the rails!",
    [STR_CART_SCARED] = "The hill sprite jumps aside!",
    [STR_DROP_SHOT] = "Majken hits it just in time!",
    [STR_DROP_HIT] = "Ouch! Right on the head!",
    [STR_CHASE_NEAR_FOX] = "The fox is catching up with the barrow!",
    [STR_CHASE_NEAR_NACK] = "Something is swimming after you under the surface …",
    [STR_CHASE_NEAR_VITTRA] = "A hill sprite rolls up on the track beside you!",
    [STR_CHASE_GRAB] = "It took a sound out of the basket!",
    [STR_CHASE_NIP] = "It snaps at you, but the basket is empty!",
    [STR_BARROW_FENCE] = "Straight into the fence!",
    [STR_BARROW_HEN] = "Clucking and feathers!",
    [STR_BARROW_LINE] = "Majken got a shirt in the face!",
    [STR_BARROW_SCARED] = "The hen flaps out of the way!",
    [STR_STORY_KARRAN_TITLE] = "Down the hill",
    [STR_STORY_KARRAN] =
        "Mosslurk ran down the hill toward the meadow, faster than anyone could run. By the barn stood "
        "the Gnome's wheelbarrow.\n\n"
        "\"Hop in,\" said Dad, \"and I'll push!\"\n\n"
        "Majken sat down in the barrow, and off they went down the hill, past the fences and "
        "the hens and the washing hanging out to dry.",
    [STR_GLIDE_SHOVE] = "The wind pushes on!",
    [STR_HORSE_SHOVE] = "Hurry after the horse!",
    [STR_HORSE_BOLT] = "The horse bolts! Whoever sits in front calms it with down, slowly and in time.",
    [STR_HORSE_CALM] = "The horse calms down.",
    [STR_HORSE_UP] = "The horse climbs out of the pool!",
    [STR_STORY_HASTEN_TITLE] = "The white horse",
    [STR_STORY_HASTEN] =
        "Out on the bog a white horse stood grazing, pale as the mist. Mosslurk was already far "
        "away among the tussocks.\n\n"
        "\"It runs faster than we do,\" said Majken. \"But it wants to go down into the water.\"\n\n"
        "\"Then we'll jump off before that,\" said Dad.\n\n"
        "And so they climbed up, both of them, and the horse raced off across the bog.",
    [STR_STORY_FROET_TITLE] = "Over the treetops",
    [STR_STORY_FROET] =
        "Mosslurk climbed up the tallest spruce and jumped, and a dandelion seed as big as an "
        "umbrella carried him off over the forest.\n\n"
        "\"There are more over there,\" said Majken, pointing.\n\n"
        "They each took a seed and ran. The wind lifted them over the treetops, high above the moss, "
        "where the crows flew and someone was singing far away.",
    [STR_CART_SWITCH] = "The switch flips!",
    [STR_HEAP_UP] = "The heap rises out of the way for good!",
    [STR_CRACK_TIP] = "Majken crawls through the crack with {M3}. Dad is too big!",
    [STR_FENCE_TIP] = "The fence is too tight to crawl under. Majken runs and slides under with {M3}!",
    [STR_HOLE_TIP] = "The badger is digging holes in the path! Jump over them, or fill one in with Dad's belly flop.",
    [STR_HOLE_FILLED] = "The hole is filled in!",
    [STR_NET_INVITE] = "Invite another player",
    [STR_NET_JOIN] = "Join, code: ",
    [STR_NET_CODE] = "Your code: ",
    [STR_NET_INVITED] = "Ask the other player to choose Play over the internet and Join, and type the code. Waiting …",
    [STR_NET_LINK] = "Or send this link:",
    [STR_NET_JOIN_ASK] = "Type the code you were given, four digits:",
    [STR_NET_JOIN_GO] = "Join",
    [STR_NET_NO_CODE] = "Nobody is waiting with that code. Check the digits and try again.",
    [STR_NET_NO_RELAY] = "Playing over the internet isn't running yet.",
    [STR_NET_WITH] = "You are playing with ",
    [STR_NET_KIND_WEB] = " (web)",
    [STR_NET_KIND_MAC] = " (Mac)",
    [STR_NET_KIND_SDL] = " (computer)",
    [STR_NET_SOMEONE] = "another player",
    [STR_NET_NEAR] = "Play with ",
    [STR_NET_RECONNECTING] = "The connection was lost. Reconnecting …",
    [STR_NET_PEER_LOST] = "The other player's connection was lost. Waiting for it to come back …",
    [STR_NET_BACK] = "The connection is back!",
    [STR_NET_IN] = " in ",
    [STR_MENU_MUSIC_ALWAYS] = "Music: always",
    [STR_MENU_MUSIC_SOMETIMES] = "Music: sometimes",
    [STR_MENU_MUSIC_OFF] = "Music: off",
    [STR_BOT_TAKES] = "The computer plays ",
    [STR_BOT_TAKES_KEY] = " – press a key to take over again",
    [STR_UPDATE_AVAILABLE] = "A new version is ready – get it",
    [STR_UPDATE_FETCHING] = "Getting the new version … ",
    [STR_UPDATE_DONE] = "Done! Quit and start the new one",
    [STR_UPDATE_FAILED] = "The download failed – try again",
    [STR_NET_ALONE] = "The other player didn't come back. The computer plays ",
    [STR_NET_AWAY] = "The computer played your character while the window was hidden.",
    [STR_TRIP_TIP] = "A tripwire! Jump over them, or blow them away with dandelion seeds.",
    [STR_MOSSBALL_TIP] = "Mosslurk threw a moss ball! It turns into a swaying mat. Don't stand still on it.",
    [STR_MAGPIE_TIP] = "The magpie snatched a flower! Hit it and it drops the flower.",
    [STR_MAGPIE_STOLE] = "The magpie snatched a flower!",
    [STR_MAGPIE_DROP] = "The magpie dropped the flower!",
    [STR_VATTE_TIP] = "The hill sprite curled up into a stone! Dad opens it with a belly flop, or hit it from a distance.",
    [STR_QUAG_TIP] = "Quaking bog! The ground sways and sinks. Don't stand still!",
    [STR_FOG_TIP] = "The mist! The platforms only show up close to you. Whoever goes first shows the way.",
    [STR_BUSH_TIP] = "Dad pushes through the bush. Majken crawls, or jumps over.",
    [STR_OWL_TIP] = "The owl swoops at whoever stands still! Keep moving, or stand under the branches.",
    [STR_FENCE_OPEN] = "The gate stands open for good!",
    [STR_CHIME_RUNG] = "A chime rings over the hill, and the things answer!",
    [STR_CHIME_TIP] = "Stand by the frame and press {L3} or {M3}: the sound wakes the things on the hill.",
    [STR_CHASE_HILLTOP] = "Up toward the top of the hill …",
    [STR_DAWN_SHOVE] = "The dawn light pushes on!",
    [STR_DAWN_FLOWER] = "The dawn light pushes on, and a flower fell!",
    [STR_DAWN_CHASE_TIP] = "He's running for the top! Keep up with the sun and hit him with the key or the dandelion seeds.",
    [STR_KULLE_OUT] = "Out of the heap!",
    [STR_KULLE_SIT] = "He can't go on. He sits down …",
    [STR_FINALE_SAD] = "Mosslurk is sad. What can you give him?",
    [STR_FINALE_TIP] = "Pick up a gift and carry it to Mosslurk.",
    [STR_FINALE_BOUQUET] = "Achoo! He sneezes, and the flowers fly every which way.",
    [STR_FINALE_HORSE] = "He wants to ride the Dala horse, but it's too small. He tumbles over.",
    [STR_FINALE_AGAIN] = "He's just as sad. Try something else!",
    [STR_FINALE_MELODY] = "You play the music box's tune on all the sounds you have found …",
    [STR_FINALE_GIVE] = "Mosslurk smiles shyly and holds out the music box.",
    [STR_FINALE_DANCE] = "He is invited to the Midsummer party, and he dances!",
    [STR_FINALE_GUESTS] = "The Gnome, the wood-wife, the Nix, the lantern men and the mountain troll come too!",
    [STR_KULLE_TIP] = "One stands by the heap he's hiding in, the other waits where he'll run!",
    [STR_STORY_SOLUPPGANG_TITLE] = "Toward the sunrise",
    [STR_STORY_SOLUPPGANG] =
        "At the very top of the hill the path came to an end. There lay Mosslurk's nest, made of everything he had taken: "
        "kettles and bells, stools and spinning wheels, and in the middle of it all the music box.\n\n"
        "\"Now he can't run any farther,\" whispered Majken.\n\n"
        "The great tit sat on one of the heaps and peeped. It knew where he was.",
    [STR_STORY_GRYNING_TITLE] = "The dawn chase",
    [STR_STORY_GRYNING] =
        "At the very top of the hill something glimmered, and there ran Mosslurk with the music box under his arm. "
        "Behind Dad and Majken the sun rose over the forest.\n\n"
        "\"Now he can't hide any longer,\" said Dad. \"The sun will catch up with him.\"\n\n"
        "But the sun caught up with them too. Whoever fell behind got the dawn light at their back, and it "
        "pushed.",
    [STR_STORY_KULLEN_TITLE] = "Mosslurk's Hill",
    [STR_STORY_KULLEN] =
        "Beyond the mountain the ground sloped down toward a mossy hill, and the sky behind it had begun "
        "to grow light. Everywhere lay things Mosslurk had carried home: bells and jingle bells, kettles, "
        "a spinning wheel and old chairs in heaps.\n\n"
        "\"It's so quiet,\" whispered Majken. \"Everything that usually makes a sound is completely silent.\"\n\n"
        "Along the path stood empty frames. Dad looked at the jingle bell, the cowbell, the fiddle, the whistle "
        "and the birch-bark horn they had got back during the night.\n\n"
        "\"Then we'll have to make the sounds for them,\" he said.",
    [STR_STORY_GRUVAN_TITLE] = "The mine cart",
    [STR_STORY_GRUVAN] =
        "Behind the gate an old mine cart stood on the rails, and far down the tunnel came a squeal: "
        "Mosslurk had taken a cart of his own.\n\n"
        "\"Hop in,\" said Dad. \"You switch the tracks, Majken, and I'll duck under the beams.\"\n\n"
        "The hill folk's tunnels branched off every which way, and on the side tracks something glimmered and rang.",
    [STR_STORY_TROLLET_TITLE] = "The mountain troll",
    [STR_STORY_TROLLET] =
        "Deep under the mountain stood a gate of stone, and in front of it stood a troll. It was "
        "bigger than the barn at home, with moss in its hair and a nose like a knobbly root. Behind the gate waited "
        "the mine cart, and somewhere in there Mosslurk was running.\n\n"
        "\"Trolls can't stand the sound of bells,\" whispered Dad. \"Every churchyard knows that.\"\n\n"
        "And the church bell that Mosslurk had dropped still lay on the path behind them.",
    [STR_STORY_RADET_TITLE] = "The wood-wife",
    [STR_STORY_RADET] =
        "There she stood in a clearing: a beautiful woman with long hair, smiling and singing. Behind her "
        "a cowbell hung from a branch – one that Mosslurk had stolen and left with her.\n\n"
        "\"Whoever she looks at must hold her gaze,\" said Dad, \"while the other sneaks around. "
        "A wood-wife is only beautiful from the front. Her back is hollow as a rotten stump, and she "
        "never wants to show it. One hit on the back, and she'll run.\"",
    [STR_BONUS_RAIN] = "Strawberry rain! But a hill sprite woke up.",
    [STR_BONUS_BEAT] = "The strawberries only show in time with the music.",
    [STR_BONUS_CAT] = "The Gnome's cat snatches the strawberries nobody got to!",
    [STR_BONUS_STONES] = "The stones are put back every round. Build the stairs again!",
    [STR_MENU_PLAY] = "Play",
    [STR_MENU_SETTINGS] = "Settings",
    [STR_SPLASH_SUB] = "A Midsummer night's tale, for one to three",
    [STR_SPLASH_PRESS] = "Press any key",
    [STR_END_TITLE] = "The End",
    [STR_END_SOUNDS] = "Stolen sounds that came home: ",
    [STR_END_VOICES] = "Voices in the music: ",
    [STR_END_THANKS] = "Thank you for playing!",
    [STR_TITLE_KNOCK] = "Knock!",
};
