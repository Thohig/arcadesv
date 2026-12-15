/* The texts that change with the pair, in English (strings_sv_pair.c's ids and tables): the
   Gnome's tips, the story pages and the hints that name a figure or what it carries. {L..} are
   the keys of the one in place 0, {M..} of the one in place 1. */
#include "strings.h"

/* ---- Lasse + Stina: Dad carries, lifts and has the key; Stina rides, pushes, whistles ---- */
const char *const STRINGS_EN_LASSE_STINA[STR_COUNT] = {
    [STR_KEYS_LASSE] = "Dad: attack swings the key, down in the air belly flop, down+attack the pocket watch, attack with Stina on his shoulders throws her.",
    [STR_KEYS_MAJKEN] = "Stina: attack blows a sound wave on the willow whistle, down+attack a long note, down crawls. Jump down onto Dad: up on his shoulders, jump high, down to get off.",

    [STR_TOMTE_0] = "The Gnome: The tufts of moss are his tracks. Follow them! Dad walks with {L0} {L1} and Stina with {M0} {M1}.",
    [STR_TOMTE_1] = "The Gnome: Up onto the hay rack! Dad jumps with {L2} and Stina with {M2}.",
    [STR_TOMTE_3] = "The Gnome: A hill sprite! Dad swings the steel key, {L4}, and Stina blows a sound wave on her willow whistle with {M4}.",
    [STR_TOMTE_4] = "The Gnome: Stina, jump down onto Dad's shoulders! From there you reach high with {M2}, and Dad's {L4} throws you.",
    [STR_TOMTE_6] = "The Gnome: Stina crawls under low things with {M3}, and {M3} with {M4} blows a long note that scares the birds away.",
    [STR_TOMTE_11] = "The Gnome: Take the lantern; whoever carries it has one hand free. The will-o'-the-wisps fall asleep at Stina's long note, {M3} with {M4}.",

    [STR_STONE_TOWER] = "Dad lifts the stone – with Stina on it!",
    [STR_TOWER_TIP] = "The slab on the ledge opens the roots. Stina on a stone – and Dad lifts the stone!",
    [STR_TROLL_TIP] = "Dad carries the bell close to the troll. When it roars: ring it with the key or a sound wave!",
    [STR_DROP_SHOT] = "Stina blows it away in time!",
    [STR_BARROW_LINE] = "Stina got a shirt in her face!",
    [STR_CRACK_TIP] = "Stina crawls through the crack with ↓. Dad is too big!",
    [STR_FENCE_TIP] = "The fence is tight, but Stina is so small she crawls under it with ↓!",
    [STR_VATTE_TIP] = "The hill sprite curled up into a stone! Dad opens it with a belly flop, or blow at it from a distance.",
    [STR_BUSH_TIP] = "Dad pushes his way through the bush. Stina crawls, or jumps over.",
    [STR_TRIP_TIP] = "A tripwire! Jump over them, or blow them away with the willow whistle.",
    [STR_CHASE_TIP] = "He's running for the forest! Hit him with the key or the sound waves.",
    [STR_DAWN_CHASE_TIP] = "He's running for the top! Keep up with the sun and hit him with the key or the sound waves.",
    [STR_RADE_TIP] = "The wood-wife is luring you! Run over and take the other one's hand, or hit her with the key or the sound waves.",

    [STR_STORY_INTRO] =
        "While the family danced around the maypole, someone crept out through the house. It was Mosslurk, "
        "the lonely creature of the forest, and under his arm he carried Grandma's music box.\n\n"
        "He had taken other sounds that night too: bells, a cowbell and a whistle – everything that "
        "rang and chimed. Majken had fallen asleep in the hammock, so Dad took Grandpa's steel key and pocket watch, "
        "and little sister Stina took her willow whistle and her lantern. The trail of moss led out into the night. "
        "The music box had to be home before sunrise – or it would stay under his hill forever.",
    [STR_STORY_DAWN] =
        "While they lingered, the moss dried, and Mosslurk's trail faded away. But stories can be read again: Dad and "
        "Stina start over where this part of the night began, and the night is just as young as it was then.",
    [STR_STORY_END] =
        "And so the music box came home at last. Mosslurk had not been wicked, only lonely, and the silence in the "
        "forest had been too big for him.\n\n"
        "That evening he danced around the maypole with Dad and Stina – and Majken, who had woken up in the "
        "hammock – and all the sounds he had taken played along.",
    [STR_STORY_NACKEN] =
        "The brook ran out into another tarn, and there sat the Nix on a stone, playing. Mosslurk crept past behind "
        "him – but one of the stolen bells had got caught in the Nix's hair.\n\n"
        "Grandpa used to say that steel in the water binds the Nix, but only when the fiddle falls silent. Stina "
        "promised to blow the notes away.",
    [STR_STORY_BACKEN] =
        "Where the tarn ended, a brook ran out into the forest, and Mosslurk sat down on a big lily pad and let "
        "the current carry him.\n\n"
        "Dad and Stina each took a pad and followed, like rafts. Watch out for the stones, the branches and the "
        "whirlpools – and pick up the sounds that float by!",
    [STR_STORY_MYREN] =
        "Beyond the tarn the forest ended, and the bog spread out in the dark. The night there was so black you "
        "couldn't see your own feet, for the mist lay thick over the moss. Where the path began, a lantern stood "
        "shining.\n\n"
        "\"Tread carefully,\" said Dad. \"The moss sways, and if you stand still too long, you sink. And whoever "
        "carries the lantern has no hand free to fight.\"\n\n"
        "Out over the water, little lights were dancing. They were beautiful, but Stina remembered what Grandma "
        "always said: never follow a will-o'-the-wisp.",
    [STR_STORY_BERGET] =
        "The whistle lay safe in Stina's pocket, next to her own willow whistle, but Mosslurk's tracks led on, up "
        "towards the mountain. That was where the hill folk who had been scurrying about all night had their "
        "tunnels, and deep inside lived the mountain troll. Someone had hidden the church bell there.\n\n"
        "\"Speak softly in the caves,\" said Dad. \"The hill folk can't stand noise, and the roof is old.\"\n\n"
        "The path was full of stones. Dad spat on his hands and lifted the first one.",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Seven kinds of flowers lay in Stina's bouquet, and then something happened. The maypole in the yard began "
        "to spin by itself, and the wreaths on its arms swung round like a merry-go-round. In the grass below, "
        "Midsummer wild strawberries glowed, more than anyone could count.\n\n"
        "\"Just for a little while,\" said Dad. \"Mosslurk won't run far in a minute.\"\n\n"
        "But the Gnome's cat was already sitting there waiting, and it likes wild strawberries too.",
    [STR_STORY_BONUS_TJARNEN] =
        "The tarn lay smooth as glass, and in the middle of it the lily pads were dancing, up and down, twice as "
        "fast as before. On every pad lay a wild strawberry.\n\n"
        "\"They're dancing for us,\" said Stina. \"Come on!\"",
    [STR_STORY_BONUS_MYREN] =
        "In the dark of the bog the will-o'-the-wisps lit up, one after another, and where they hovered lay wild "
        "strawberries.\n\n"
        "\"Not all of them,\" said Dad. \"Some of them only want to lure us out into the pools.\"\n\n"
        "Stina held her lantern high.",
    [STR_STORY_BONUS_KULLEN] =
        "On the hill lay everything Mosslurk had taken, on shelves and in heaps. Between the kettles and the "
        "spinning wheels grew wild strawberries.\n\n"
        "\"Careful,\" whispered Stina. \"The hill folk are keeping watch.\"",
    [STR_STORY_BATEN] =
        "Where the brook ran into the tarn, an old rowing boat lay moored to an alder. Far out on the black water, "
        "Mosslurk glided along on his lily pad, towards the place where the fiddle was playing.\n\n"
        "\"You take the right oar,\" said Dad. \"I'll take the left.\"\n\n"
        "\"And if only one of us rows?\" asked Stina.\n\n"
        "\"Then we go round in circles,\" said Dad. \"So we'll have to row in time.\"",
    [STR_STORY_GANGARNA] =
        "Inside the mountain the tunnel split in two, one up on a ledge and one down by the floor. Between them "
        "the rock was thick, and each tunnel was shut off by hatches.\n\n"
        "\"A plate up there opens a hatch down here,\" said Dad, pointing.\n\n"
        "\"Then I'll take the top one,\" said Stina. \"And we'll open the way for each other.\"",
    [STR_STORY_SECRET6] =
        "Now he sits on the hill with his sack full of sounds, and the music box in his lap.\n\n"
        "He thinks that whoever has all the sounds will never be lonely.\n\n"
        "But somewhere in the forest, two are running after him. A dad and his littlest girl, who have not "
        "given up. Perhaps that is just what he has been waiting for.",
    [STR_STORY_NET] =
        "The mist rolled in from the forest, thick as wool, and for a while they couldn't see each other.\n\n"
        "\"Dad?\" called Stina.\n\n"
        "\"Stina?\" called Dad.\n\n"
        "When the mist lifted, they stood side by side again. But one of them walked a little stiffly, as if "
        "asleep, and the great tit looked at them, puzzled.\n\n"
        "\"We'll go on anyway,\" they said. \"Mosslurk mustn't get away.\"\n\n"
        "(The other player dropped off the network. The computer now plays that character, and nothing is saved.)",
    [STR_STORY_RING] =
        "Far out on the bog, the lantern men were dancing in a ring. There were five of them, small and crooked, "
        "and each one carried a light of his own – they were the will-o'-the-wisps. From one of the lights came the "
        "sound of a whistle, the one Mosslurk had taken from the herd girl.\n\n"
        "\"Keep your eyes on the one that whistles,\" whispered Stina. \"They change places when they dance.\"\n\n"
        "\"And in the lantern's light you can see which ones are lying,\" said Dad.",
    [STR_STORY_KARRAN] =
        "Mosslurk ran down the slope towards the meadow, faster than anyone could run. By the barn stood the "
        "Gnome's wheelbarrow.\n\n"
        "\"Jump in,\" said Dad, \"and I'll push!\"\n\n"
        "Stina sat down in the barrow, and off they went down the slope, past the fences and the hens and the "
        "washing hung out to dry.",
    [STR_STORY_HASTEN] =
        "Out on the bog a white horse stood grazing, pale as the mist. Mosslurk was already far away among the "
        "tussocks.\n\n"
        "\"It runs faster than we do,\" said Stina. \"But it wants to go down into the water.\"\n\n"
        "\"Then we jump off before it does,\" said Dad.\n\n"
        "And so they both climbed on, and the horse raced away across the bog.",
    [STR_STORY_FROET] =
        "Mosslurk climbed to the top of the tallest spruce and jumped, and a dandelion seed as big as an umbrella "
        "carried him away over the forest.\n\n"
        "\"There are more over there,\" said Stina, pointing.\n\n"
        "They each took a seed and ran. The wind lifted them over the treetops, high above the moss, where the "
        "crows flew and someone was singing far away.",
    [STR_STORY_SOLUPPGANG] =
        "At the very top of the hill the path came to an end. There lay Mosslurk's nest, made of everything he had "
        "taken: kettles and bells, stools and spinning wheels, and in the middle of it all, the music box.\n\n"
        "\"Now he can't run any further,\" whispered Stina.\n\n"
        "The great tit sat on one of the heaps and peeped. It knew where he was.",
    [STR_STORY_GRYNING] =
        "At the very top of the hill something glimmered, and there ran Mosslurk with the music box under his "
        "arm. Behind Dad and Stina the sun was rising over the forest.\n\n"
        "\"Now he can't hide any longer,\" said Dad. \"The sun will catch up with him.\"\n\n"
        "But the sun caught up with them too. Whoever fell behind got the dawn light at their back, and it pushed.",
    [STR_STORY_KULLEN] =
        "Beyond the mountain the ground sloped down towards a mossy hill, and the sky behind it had begun to grow "
        "light. Everywhere lay things Mosslurk had carried home: bells and jingle bells, kettles, a spinning wheel "
        "and old chairs in heaps.\n\n"
        "\"It's so quiet,\" whispered Stina. \"Everything that usually makes a sound is completely silent.\"\n\n"
        "Along the path stood empty stands. Dad looked at the jingle bell, the cowbell, the fiddle, the whistle and "
        "the birch-bark horn they had got back during the night.\n\n"
        "\"Then we'll have to sound them ourselves,\" he said.",
    [STR_STORY_GRUVAN] =
        "Behind the gate an old mine cart stood on the rails, and far down the tunnel came a squeal: Mosslurk had "
        "taken a cart of his own.\n\n"
        "\"Jump in,\" said Dad. \"You switch the tracks, Stina, and I'll duck the beams.\"\n\n"
        "The hill folk's tunnels branched off in every direction, and on the side tracks something glimmered and "
        "chimed.",
};

