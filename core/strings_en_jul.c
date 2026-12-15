/* The Christmas night in English (strings_sv_jul.c's ids): only the texts that change. Every
   other id falls back to strings_en.c. */
#include "strings.h"

const char *const STRINGS_EN_JUL[STR_COUNT] = {
    [STR_TITLE] = "The Thief of Christmas Night",
    [STR_BOOK_INTRO] = "It was Christmas night, the snow lay deep, and Mosslurk had stolen the sounds from the garden.",
    [STR_BOOK_PAIR_PRE] = "Out into the snow crept",
    [STR_BOOK_SAVED_BONUS1] = "but first they pick saffron buns around the Christmas tree",
    [STR_BOOK_SAVED_BONUS4] = "but first they pick saffron buns among the Lucia lads",
    [STR_BOOK_EASY_OFF] = "as brave as snowmen.",
    [STR_BOOK_ASK_SAVED] = "The Christmas Gnome yawns: \"Will you wake up where you fell asleep, or start over?\"",
    [STR_BOOK_ASK_PAIR] = "The Christmas Gnome wonders: \"Which two will creep out into the snow tonight?\"",
    [STR_BOOK_ASK_HOW] = "The Christmas Gnome counts on his mittens: \"How many of you are chasing Mosslurk?\"",
    [STR_BOOK_ASK_ME] = "The Christmas Gnome points: \"And who do you want to be?\"",
    [STR_BOOK_ASK_FRIEND] = "The Christmas Gnome peeks behind the tree: \"Where is your friend hiding?\"",
    [STR_BOOK_ASK_EASY] = "The Christmas Gnome winks: \"How brave do you feel tonight?\"",
    [STR_BOOK_ASK_TURN] = "The Christmas Gnome nods: \"There we are! Turn the page, and the story begins.\"",
    [STR_BOOK_JUL_POST] = "the snow lay deep, and Mosslurk had stolen the sounds from the garden.",
    [STR_BOOK_ASK_JUL] = "The Christmas Gnome brushes snow from his beard: \"Shall it be Christmas in the story tonight, or Midsummer after all?\"",
    [STR_BOOK_ASK_HELPER] = "The Christmas Gnome scratches his beard: \"Shall the great tit whisper a hint when you get stuck?\"",
    [STR_BERRY_SPARE] = "A saffron bun! A spare gingerbread horse",
    [STR_BERRY_FULL] = "Yum! All the gingerbread horses are already here.",
    [STR_BOOK_ASK_KEYS] = "The Christmas Gnome holds up his mittens: \"Here is which key does what. You can change them here too.\"",
    [STR_TIP_NIGHT] = "The Christmas Gnome: See the pocket watch at the top? If you don't get there before the night is over, the trail in the snow goes cold. Hurry!",
    [STR_TIP_HORSE] = "Ouch! A creature took a gingerbread horse. A saffron bun brings it back.",
    [STR_TIP_FLOWER] = "A Christmas flower! Five kinds in the same level open a secret …",
    [STR_SPLASH_SUB] = "A tale of a Christmas night, for one or two",
    [STR_BONUS_FLOWERS] = "Five kinds of Christmas flowers! A bonus level awaits when this one is done.",
    [STR_BERRY] = "A saffron bun! +1 gingerbread horse",
    [STR_ALL_FLOWERS] = "Seven kinds of Christmas flowers! All the gingerbread horses are back",
    [STR_FLOWER_0] = "Christmas rose",
    [STR_FLOWER_1] = "Hyacinth",
    [STR_FLOWER_2] = "Amaryllis",
    [STR_FLOWER_3] = "Poinsettia",
    [STR_FLOWER_4] = "Mistletoe",
    [STR_FLOWER_5] = "Lingonberry sprig",
    [STR_FLOWER_6] = "Spruce sprig",
    [STR_STORY_INTRO_TITLE] = "Christmas Eve",
    [STR_STORY_INTRO] =
        "While the family danced around the Christmas tree, someone crept out through the house. It was Mosslurk, "
        "the lonely creature of the forest, and under his arm he carried Grandma's music box.\n\n"
        "He had taken more sounds that night: bells, the sleigh bells and a whistle – everything "
        "that rang and jingled. Lasse, Majken's dad, took Grandpa's steel key and pocket watch, and Majken took her slingshot. "
        "The trail of moss led out into the snow. The music box had to be home before the Christmas dawn service – "
        "or it would stay under his hill forever.",
    [STR_STORY_END] =
        "And so the music box came home at last. Mosslurk had not been wicked, only lonely, and the silence "
        "of the snowy forest had been too big for him.\n\n"
        "That Christmas Eve he sat at the Christmas table with Lasse and Majken, and all the sounds he "
        "had taken played along as they danced around the tree.",
    [STR_STORY_TRADGARDEN] =
        "The Christmas tree glowed in the window, and the snow lay untouched in the yard. In the snow lay "
        "a tuft of moss, and another, all the way to the barn. By the gate the Christmas Gnome waited with "
        "his lantern and his sack.\n\n"
        "\"He went through the garden,\" he said. \"Come, I'll show you.\"",
    [STR_STORY_JAKT] =
        "Behind the barn they caught sight of him. Mosslurk was running across the snowy meadow with the music box under "
        "his arm, throwing snowballs of moss at them.\n\n"
        "At the edge of the trees the dark forest waited. If he got there, he would be hard to find in the dark.",
    /* The Christmas Gnome's tips, in rhyme where it goes */
    [STR_TOMTE_0] = "The Christmas Gnome: The moss in the snow is his trail, follow it and you won't fail! Dad walks with {L0} {L1} and Majken with {M0} {M1}.",
    [STR_TOMTE_1] = "The Christmas Gnome: Up on the hay rack, hip hooray! Dad jumps with {L2} and Majken with {M2}.",
    [STR_TOMTE_2] = "The Christmas Gnome: Hold the walk key down a while, and you'll run like a hound for a mile.",
    [STR_TOMTE_3] = "The Christmas Gnome: A hill sprite in the snow! Dad strikes with the steel key, {L4}, and Majken shoots pine cones with {M4}.",
    [STR_TOMTE_4] = "The Christmas Gnome: Majken, up on Dad's shoulders, hop! From there you reach high with {M2}, and Dad's {L4} throws you to the top.",
    [STR_TOMTE_5] = "The Christmas Gnome: Dad, press {L3} up in the air – a belly flop in the snow gives every bad thing a scare.",
    [STR_TOMTE_6] = "The Christmas Gnome: Majken, run and press {M3} to slide below, and {M3} with {M4} blows sleepy seeds, nice and slow.",
    [STR_TOMTE_7] = "The Christmas Gnome: A saffron bun gives a gingerbread horse. Pick the Christmas flowers, all seven, of course!",
    [STR_TOMTE_8] = "The Christmas Gnome: There he is! Dad's pocket watch, {L3} with {L4}, stops him in his track. Run up and take a sound from his sack – but the night is racing, don't look back!",
    [STR_TOMTE_9] = "The Christmas Gnome: The signpost points the wrong way – the log paths go round in a ring. Follow the moss in the snow, and stay together: the Gnome Maiden lures anyone who walks alone.",
    [STR_TOMTE_10] = "The Christmas Gnome: The lily pads sink in time to the music, in spite of the ice and snow. Wait until they float up, then jump!",
    [STR_TOMTE_11] = "The Christmas Gnome: Take the lantern; whoever carries it has one hand free. Only Majken's seeds, {M3} with {M4}, can reach the Lucia lads' lights.",
    [STR_TOMTE_12] = "The Christmas Gnome: Dad lifts stones with {L3}. If one is stuck, a belly flop helps – but not under the cave roof!",
    [STR_TOMTE_13] = "The Christmas Gnome: Here are stands for the sounds you got back. Stand by one and press {L3} or {M3}, and the sound opens the way.",
    [STR_TOMTE_14] = "The Christmas Gnome: Here the passage splits. One goes up on the shelf and one down on the floor – the plates on one open the hatches on the other.",
    [STR_TOMTE_15] = "The Christmas Gnome: Jump down on the creatures from above, and they fall asleep and you bounce up! The toadstools throw you high – hold {L2} or {M2} to go even higher.",
    [STR_TOMTE_16] = "The Christmas Gnome: Bump the birdhouses from below, the birds have hidden something there. And at the burrow, whoever is small enough crawls down with ↓.",
    [STR_TOMTE_17] = "The Christmas Gnome: The logs here slide back and forth – wait for them. The rotten ones fall when you stand on them, so run across fast!",
    [STR_TOMTE_18] = "The Christmas Gnome: Mind the gaps, and jump over the rolling stones. The seesaw: one stands on the low end, and the other jumps down hard on the high end!",
    [STR_RADE_TIP] = "The Gnome Maiden is luring! Run over and take the other by the hand, or hit her with the key or the pine cones.",
    [STR_RADE_SKEN] = "Only a glimmer of snow! The Gnome Maiden laughs.",
    [STR_RING_WRONG] = "Wrong light! The Lucia lads laugh.",
    [STR_RING_GIVES] = "The Lucia lads scatter and drop the whistle!",
    [STR_STORY_BONUS_TRADGARDEN_TITLE] = "Around the Christmas Tree",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Seven kinds of Christmas flowers lay in Majken's bunch, and then something happened. The Christmas tree in the yard "
        "began to spin all by itself, and the garlands swung round like a merry-go-round. In "
        "the snow below glowed saffron buns, more than anyone could count.\n\n"
        "\"Just for a little while,\" said Dad. \"Mosslurk can't run far in a minute.\"\n\n"
        "But the Gnome's cat was already sitting there waiting, and it likes saffron buns too.",
    [STR_STORY_BONUS_SKOGEN] =
        "Out among the spruces the snow fell so thick that it looked like dandelion fluff. The wind picked up, and the flakes rose toward the treetops, where the saffron buns glowed like little lanterns.\n\n\"Just one minute,\" said Dad. \"Then we run after Mosslurk again.\"",
    [STR_STORY_BONUS_TJARNEN] =
        "The tarn lay smooth under the ice, but in the middle of it the lily pads danced, up and down, twice as fast as before. On every pad lay a saffron bun.\n\n\"They're dancing for us,\" said Majken. \"Come on!\"",
    [STR_STORY_BONUS_MYREN_TITLE] = "The Lucia Lads' Saffron Buns",
    [STR_STORY_BONUS_MYREN] =
        "In the darkness on the bog the lights came on, one after another, and where they floated lay saffron buns.\n\n\"Not all of them,\" said Dad. \"Some of them only want to lure us out onto the thin ice.\"\n\nMajken took the lantern and held it high.",
    [STR_STORY_BONUS_BERGET] =
        "Under the mountain the stones lay in heaps, and up on the cliffs there was a saffron bun in every crack.\n\n\"I'll build a staircase,\" said Dad, lifting the first stone. \"You pick.\"\n\nBut the roof above them creaked when he dropped it.",
    [STR_STORY_BONUS_KULLEN] =
        "On the hill lay everything Mosslurk had taken, on shelves and in heaps. Between the kettles and the spinning wheels lay saffron buns.\n\n\"Carefully,\" whispered Majken. \"The hill folk are keeping watch.\"",
    [STR_BONUS_START] = "Pick saffron buns before the hourglass runs out!",
    [STR_BONUS_ROUND] = "Five saffron buns! A new voice in the song",
    [STR_BONUS_HORSE] = "Ten saffron buns! A spare gingerbread horse",
    [STR_BONUS_LOST] = "The saffron buns rolled away!",
    [STR_BONUS_RAIN] = "A shower of saffron buns! But a hill sprite woke up.",
    [STR_BONUS_BEAT] = "The saffron buns only show in time with the music.",
    [STR_BONUS_CAT] = "The Gnome's cat snatches the saffron buns nobody got to!",
    [STR_SPARE_HORSE] = "The spare gingerbread horse comes running!",
    /* The wood-wife is the Gnome Maiden, and the lantern men carry Lucia crowns */
    [STR_RADE_HAS] = "She giggles and is gone. She took a gingerbread horse!",
    [STR_RADE_TWIN] = "Two Gnome Maidens? One is only a glimmer – it flutters like snow.",
    [STR_STORY_RADET_TITLE] = "The Gnome Maiden",
    [STR_STORY_RADET] =
        "In a clearing she stood: a gnome maiden in a red cap and long hair, smiling and singing. Behind her "
        "the sleigh bells hung from a branch – the ones Mosslurk had stolen and left with her.\n\n"
        "\"Whoever she looks at must hold her gaze,\" said Dad, \"while the other sneaks round. "
        "A gnome maiden is only kind from the front. Her back is hollow like a rotten stump, and that "
        "she never wants to show. One hit on the back, and she flees.\"",
    [STR_STORY_RING_TITLE] = "The Lucia Lads",
    [STR_STORY_RING] =
        "Far out on the bog the Lucia lads were dancing in a ring. There were five of them, small and crooked, and each "
        "one wore a crown of candles – they were the will-o'-the-wisps. From one of the lights came the sound of a "
        "whistle, the one Mosslurk had taken from the herd girl.\n\n"
        "\"Keep your eyes on the one that whistles,\" whispered Majken. \"They change places when they dance.\"\n\n"
        "\"And in the lantern's light you can see which ones are lying,\" said Dad.",
    [STR_RING_SHOW] = "The Lucia lads are dancing. Follow the light that whistles!",
    [STR_STORY_SECRET1] =
        "It was long ago. One Christmas night a child had dropped a little music box in the snow behind the barn, "
        "and nobody came back to look for it.\n\n"
        "Mosslurk found it. He turned the little handle, and it played a tune so lovely that he sat "
        "perfectly still in the moss.\n\n"
        "\"This one is mine now,\" he whispered. \"Nobody else wanted it.\"",
    [STR_STORY_SECRET2] =
        "Every Christmas Mosslurk heard the dancing around the tree, the fiddles and the laughter. But nobody invited him.\n\n"
        "So he sat under the spruces in the snow and wound his music box instead.\n\n"
        "The tune had grown shorter. Every year it lost a note, like a snowflake melting.",
    [STR_STORY_SECRET4] =
        "Over the bog the Lucia lads danced in a ring, and Mosslurk watched them from a tussock.\n\n"
        "\"If I had a whole Christmas night in my music box,\" he thought, \"then I could dance too.\"\n\n"
        "The music box played only three notes now. Then it fell silent.",
    [STR_STORY_SECRET5] =
        "Up on the mountain he called out into the night:\n\n"
        "\"Is there anyone who wants to listen?\"\n\n"
        "\"… listen … listen,\" answered the mountain. It was only his own echo.\n\n"
        "That was when he made up his mind. He would gather all the sounds of Christmas night in his sack, so that the music box would never "
        "fall silent again.",
    [STR_STORY_KULLEN] =
        "Beyond the mountain the ground sloped down toward a snowy hill, and the sky behind it had begun "
        "to grow light. Everywhere lay things Mosslurk had carried home: clocks and bells, kettles, "
        "a spinning wheel and old chairs in heaps.\n\n"
        "\"It's so quiet,\" whispered Majken. \"Everything that usually makes a sound is completely quiet.\"\n\n"
        "Along the path stood empty stands. Dad looked at the bell, the sleigh bells, the fiddle, the whistle "
        "and the birch-bark horn they had got back during the night.\n\n"
        "\"Then we'll have to sound them ourselves,\" he said.",
    [STR_STORY_GRYNING_TITLE] = "Toward the Dawn Service",
    [STR_STORY_GRYNING] =
        "At the very top of the hill something glimmered, and there ran Mosslurk with the music box under his arm. "
        "Behind Lasse and Majken the Christmas morning sun rose over the snowy forest.\n\n"
        "\"Now he can't hide any longer,\" said Dad. \"The sun will catch up with him.\"\n\n"
        "But the sun was catching up with them too. Whoever fell behind got the dawn light at their back, and it "
        "pushed and shoved.",
    [STR_RADE_GIVES] = "She flees into the forest and drops the sleigh bells!",
    [STR_STORY_SECRET1_TITLE] = "The Music Box in the Snow",
    [STR_STORY_SOLUPPGANG_TITLE] = "Toward Christmas Morning",
    [STR_STORY_JAKT_TITLE] = "The Chase in the Snow",
    [STR_FINALE_BOUQUET] = "Achoo! He sneezes, and the Christmas flowers fly every which way.",
    [STR_FINALE_HORSE] = "He wants to ride the gingerbread horse, but it breaks. He tumbles over.",
    [STR_FINALE_DANCE] = "He is invited to the Christmas table, and he dances around the tree!",
    [STR_FINALE_GUESTS] = "The Christmas Gnome, the Gnome Maiden, the Nix, the Lucia lads and the mountain troll come too!",
};