/* ---- Majken + Stina: no Dad. Majken carries Stina on her back, lifts and has the slingshot;
        nobody has the key, the watch or the belly flop ---- */
const char *const STRINGS_EN_MAJKEN_STINA[STR_COUNT] = {
    [STR_KEYS_LASSE] = "Majken: attack slingshot, down while running slide, down+attack dandelion, down by a stone lifts it, attack with Stina on her back throws her.",
    [STR_KEYS_MAJKEN] = "Stina: attack blows a sound wave on the willow whistle, down+attack a long note, down crawls. Jump down onto Majken: up on her back, jump high, down to get off.",

    [STR_TOMTE_0] = "The Gnome: The tufts of moss are his tracks. Follow them! Majken walks with {L0} {L1} and Stina with {M0} {M1}.",
    [STR_TOMTE_1] = "The Gnome: Up onto the hay rack! Majken jumps with {L2} and Stina with {M2}.",
    [STR_TOMTE_3] = "The Gnome: A hill sprite! Majken shoots pinecones with {L4}, and Stina blows a sound wave on her willow whistle with {M4}.",
    [STR_TOMTE_4] = "The Gnome: Stina, jump down onto Majken's back! From there you reach high with {M2}, and Majken's {L4} throws you up.",
    [STR_TOMTE_5] = "The Gnome: Majken, run and press {L3}. A slide tackle goes under anything low.",
    [STR_TOMTE_6] = "The Gnome: Majken blows sleepy dandelion seeds with {L3} and {L4}. Stina blows a long note with {M3} and {M4}, and the birds fly away.",
    [STR_TOMTE_8] = "The Gnome: There he is! Without Dad's pocket watch he never stands still, so stay close behind him – the night is rushing by.",
    [STR_TOMTE_11] = "The Gnome: Take the lantern; whoever carries it has one hand free. The will-o'-the-wisps fall asleep at Majken's dandelion seeds, {L3} with {L4}, and at Stina's long note, {M3} with {M4}.",
    [STR_TOMTE_12] = "The Gnome: Majken lifts stones with {L3}. If one is stuck, her slide tackle knocks it loose.",

    [STR_STONE_LIFTED] = "Majken lifts the stone!",
    [STR_STONE_TIP] = "Majken lifts a stone with down, throws it with attack and puts it down with down again. Set it down as a step, or on the flat slab by the gate.",
    [STR_STONE_TOWER] = "Majken lifts the stone – with Stina on it!",
    [STR_TOWER_TIP] = "The slab on the ledge opens the roots. Stina on a stone – and Majken lifts the stone!",
    [STR_STONE_STUCK] = "It's stuck in the rock – maybe a slide tackle?",
    [STR_TROLL_TIP] = "Majken carries the bell close to the troll. When it roars: ring it with a pinecone or a sound wave!",
    [STR_BELL_LIFTED] = "Majken lifts the church bell. It's heavy!",
    [STR_CART_BEAM] = "Ouch! Majken bumped her head on the beam.",
    [STR_DROP_SHOT] = "Hit just in time!",
    [STR_BARROW_LINE] = "Stina got a shirt in her face!",
    [STR_CRACK_TIP] = "Majken and Stina crawl through the crack with ↓.",
    [STR_FENCE_TIP] = "The fence is tight. Stina crawls under it with ↓, and Majken runs and slides under!",
    [STR_VATTE_TIP] = "The hill sprite curled up into a stone! Back away, and hit it from a distance when it uncurls.",
    [STR_BUSH_TIP] = "The bush is too thick to push through. Crawl under it, or jump over.",
    [STR_HOLE_TIP] = "The badger is digging holes in the path! Jump over them.",
    [STR_TRIP_TIP] = "A tripwire! Jump over them, or knock them away with the slingshot or the willow whistle.",
    [STR_NACK_TIP] = "Ride out on the lily pad when the fiddle falls silent, and hit the Nix with pinecones or sound waves.",
    [STR_CHASE_TIP] = "He's running for the forest! Hit him with the pinecones or the sound waves.",
    [STR_DAWN_CHASE_TIP] = "He's running for the top! Keep up with the sun and hit him with the pinecones or the sound waves.",
    [STR_RADE_TIP] = "The wood-wife is luring you! Run over and take the other one's hand, or hit her with the pinecones or the sound waves.",

    [STR_STORY_INTRO] =
        "While the family danced around the maypole, someone crept out through the house. It was Mosslurk, "
        "the lonely creature of the forest, and under his arm he carried Grandma's music box.\n\n"
        "He had taken other sounds that night too: bells, a cowbell and a whistle – everything that "
        "rang and chimed. Dad was still at the dance, so the sisters went on their own: Majken took her slingshot, and "
        "little sister Stina took her willow whistle and her lantern. The trail of moss led out into the night. "
        "The music box had to be home before sunrise – or it would stay under his hill forever.",
    [STR_STORY_DAWN] =
        "While they lingered, the moss dried, and Mosslurk's trail faded away. But stories can be read again: Majken "
        "and Stina start over where this part of the night began, and the night is just as young as it was then.",
    [STR_STORY_END] =
        "And so the music box came home at last. Mosslurk had not been wicked, only lonely, and the silence in the "
        "forest had been too big for him.\n\n"
        "That evening he danced around the maypole with Majken and Stina, and with Dad, who had never seen them "
        "so proud. All the sounds he had taken played along.",
    [STR_STORY_NACKEN] =
        "The brook ran out into another tarn, and there sat the Nix on a stone, playing. Mosslurk crept past behind "
        "him – but one of the stolen bells had got caught in the Nix's hair.\n\n"
        "Grandpa used to say that steel in the water binds the Nix, but the steel key was at home with Dad.\n\n"
        "\"Then pinecones and notes will have to do,\" said Majken. \"But only when the fiddle falls silent.\"",
    [STR_STORY_BACKEN] =
        "Where the tarn ended, a brook ran out into the forest, and Mosslurk sat down on a big lily pad and let "
        "the current carry him.\n\n"
        "Majken and Stina each took a pad and followed, like rafts. Watch out for the stones, the branches and the "
        "whirlpools – and pick up the sounds that float by!",
    [STR_STORY_MYREN] =
        "Beyond the tarn the forest ended, and the bog spread out in the dark. The night there was so black you "
        "couldn't see your own feet, for the mist lay thick over the moss. Where the path began, a lantern stood "
        "shining.\n\n"
        "\"Tread carefully,\" said Majken, just as Dad always said. \"The moss sways, and if you stand still too long, "
        "you sink. And whoever carries the lantern has no hand free to fight.\"\n\n"
        "Out over the water, little lights were dancing. They were beautiful, but Stina remembered what Grandma "
        "always said: never follow a will-o'-the-wisp.",
    [STR_STORY_BERGET] =
        "The whistle lay safe in Stina's pocket, next to her own willow whistle, but Mosslurk's tracks led on, up "
        "towards the mountain. That was where the hill folk who had been scurrying about all night had their "
        "tunnels, and deep inside lived the mountain troll. Someone had hidden the church bell there.\n\n"
        "\"Speak softly in the caves,\" said Majken. \"The hill folk can't stand noise, and the roof is old.\"\n\n"
        "The path was full of stones. Majken spat on her hands, just like Dad, and lifted the first one.",
    [STR_STORY_RADET] =
        "In a clearing she stood: a beautiful woman with long hair, smiling and singing. Behind her a cowbell hung "
        "from a branch – one that Mosslurk had stolen and left with her.\n\n"
        "\"Whoever she looks at has to hold her gaze,\" said Majken, \"while the other one sneaks round. A wood-wife "
        "is only beautiful from the front. Her back is hollow like a rotten stump, and she never wants to show it. "
        "One hit on the back, and she flees.\"",
    [STR_STORY_TROLLET] =
        "Deep under the mountain stood a gate of stone, and in front of it stood a troll. It was bigger than the "
        "barn at home, with moss in its hair and a nose like a knobbly root. Behind the gate the mine cart was "
        "waiting, and somewhere in there Mosslurk was running.\n\n"
        "\"Trolls can't stand the ringing of bells,\" whispered Majken. \"Dad says so, and every churchyard knows "
        "it.\"\n\n"
        "And the church bell Mosslurk had dropped still lay on the path behind them.",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Seven kinds of flowers lay in Stina's bouquet, and then something happened. The maypole in the yard began "
        "to spin by itself, and the wreaths on its arms swung round like a merry-go-round. In the grass below, "
        "Midsummer wild strawberries glowed, more than anyone could count.\n\n"
        "\"Just for a little while,\" said Majken. \"Mosslurk won't run far in a minute.\"\n\n"
        "But the Gnome's cat was already sitting there waiting, and it likes wild strawberries too.",
    [STR_STORY_BONUS_SKOGEN] =
        "Out among the spruces the dandelion seeds stood so thick that it looked like snow. The wind picked up, and "
        "the seeds rose towards the treetops, where the wild strawberries glowed like little lanterns.\n\n"
        "\"Just one minute,\" said Majken. \"Then we run after Mosslurk again.\"",
    [STR_STORY_BONUS_TJARNEN] =
        "The tarn lay smooth as glass, and in the middle of it the lily pads were dancing, up and down, twice as "
        "fast as before. On every pad lay a wild strawberry.\n\n"
        "\"They're dancing for us,\" said Stina. \"Come on!\"",
    [STR_STORY_BONUS_MYREN] =
        "In the dark of the bog the will-o'-the-wisps lit up, one after another, and where they hovered lay wild "
        "strawberries.\n\n"
        "\"Not all of them,\" said Majken. \"Some of them only want to lure us out into the pools.\"\n\n"
        "Stina held her lantern high.",
    [STR_STORY_BONUS_BERGET] =
        "Under the mountain the stones lay in heaps, and up on the cliffs wild strawberries grew in every "
        "crack.\n\n"
        "\"I'll build a staircase,\" said Majken, lifting the first stone. \"You pick.\"\n\n"
        "But the roof above them creaked when she dropped it.",
    [STR_STORY_BONUS_KULLEN] =
        "On the hill lay everything Mosslurk had taken, on shelves and in heaps. Between the kettles and the "
        "spinning wheels grew wild strawberries.\n\n"
        "\"Careful,\" whispered Stina. \"The hill folk are keeping watch.\"",
    [STR_STORY_BATEN] =
        "Where the brook ran into the tarn, an old rowing boat lay moored to an alder. Far out on the black water, "
        "Mosslurk glided along on his lily pad, towards the place where the fiddle was playing.\n\n"
        "\"You take the right oar,\" said Majken. \"I'll take the left.\"\n\n"
        "\"And if only one of us rows?\" asked Stina.\n\n"
        "\"Then we go round in circles,\" said Majken. \"So we'll have to row in time.\"",
    [STR_STORY_GANGARNA] =
        "Inside the mountain the tunnel split in two, one up on a ledge and one down by the floor. Between them "
        "the rock was thick, and each tunnel was shut off by hatches.\n\n"
        "\"A plate up there opens a hatch down here,\" said Majken, pointing.\n\n"
        "\"Then I'll take the top one,\" said Stina. \"And we'll open the way for each other.\"",
    [STR_STORY_SECRET6] =
        "Now he sits on the hill with his sack full of sounds, and the music box in his lap.\n\n"
        "He thinks that whoever has all the sounds will never be lonely.\n\n"
        "But somewhere in the forest, two are running after him. Two sisters, who have not given up. Perhaps "
        "that is just what he has been waiting for.",
    [STR_STORY_NET] =
        "The mist rolled in from the forest, thick as wool, and for a while they couldn't see each other.\n\n"
        "\"Majken?\" called Stina.\n\n"
        "\"Stina?\" called Majken.\n\n"
        "When the mist lifted, they stood side by side again. But one of them walked a little stiffly, as if "
        "asleep, and the great tit looked at them, puzzled.\n\n"
        "\"We'll go on anyway,\" they said. \"Mosslurk mustn't get away.\"\n\n"
        "(The other player dropped off the network. The computer now plays that character, and nothing is saved.)",
    [STR_STORY_RING] =
        "Far out on the bog, the lantern men were dancing in a ring. There were five of them, small and crooked, "
        "and each one carried a light of his own – they were the will-o'-the-wisps. From one of the lights came the "
        "sound of a whistle, the one Mosslurk had taken from the herd girl.\n\n"
        "\"Keep your eyes on the one that whistles,\" whispered Stina. \"They change places when they dance.\"\n\n"
        "\"And in the lantern's light you can see which ones are lying,\" said Majken.",
    [STR_STORY_KARRAN] =
        "Mosslurk ran down the slope towards the meadow, faster than anyone could run. By the barn stood the "
        "Gnome's wheelbarrow.\n\n"
        "\"Jump in,\" said Majken, \"and I'll push!\"\n\n"
        "Stina sat down in the barrow, and off they went down the slope, past the fences and the hens and the "
        "washing hung out to dry.",
    [STR_STORY_HASTEN] =
        "Out on the bog a white horse stood grazing, pale as the mist. Mosslurk was already far away among the "
        "tussocks.\n\n"
        "\"It runs faster than we do,\" said Stina. \"But it wants to go down into the water.\"\n\n"
        "\"Then we jump off before it does,\" said Majken.\n\n"
        "And so they both climbed on, and the horse raced away across the bog.",
    [STR_STORY_FROET] =
        "Mosslurk climbed to the top of the tallest spruce and jumped, and a dandelion seed as big as an umbrella "
        "carried him away over the forest.\n\n"
        "\"There are more over there,\" said Stina, pointing.\n\n"
        "They each took a seed and ran. The wind lifted them over the treetops, high above the moss, where the "
        "crows flew and someone was singing far away.",
    [STR_STORY_SOLUPPGANG] =
        "At the very top of the hill the path came to an end. There lay Mosslurk's nest, made of everything he had "
        "taken: kettles and bells, stools and spinning wheels, and in the middle of it all, the music box.\n\n"
        "\"Now he can't run any further,\" whispered Stina.\n\n"
        "The great tit sat on one of the heaps and peeped. It knew where he was.",
    [STR_STORY_GRYNING] =
        "At the very top of the hill something glimmered, and there ran Mosslurk with the music box under his "
        "arm. Behind Majken and Stina the sun was rising over the forest.\n\n"
        "\"Now he can't hide any longer,\" said Majken. \"The sun will catch up with him.\"\n\n"
        "But the sun caught up with them too. Whoever fell behind got the dawn light at their back, and it pushed.",
    [STR_STORY_KULLEN] =
        "Beyond the mountain the ground sloped down towards a mossy hill, and the sky behind it had begun to grow "
        "light. Everywhere lay things Mosslurk had carried home: bells and jingle bells, kettles, a spinning wheel "
        "and old chairs in heaps.\n\n"
        "\"It's so quiet,\" whispered Stina. \"Everything that usually makes a sound is completely silent.\"\n\n"
        "Along the path stood empty stands. Majken looked at the jingle bell, the cowbell, the fiddle, the whistle "
        "and the birch-bark horn they had got back during the night.\n\n"
        "\"Then we'll have to sound them ourselves,\" she said.",
    [STR_STORY_GRUVAN] =
        "Behind the gate an old mine cart stood on the rails, and far down the tunnel came a squeal: Mosslurk had "
        "taken a cart of his own.\n\n"
        "\"Jump in,\" said Majken. \"You switch the tracks, Stina, and I'll duck the beams.\"\n\n"
        "The hill folk's tunnels branched off in every direction, and on the side tracks something glimmered and "
        "chimed.",
};

/* ---- the Christmas night's, for the same two pairs ---- */
const char *const STRINGS_EN_JUL_LASSE_STINA[STR_COUNT] = {
    [STR_TOMTE_0] = "The Christmas Gnome: The moss in the snow is his track, follow it and bring him back! Dad walks with {L0} {L1} and Stina with {M0} {M1}.",
    [STR_TOMTE_1] = "The Christmas Gnome: Up onto the hay rack, hop and hey! Dad jumps with {L2} and Stina with {M2}.",
    [STR_TOMTE_3] = "The Christmas Gnome: A hill sprite in the snow! Dad swings the steel key, {L4}, and Stina rings her jingle bell with {M4}.",
    [STR_TOMTE_4] = "The Christmas Gnome: Stina, up on Dad's shoulders, hop! From there you reach high with {M2}, and Dad's {L4} throws you to the top.",
    [STR_TOMTE_6] = "The Christmas Gnome: Stina crawls under low things with {M3}, and {M3} with {M4} rings a long note that sends the birds off in a flurry.",
    [STR_TOMTE_11] = "The Christmas Gnome: Take the lantern; whoever carries it has one hand free. The Lucia lads' lights fall asleep at Stina's long note, {M3} with {M4}.",
    [STR_RADE_TIP] = "The Gnome Maiden is luring you! Run over and take the other one's hand, or hit her with the key or the sound waves.",
    [STR_STORY_INTRO] =
        "While the family danced around the Christmas tree, someone crept out through the house. It was Mosslurk, "
        "the lonely creature of the forest, and under his arm he carried Grandma's music box.\n\n"
        "He had taken other sounds that night too: bells, the jingle bells from the sleigh and a whistle – everything "
        "that rang and chimed. Majken had fallen asleep on the sofa, so Dad took Grandpa's steel key and pocket "
        "watch, and little sister Stina took her Lucia crown and her jingle bell. The trail of moss led out into "
        "the snow. The music box had to be home before the early church bells of Christmas morning – or it would "
        "stay under his hill forever.",
    [STR_STORY_END] =
        "And so the music box came home at last. Mosslurk had not been wicked, only lonely, and the silence in the "
        "snowy forest had been too big for him.\n\n"
        "That Christmas Eve he sat at the Christmas table with Dad and Stina – and Majken, who had woken up on the "
        "sofa – and all the sounds he had taken played along as they danced around the tree.",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Seven kinds of Christmas flowers lay in Stina's bouquet, and then something happened. The Christmas tree "
        "in the yard began to spin by itself, and the garlands swung round like a merry-go-round. In the snow "
        "below, saffron buns glowed, more than anyone could count.\n\n"
        "\"Just for a little while,\" said Dad. \"Mosslurk won't run far in a minute.\"\n\n"
        "But the Gnome's cat was already sitting there waiting, and it likes saffron buns too.",
    [STR_STORY_BONUS_TJARNEN] =
        "The tarn lay smooth under the ice, but in the middle of it the lily pads were dancing, up and down, twice "
        "as fast as before. On every pad lay a saffron bun.\n\n"
        "\"They're dancing for us,\" said Stina. \"Come on!\"",
    [STR_STORY_BONUS_MYREN] =
        "In the dark of the bog the candles lit up, one after another, and where they hovered lay saffron "
        "buns.\n\n"
        "\"Not all of them,\" said Dad. \"Some of them only want to lure us out onto the thin ice.\"\n\n"
        "Stina held her candle high.",
    [STR_STORY_BONUS_KULLEN] =
        "On the hill lay everything Mosslurk had taken, on shelves and in heaps. Between the kettles and the "
        "spinning wheels lay saffron buns.\n\n"
        "\"Careful,\" whispered Stina. \"The hill folk are keeping watch.\"",
    [STR_STORY_RING] =
        "Far out on the bog, the Lucia lads were dancing in a ring. There were five of them, small and crooked, "
        "and each one wore a crown of candles – they were the will-o'-the-wisps. From one of the lights came the "
        "sound of a whistle, the one Mosslurk had taken from the herd girl.\n\n"
        "\"Keep your eyes on the one that whistles,\" whispered Stina. \"They change places when they dance.\"\n\n"
        "\"And in the lantern's light you can see which ones are lying,\" said Dad.",
    [STR_STORY_KULLEN] =
        "Beyond the mountain the ground sloped down towards a snowy hill, and the sky behind it had begun to grow "
        "light. Everywhere lay things Mosslurk had carried home: bells and jingle bells, kettles, a spinning wheel "
        "and old chairs in heaps.\n\n"
        "\"It's so quiet,\" whispered Stina. \"Everything that usually makes a sound is completely silent.\"\n\n"
        "Along the path stood empty stands. Dad looked at the jingle bell, the sleigh bells, the fiddle, the "
        "whistle and the birch-bark horn they had got back during the night.\n\n"
        "\"Then we'll have to sound them ourselves,\" he said.",
    [STR_STORY_GRYNING] =
        "At the very top of the hill something glimmered, and there ran Mosslurk with the music box under his "
        "arm. Behind Dad and Stina the Christmas morning sun was rising over the snowy forest.\n\n"
        "\"Now he can't hide any longer,\" said Dad. \"The sun will catch up with him.\"\n\n"
        "But the sun caught up with them too. Whoever fell behind got the dawn light at their back, and it pushed.",
};

const char *const STRINGS_EN_JUL_MAJKEN_STINA[STR_COUNT] = {
    [STR_TOMTE_0] = "The Christmas Gnome: The moss in the snow is his track, follow it and bring him back! Majken walks with {L0} {L1} and Stina with {M0} {M1}.",
    [STR_TOMTE_1] = "The Christmas Gnome: Up onto the hay rack, hop and hey! Majken jumps with {L2} and Stina with {M2}.",
    [STR_TOMTE_3] = "The Christmas Gnome: A hill sprite in the snow! Majken shoots pinecones with {L4}, and Stina rings her jingle bell with {M4}.",
    [STR_TOMTE_4] = "The Christmas Gnome: Stina, up on Majken's back, hop! From there you reach high with {M2}, and Majken's {L4} throws you to the top.",
    [STR_TOMTE_5] = "The Christmas Gnome: Majken, run and press {L3} – a slide through the snow goes under all that's low.",
    [STR_TOMTE_6] = "The Christmas Gnome: Majken blows sleepy seeds with {L3} and {L4}, and Stina rings a long note with {M3} and {M4} – then the birds fly off in a flurry.",
    [STR_TOMTE_8] = "The Christmas Gnome: There he is! Without Dad's pocket watch he'll never stand still, so keep at his heels – the night runs downhill!",
    [STR_TOMTE_11] = "The Christmas Gnome: Take the lantern; whoever carries it has one hand free. The Lucia lads' lights fall asleep at Majken's seeds, {L3} with {L4}, and at Stina's long note, {M3} with {M4}.",
    [STR_TOMTE_12] = "The Christmas Gnome: Majken lifts stones with {L3}. If one is stuck, her slide tackle knocks it loose!",
    [STR_RADE_TIP] = "The Gnome Maiden is luring you! Run over and take the other one's hand, or hit her with the pinecones or the sound waves.",
    [STR_STORY_INTRO] =
        "While the family danced around the Christmas tree, someone crept out through the house. It was Mosslurk, "
        "the lonely creature of the forest, and under his arm he carried Grandma's music box.\n\n"
        "He had taken other sounds that night too: bells, the jingle bells from the sleigh and a whistle – everything "
        "that rang and chimed. Dad was still by the tree, so the sisters went on their own: Majken took her "
        "slingshot, and little sister Stina took her Lucia crown and her jingle bell. The trail of moss led out into "
        "the snow. The music box had to be home before the early church bells of Christmas morning – or it would "
        "stay under his hill forever.",
    [STR_STORY_END] =
        "And so the music box came home at last. Mosslurk had not been wicked, only lonely, and the silence in the "
        "snowy forest had been too big for him.\n\n"
        "That Christmas Eve he sat at the Christmas table with Majken and Stina, and with Dad, who had never seen "
        "them so proud. All the sounds he had taken played along as they danced around the tree.",
    [STR_STORY_RADET] =
        "In a clearing she stood: a gnome maiden in a red cap, with long hair, smiling and singing. Behind her the "
        "jingle bells from the sleigh hung from a branch – the ones Mosslurk had stolen and left with her.\n\n"
        "\"Whoever she looks at has to hold her gaze,\" said Majken, \"while the other one sneaks round. A gnome "
        "maid is only kind from the front. Her back is hollow like a rotten stump, and she never wants to show it. "
        "One hit on the back, and she flees.\"",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Seven kinds of Christmas flowers lay in Stina's bouquet, and then something happened. The Christmas tree "
        "in the yard began to spin by itself, and the garlands swung round like a merry-go-round. In the snow "
        "below, saffron buns glowed, more than anyone could count.\n\n"
        "\"Just for a little while,\" said Majken. \"Mosslurk won't run far in a minute.\"\n\n"
        "But the Gnome's cat was already sitting there waiting, and it likes saffron buns too.",
    [STR_STORY_BONUS_SKOGEN] =
        "Out among the spruces the snow fell so thick that it looked like dandelion seeds. The wind picked up, and "
        "the flakes rose towards the treetops, where the saffron buns glowed like little lanterns.\n\n"
        "\"Just one minute,\" said Majken. \"Then we run after Mosslurk again.\"",
    [STR_STORY_BONUS_TJARNEN] =
        "The tarn lay smooth under the ice, but in the middle of it the lily pads were dancing, up and down, twice "
        "as fast as before. On every pad lay a saffron bun.\n\n"
        "\"They're dancing for us,\" said Stina. \"Come on!\"",
    [STR_STORY_BONUS_MYREN] =
        "In the dark of the bog the candles lit up, one after another, and where they hovered lay saffron "
        "buns.\n\n"
        "\"Not all of them,\" said Majken. \"Some of them only want to lure us out onto the thin ice.\"\n\n"
        "Stina held her candle high.",
    [STR_STORY_BONUS_BERGET] =
        "Under the mountain the stones lay in heaps, and up on the cliffs saffron buns lay in every crack.\n\n"
        "\"I'll build a staircase,\" said Majken, lifting the first stone. \"You pick.\"\n\n"
        "But the roof above them creaked when she dropped it.",
    [STR_STORY_BONUS_KULLEN] =
        "On the hill lay everything Mosslurk had taken, on shelves and in heaps. Between the kettles and the "
        "spinning wheels lay saffron buns.\n\n"
        "\"Careful,\" whispered Stina. \"The hill folk are keeping watch.\"",
    [STR_STORY_RING] =
        "Far out on the bog, the Lucia lads were dancing in a ring. There were five of them, small and crooked, "
        "and each one wore a crown of candles – they were the will-o'-the-wisps. From one of the lights came the "
        "sound of a whistle, the one Mosslurk had taken from the herd girl.\n\n"
        "\"Keep your eyes on the one that whistles,\" whispered Stina. \"They change places when they dance.\"\n\n"
        "\"And in the lantern's light you can see which ones are lying,\" said Majken.",
    [STR_STORY_KULLEN] =
        "Beyond the mountain the ground sloped down towards a snowy hill, and the sky behind it had begun to grow "
        "light. Everywhere lay things Mosslurk had carried home: bells and jingle bells, kettles, a spinning wheel "
        "and old chairs in heaps.\n\n"
        "\"It's so quiet,\" whispered Stina. \"Everything that usually makes a sound is completely silent.\"\n\n"
        "Along the path stood empty stands. Majken looked at the jingle bell, the sleigh bells, the fiddle, the "
        "whistle and the birch-bark horn they had got back during the night.\n\n"
        "\"Then we'll have to sound them ourselves,\" she said.",
    [STR_STORY_GRYNING] =
        "At the very top of the hill something glimmered, and there ran Mosslurk with the music box under his "
        "arm. Behind Majken and Stina the Christmas morning sun was rising over the snowy forest.\n\n"
        "\"Now he can't hide any longer,\" said Majken. \"The sun will catch up with him.\"\n\n"
        "But the sun caught up with them too. Whoever fell behind got the dawn light at their back, and it pushed.",
};
