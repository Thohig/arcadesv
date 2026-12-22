/*
 * All player-visible text goes through these ids. Tables per language live in strings_<lang>.c
 * (strings_sv*.c Swedish, strings_en*.c English)
 * (UTF-8). The Mac's bitmap fonts (tools/bilder/build_font.py) have ASCII and åäöÅÄÖéÉüÜ×…–←→↑↓·
 * only; tests/test_strings.c checks the texts against that list.
 */
#ifndef MSNT_STRINGS_H
#define MSNT_STRINGS_H

typedef enum {
    STR_NONE = 0,
    STR_ALMOST,          /* Mosslurven leaps away */
    STR_ESCAPED,         /* Mosslurven reaches the end of the level */
    STR_MOSS_SCARED,     /* hit by steel or a cone */
    STR_WATCH,           /* pocket watch used */
    STR_WATCH_GRAB,
    STR_BONUS_FLOWERS,   /* enough kinds of flowers to open the bonus level */      /* a sound taken from his sack while he stands still */
    STR_DANDELION,       /* dandelion blown */
    STR_LASSE_RESPAWN,
    STR_MAJKEN_RESPAWN,
    STR_BERRY,
    STR_ALREADY_HAVE,    /* suffix after a flower name */
    STR_ALL_FLOWERS,
    STR_SOUND_FOUND,
    STR_CHURCHBELL_FOUND,
    STR_HUD_VERY_NEAR,
    STR_HUD_BELLS,
    STR_NIGHT_DUSK,
    STR_NIGHT_MIDNIGHT,
    STR_NIGHT_LATE,
    STR_NIGHT_DAWN,
    STR_NIGHT_HURRY,
    STR_DAWN_CAME,       /* the night ran out */
    STR_CREATURE_SLEEP,
    STR_CREATURE_FALL,
    STR_CREATURE_SCARED,
    STR_FLOWER_0,        /* the seven flowers, in FLOWER_* order */
    STR_FLOWER_1,
    STR_FLOWER_2,
    STR_FLOWER_3,
    STR_FLOWER_4,
    STR_FLOWER_5,
    STR_FLOWER_6,
    STR_NAME_LASSE,
    STR_NAME_MAJKEN,
    STR_NAME_MOSS,
    STR_TITLE,
    STR_PRESS_START,
    STR_KEYS_LASSE,
    STR_KEYS_MAJKEN,
    STR_PAUSED,
    STR_CATCH_MAJKEN,    /* the near-capture at the end of a level */
    STR_CATCH_LASSE,
    STR_BOTH_OUT,        /* game over: both are out of horses */
    STR_CONTINUE,        /* title: continue a saved chase */
    STR_PAGE_NEXT,       /* story page: how to turn the page */
    STR_STORY_INTRO_TITLE,
    STR_STORY_INTRO,
    STR_STORY_TJARNEN_TITLE,
    STR_STORY_TJARNEN,
    STR_STORY_DAWN_TITLE,  /* the night ran out: the region starts over */
    STR_STORY_DAWN,
    STR_STORY_END_TITLE,   /* the last page, before the end screen */
    STR_STORY_END,
    STR_RIDE_ROCK,       /* the gags when a raft crashes on a ride */
    STR_RIDE_BRANCH,
    STR_RIDE_WHIRL,
    STR_RIDE_LOG,
    STR_RIDE_END,        /* Mosslurven goes ashore at the end of a ride */
    STR_BOAT_IN_TIME,    /* the two row in time */
    STR_BOAT_START,      /* how the boat is rowed */
    STR_NACK_SILENT,     /* the meeting with Näcken */
    STR_NACK_HIT,
    STR_NACK_LAUGH,
    STR_NACK_GIVES,
    STR_NACK_NEAR,
    STR_NACK_TIP,
    STR_STORY_NACKEN_TITLE,
    STR_STORY_NACKEN,
    STR_STORY_BACKEN_TITLE,
    STR_STORY_BACKEN,
    /* menus (platform/common/menu.c and the web page, which relies on this order) */
    STR_MENU_CONTINUE,
    STR_MENU_NEW,
    STR_MENU_RESUME,
    STR_MENU_RESTART,
    STR_MENU_REREAD,
    STR_MENU_PLAYERS_TWO,
    STR_MENU_PLAYERS_LASSE,
    STR_MENU_PLAYERS_MAJKEN,
    STR_MENU_SOUND_ON,
    STR_MENU_SOUND_OFF,
    STR_MENU_DETAIL_FULL,
    STR_MENU_DETAIL_LOW,
    STR_MENU_FULLSCREEN,
    STR_MENU_KEYS,
    STR_MENU_TITLE,
    STR_MENU_QUIT,
    STR_MENU_NEW_ASK,
    STR_MENU_YES,
    STR_MENU_NO,
    STR_MENU_BACK,
    STR_MENU_PAUSE,
    STR_MENU_HELP,
    STR_MENU_SOLO_NOTE,
    STR_MENU_SHELL_KEYS,
    STR_MENU_NET,        /* network play (platform/net/) */
    STR_MENU_NET_HELP,
    STR_MENU_NET_WAIT,
    STR_MENU_NET_NONE,
    STR_MENU_NET_GONE,
    STR_MENU_NET_OTHER,
    STR_MENU_NET_DESYNC,
    STR_MENU_NET_TITLE,
    STR_MENU_NET_HOST,   /* the Mac's net screen (platform/common/menu.c) */
    STR_MENU_NET_WITH,
    STR_MENU_NET_MAC_HELP,
    STR_MENU_NET_LOOKING,
    STR_MENU_NET_HOSTING,
    STR_MENU_NET_CONNECTING,
    STR_MENU_NET_NO_APPLETALK,
    STR_MENU_NET_NO_TCP,
    STR_MENU_NET_NO_REPLY,
    STR_MENU_NET_BAD_ADDRESS,
    STR_LEVEL,           /* in the corner of the picture: "Bana" and the level's name */
    STR_SHOULDER_THROW,  /* Lasse throws Majken from his shoulders */
    STR_PIP,             /* the great tit on Mosslurven's head */
    STR_HORSE,           /* up on Bäckahästen */
    STR_TOMTE_0,         /* Tomten's tips in Trädgården, by the stop's `tip` (docs/LEVEL_FORMAT.md).
                            {L0}..{L4} and {M0}..{M4}: Lasse's and Majken's key for that
                            key_action, put in by the shell (menu_expand_keys, the web page) */
    STR_TOMTE_1,
    STR_TOMTE_2,
    STR_TOMTE_3,
    STR_TOMTE_4,
    STR_TOMTE_5,
    STR_TOMTE_6,
    STR_TOMTE_7,
    STR_TOMTE_8,
    STR_TOMTE_9, /* the first level of each later region: what it is about */
    STR_TOMTE_10,
    STR_TOMTE_11,
    STR_TOMTE_12,
    STR_TOMTE_13,
    STR_TOMTE_14,
    STR_TOMTE_15, /* the platform game's obstacles (core/hinder.c): landing on väsen and the fly agarics */
    STR_TOMTE_16, /* the nest boxes and the burrows */
    STR_TOMTE_17, /* the logs that move and the rotten ones that fall */
    STR_TOMTE_18, /* the pits, the rolling stones and the seesaw */
    STR_CHASE_TIP,       /* the chase over the meadow */
    STR_CHASE_HIT,
    STR_CHASE_GIVES,
    STR_CHASE_FOREST,
    STR_STORY_TRADGARDEN_TITLE,
    STR_STORY_TRADGARDEN,
    STR_STORY_JAKT_TITLE,
    STR_STORY_JAKT,
    STR_MENU_KEY_RESET,  /* the keys screen (platform/common/menu.c, the web page) */
    STR_MENU_KEY_PRESS,
    STR_MENU_KEY_TAKEN,
    STR_KEY_LEFT,        /* the five actions, in key_action order (menu.h) */
    STR_KEY_RIGHT,
    STR_KEY_JUMP,
    STR_KEY_DOWN,
    STR_KEY_ATTACK,
    STR_KEY_SPACE,       /* names of keys without a letter */
    STR_MENU_WEB_KEYS,   /* the web page's own keys */
    STR_RADE_SING,       /* Skogsrået (core/rade.c) */
    STR_RADE_LURE_LASSE,
    STR_RADE_LURE_MAJKEN,
    STR_RADE_HAND,
    STR_RADE_HAS,
    STR_RADE_TURNED,
    STR_RADE_TIP,
    STR_RADE_MEET_TIP,
    STR_RADE_LAUGH,
    STR_RADE_HIT,
    STR_RADE_LISTEN,
    STR_RADE_GIVES,
    STR_NACK_FASTER,     /* Näcken's second phase: he plays faster */
    STR_NACK_CHOIR,      /* the frog choir keeps his time: no silence */
    STR_NACK_FROGS_DIVE, /* the frogs dived: the silence may come */
    STR_RADE_TWIN,       /* the meeting: two of her now, one false */
    STR_RADE_SKEN,       /* the false one hit: only leaves */
    STR_WRONG_PATH,      /* a path that leads wrong (Skogen) */
    STR_STORY_SKOGEN_TITLE,
    STR_STORY_SKOGEN,
    STR_STORY_RADET_TITLE,
    STR_STORY_RADET,
    STR_STORY_MYREN_TITLE,
    STR_STORY_MYREN,
    STR_STORY_BERGET_TITLE,
    STR_STORY_BERGET,
    STR_STONE_LIFTED,
    STR_STONE_STUCK,
    STR_STONE_LOOSE,
    STR_STONE_TIP,
    STR_CAVE_CREAK,
    STR_STORY_RING_TITLE,
    STR_STORY_RING,
    STR_RING_SHOW,
    STR_RING_ON,
    STR_RING_TURN,       /* the ring turns back */
    STR_RING_LAUGH,
    STR_RING_WRONG,
    STR_RING_RIGHT,
    STR_RING_GIVES,
    STR_RING_TIP,
    STR_SEED_TAKEN,      /* a giant dandelion seed (Skogen) */
    STR_SEED_GONE,
    STR_SEED_TIP,
    STR_CHECKPOINT,      /* a lantern lit along a level: where a game over starts again */
    STR_CHECKPOINT_BACK,
    STR_LANTERN_TAKEN,   /* Myren: the lantern picked up */
    STR_LANTERN_TIP,
    STR_STONE_TOWER,     /* Berget: Lasse lifts the stone Majken stands on */
    STR_ROOTS_GONE,      /* the plate up on the ledge has let the roots go for good */
    STR_TOWER_TIP,
    STR_SPLIT_TIP, /* Berget's split ways */
    STR_BONUS_START,     /* a bonus level begins */
    STR_BONUS_ROUND,     /* a whole round picked: a new voice in the music */
    STR_BONUS_HORSE,     /* every tenth strawberry: a spare horse */
    STR_BONUS_LOST,      /* a creature knocked one's strawberries away */
    STR_BONUS_TIME,      /* the hourglass ran out */
    STR_SPARE_HORSE,     /* a spare horse comes running to one out of horses */
    STR_BONUS_VOICES,    /* the result: "Nya stämmor:" and the number */
    STR_DREAM_BEGINS, /* Maran's dream starts */
    STR_DREAM_WOKE, /* Mosslurven caught one: they wake */
    STR_DREAM_VOICE, /* they reached the start: a dream voice */
    STR_MARA_NEAR, /* the hooves: move, or she comes */
    STR_BONUS_SPARES,    /* the result: "Reservhästar:" and the number */
    STR_STORY_BONUS_TRADGARDEN_TITLE,
    STR_STORY_BONUS_TRADGARDEN,
    STR_STORY_BONUS_SKOGEN_TITLE,
    STR_STORY_BONUS_SKOGEN,
    STR_STORY_BONUS_TJARNEN_TITLE,
    STR_STORY_BONUS_TJARNEN,
    STR_STORY_BONUS_MYREN_TITLE,
    STR_STORY_BONUS_MYREN,
    STR_STORY_BONUS_BERGET_TITLE,
    STR_STORY_BONUS_BERGET,
    STR_STORY_BONUS_KULLEN_TITLE,
    STR_STORY_BONUS_KULLEN,
    STR_STORY_BATEN_TITLE,
    STR_STORY_BATEN,
    STR_STORY_GANGARNA_TITLE,
    STR_STORY_GANGARNA,
    STR_TROLL_ROARS,     /* Bergtrollet bends down and roars */
    STR_TROLL_EARS,      /* the bell by its ears */
    STR_TROLL_VITTRA,    /* a vittra comes for the bell */
    STR_TROLL_VITTRA_BELL, /* she has it */
    STR_TROLL_FAR,       /* the bell rang while it roared, but too far from it */
    STR_TROLL_LAUGH,     /* the bell rang while it did not roar */
    STR_TROLL_FLEES,     /* the third ring: it flees and drops the horn */
    STR_TROLL_TIP,
    STR_BELL_LIFTED,     /* Lasse lifts the church bell */
    STR_CART_RAS,        /* the mine cart: the track ends in fallen stone */
    STR_CART_BEAM,       /* Lasse did not duck under a beam */
    STR_CART_GAP,        /* not both hopped over a gap in the rails */
    STR_CART_VITTRA,     /* a vittra on the rails */
    STR_CART_SCARED,     /* a vittra on the rails scared off */
    STR_DROP_SHOT,       /* Majken shot away something from above on a ride */
    STR_DROP_HIT,        /* it came down on someone */
    STR_CHASE_NEAR_FOX,  /* the one behind on a ride is near: a fox by the barrow */
    STR_CHASE_NEAR_NACK, /* a näck under the stream */
    STR_CHASE_NEAR_VITTRA, /* a vittra on its own track in the mine */
    STR_CHASE_GRAB,      /* it caught up and took a stolen sound back */
    STR_CHASE_NIP,       /* it caught up, but there was no sound to take */
    STR_BARROW_FENCE,    /* the wheelbarrow into a fence */
    STR_BARROW_HEN,      /* ... into a hen */
    STR_BARROW_LINE,     /* Majken caught by a washing line */
    STR_BARROW_SCARED,   /* a hen shooed off */
    STR_STORY_KARRAN_TITLE,
    STR_STORY_KARRAN,
    STR_GLIDE_SHOVE,     /* the glide: one left behind is carried on by the wind */
    STR_HORSE_SHOVE,     /* the ride over the bog: one left behind */
    STR_HORSE_BOLT, /* the horse bolts over the bog, the first time */
    STR_HORSE_CALM, /* and is calmed */
    STR_HORSE_UP,        /* the horse up on the far bank */
    STR_STORY_HASTEN_TITLE,
    STR_STORY_HASTEN,
    STR_STORY_FROET_TITLE,
    STR_STORY_FROET,
    STR_CART_SWITCH,     /* the cart takes another track */
    STR_STORY_GRUVAN_TITLE,
    STR_STORY_GRUVAN,
    STR_STORY_TROLLET_TITLE,
    STR_STORY_TROLLET,
    STR_HEAP_UP,         /* the plate past a heap has lifted it for good */
    STR_CRACK_TIP,
    STR_FENCE_TIP,
    STR_FENCE_OPEN,      /* the plate past a gärdesgård has opened its gate for good */
    STR_CHIME_RUNG,      /* Kullen: a sound place played */
    STR_CHIME_TIP,
    STR_STORY_KULLEN_TITLE,
    STR_STORY_KULLEN,
    STR_CHASE_HILLTOP,   /* the dawn chase: he is up on the top of the hill */
    STR_DAWN_SHOVE,      /* the dawn light at the picture's edge pushes one along */
    STR_DAWN_FLOWER,     /* ... and a flower falls */
    STR_DAWN_CHASE_TIP,
    STR_KULLE_OUT,       /* 6-3: frightened out of his pile */
    STR_KULLE_SIT,       /* ... the third time: he sits down */
    STR_FINALE_SAD,      /* the finale: he is sad; what can you give him? */
    STR_FINALE_TIP,      /* the HUD: carry a gift to him */
    STR_FINALE_BOUQUET,  /* the bouquet: he sneezes */
    STR_FINALE_HORSE,    /* the Dala horse: too small to ride */
    STR_FINALE_AGAIN,    /* after a wrong gift: as sad as before */
    STR_FINALE_MELODY,   /* the sheet of notes: the tune on all the sounds */
    STR_FINALE_GIVE,     /* he holds out the music box */
    STR_FINALE_DANCE,    /* the feast: he dances */
    STR_FINALE_GUESTS,   /* the feast: the ones met on the way come too */
    STR_KULLE_TIP,
    STR_STORY_SOLUPPGANG_TITLE,
    STR_STORY_SOLUPPGANG,
    STR_STORY_GRYNING_TITLE,
    STR_STORY_GRYNING,
    STR_BONUS_RAIN, /* Kullen's bonus level: a shelf came down */
    STR_BONUS_BEAT, /* Skogen's: the strawberries show on the beat */
    STR_BONUS_CAT, /* Kullen's: the cat takes the strawberries */
    STR_BONUS_STONES, /* Berget's: the stones are laid out again each round */
    STR_MENU_PLAY,       /* title: continue the saved chase, or start one */
    STR_MENU_SETTINGS,   /* (no longer shown: the settings are asked in the book) */
    STR_SPLASH_SUB,      /* the title screen (menu.h MENU_SPLASH), under the name */
    STR_SPLASH_PRESS,
    STR_END_TITLE,       /* the end screen (MENU_END), after the last page */
    STR_END_SOUNDS,      /* the number follows */
    STR_END_VOICES,
    STR_END_THANKS,
    STR_TITLE_KNOCK,     /* the title screen: Mosslurven knocks on the glass */
    STR_HOLE_TIP, STR_HOLE_FILLED,
    STR_NET_INVITE,      /* playing over the internet with a code, through the relay */
    STR_NET_JOIN,
    STR_NET_CODE,        /* followed by the four digits */
    STR_NET_INVITED,
    STR_NET_LINK,
    STR_NET_JOIN_ASK,
    STR_NET_JOIN_GO,
    STR_NET_NO_CODE,
    STR_NET_NO_RELAY,
    STR_NET_WITH,        /* "Du spelar med " and the other's name, when the chase starts */
    STR_NET_KIND_WEB, STR_NET_KIND_MAC, STR_NET_KIND_SDL, /* after a name: where it plays */
    STR_NET_SOMEONE,     /* the other, when it gave no name */
    STR_NET_NEAR,        /* the nearby list: "Spela med " and a name */
    STR_NET_RECONNECTING, /* this machine's connection broke: connecting again */
    STR_NET_PEER_LOST,   /* the other's connection broke: waiting for it */
    STR_NET_BACK,
    STR_NET_IN,          /* " i ": the other one, in the room */
    STR_MENU_MUSIC_ALWAYS, STR_MENU_MUSIC_SOMETIMES, STR_MENU_MUSIC_OFF, /* the setting "Musik" */
    STR_BOT_TAKES,       /* two at one keyboard: the computer plays a figure left alone; its name follows */
    STR_BOT_TAKES_KEY,   /* ... and how to take it back */
    STR_NET_ALONE,
    STR_NET_AWAY, /* the web: the tab was hidden, and the computer played this machine's figure */
    /* the Mac version fetches a new version of itself from the relay (title menu) */
    STR_UPDATE_AVAILABLE, STR_UPDATE_FETCHING, STR_UPDATE_DONE, STR_UPDATE_FAILED,       /* the other did not come back: the computer plays its figure; the name follows */
    STR_OWL_TIP, /* the owl, the first time it dives */
    STR_BUSH_TIP, /* the chases' bushes, the first time */
    STR_FOG_TIP, /* Tjärnen's fog, the first time */
    STR_QUAG_TIP,
    STR_VATTE_TIP,
    STR_TRIP_TIP, /* the first trip wire someone walks into */
    STR_MOSSBALL_TIP, /* the first moss ball he drops */
    STR_MAGPIE_TIP, /* the first flower a magpie takes */
    STR_MAGPIE_STOLE, /* the next ones */
    STR_MAGPIE_DROP, /* hit, it lets the flower fall */ /* a cone glanced off a curled vätte */ /* Myren's gungfly on dry land, the first time */
    STR_HELP_PLATE, /* the helper: someone stands on the plate */
    STR_HELP_HIGH, /* the helper: a wall with no plate */
    STR_HELP_STUCK, /* the helper: nothing in particular */
    STR_HELP_SHOW, /* the helper shows where */
    STR_MENU_HELPER_ON, STR_MENU_HELPER_OFF, /* the setting "Hjälp när vi fastnar" */
    STR_STORY_NET, STR_STORY_NET_TITLE, /* the page when the network game breaks */
    /* the hidden music boxes (secret.c): found, and their pages, Mosslurven alone (region 1..6) */
    STR_SECRET_FOUND,
    STR_STORY_SECRET1_TITLE, STR_STORY_SECRET1, STR_STORY_SECRET2_TITLE, STR_STORY_SECRET2,
    STR_STORY_SECRET3_TITLE, STR_STORY_SECRET3, STR_STORY_SECRET4_TITLE, STR_STORY_SECRET4,
    STR_STORY_SECRET5_TITLE, STR_STORY_SECRET5, STR_STORY_SECRET6_TITLE, STR_STORY_SECRET6,
    STR_MENU_EASY_ON, STR_MENU_EASY_OFF, /* the setting "Lätt läge" */
    /* the records in the pause menu (records.h): the flowers of the level, the wreath, the boxes */
    STR_REC_FLOWERS, STR_REC_MISSED, STR_REC_ALL_FOUND, STR_REC_AT_START, STR_REC_AT_MIDDLE, STR_REC_AT_END, STR_REC_WREATH, STR_REC_SECRETS,
    STR_MENU_JUL_AUTO, STR_MENU_JUL_ON, STR_MENU_JUL_OFF, /* the setting "Jul" (docs/JUL.md) */
    /* Lillasyster Stina (docs/FIGURER.md) */
    STR_STINA_RESPAWN, STR_CATCH_STINA, STR_RADE_LURE_STINA, STR_STINA_CALL,
    STR_NAME_STINA,
    /* the web: those who wait open to all, from anywhere (docs/planer/PLAN_MEDSPELARE.md) */
    STR_NET_LIST,        /* the heading over them */
    STR_NET_WAITED,      /* after a name: ", väntat " and the minutes */
    STR_NET_MINUTES,
    STR_NET_JUST_NOW,    /* after a name: waited less than a minute */
    STR_NET_TAKEN,       /* the one chosen in the list was taken by someone else first */
    STR_NET_QUICK,       /* "Snabbspel": paired with the one who has waited longest, or wait open */
    STR_NET_INVITE_CODE, STR_NET_INVITE_OPEN, /* the two ways to invite: only with the code, or seen by all */
    STR_NET_SEEN_AS,     /* waiting open: "Du syns för alla som " and the made-up name */
    STR_NET_SEEKING,     /* quick play, waiting: "Söker en medspelare … " and the time */
    STR_NET_QUICK_NO,    /* quick play could not begin (too many from this address, or too often) */
    STR_NET_HIDDEN_LEFT, /* the window was hidden 30 s while waiting open: left the list */
    STR_NET_QUICK_ASK, STR_NET_QUICK_WAIT, STR_NET_QUICK_BOT, /* nobody in 3 minutes: wait on, or play with the computer */
    /* "Innan natten börjar" (docs/planer/PLAN_MENY.md): Spela opens a page of the story book where
       Tomten's questions are answered by filling in the story. Each row is a beginning (_PRE)
       and a word or two chosen with ← →; Tomten's question for the row chosen is under it. */
    STR_BOOK_TITLE, STR_BOOK_INTRO,
    STR_BOOK_SAVED_PRE,  /* "Förra gången somnade de " and where (STR_BOOK_WHERE1 + region - 1) */
    STR_BOOK_WHERE1, STR_BOOK_WHERE2, STR_BOOK_WHERE3, STR_BOOK_WHERE4, STR_BOOK_WHERE5, STR_BOOK_WHERE6,
    STR_BOOK_SAVED_GO, STR_BOOK_SAVED_NEW,
    STR_BOOK_SAVED_BONUS1, STR_BOOK_SAVED_BONUS2, STR_BOOK_SAVED_BONUS3, /* a bonus level first, by region */
    STR_BOOK_SAVED_BONUS4, STR_BOOK_SAVED_BONUS5, STR_BOOK_SAVED_BONUS6,
    STR_BOOK_PAIR_PRE, STR_BOOK_PAIR0, STR_BOOK_PAIR1, STR_BOOK_PAIR2, /* in PAIR_* order */
    STR_BOOK_HOW_PRE, STR_BOOK_HOW_TWO, STR_BOOK_HOW_ONE, STR_BOOK_HOW_NET, STR_BOOK_HOW_TV, /* BOOK_HOW_* order */
    STR_BOOK_ME_PRE,     /* the figure's name follows */
    STR_BOOK_FRIEND_PRE, STR_BOOK_FRIEND_INVITE, STR_BOOK_FRIEND_CODE, STR_BOOK_FRIEND_QUICK, STR_BOOK_FRIEND_LIST,
    STR_BOOK_FRIEND_NEAR, /* BOOK_FRIEND_* order */
    STR_BOOK_EASY_PRE, STR_BOOK_EASY_ON, STR_BOOK_EASY_OFF,
    STR_BOOK_TURN,       /* "Vänd blad" */
    STR_BOOK_ASK_SAVED, STR_BOOK_ASK_PAIR, STR_BOOK_ASK_HOW, STR_BOOK_ASK_ME, STR_BOOK_ASK_FRIEND, STR_BOOK_ASK_EASY,
    STR_BOOK_ASK_TURN,   /* Tomten's question for each row, in the rows' order */
    STR_BOOK_BLANK,      /* a row not yet answered, the first time */
    STR_BOOK_HELP,
    STR_MENU_KEYCARD,    /* the pause menu: the keys of the pair, and changing them */
    /* what Trädgården teaches the first time it happens, instead of the old how-to pages */
    STR_TIP_NIGHT, STR_TIP_HORSE, STR_TIP_FLOWER,
    /* the platform game's obstacles, the first time each one happens (core/hinder.c) */
    STR_STOMP, STR_MUSH_BOUNCE, STR_PIT_FALL, STR_LOG_CREAKS, STR_SEESAW_THROW, STR_NEST_BUMP,
    STR_BURROW_IN, STR_BURROW_LOOT, STR_ROLL_COMES, STR_PINE_FALLS,
    /* the book's rows that were settings before (platform/common/menu.h): the story's first
       words in the Christmas time (_PRE, the word, then _POST), the help when they are stuck,
       Tangentkort, and the shell's own keys under the page */
    STR_BOOK_JUL_PRE, STR_BOOK_JUL_ON, STR_BOOK_JUL_OFF, STR_BOOK_JUL_POST,
    STR_BOOK_HELPER_PRE, STR_BOOK_HELPER_ON, STR_BOOK_HELPER_OFF,
    STR_BOOK_ASK_JUL, STR_BOOK_ASK_HELPER, STR_BOOK_ASK_KEYS,
    STR_BOOK_KEYS_FM, STR_BOOK_KEYS_F, STR_BOOK_KEYS_M,
    /* a strawberry picked with every horse home: kept as a spare horse, or only eaten (actors.c) */
    STR_BERRY_SPARE, STR_BERRY_FULL,
    /* the book's row for the language (the web only, docs/planer/PLAN_ENGELSKA.md): each answer in
       its own language, so that one who cannot read the other finds the way back */
    STR_BOOK_LANG_PRE, STR_BOOK_LANG_SV, STR_BOOK_LANG_EN, STR_BOOK_ASK_LANG,
    /* the brave setting (docs/planer/PLAN_MODIGT.md): the book's third answer to "how brave", the
       pause menu's row, a match lit (by how many are left after it: three or more, two, one, none),
       a match found in a hidden music box, and the page when the box is empty */
    STR_BOOK_EASY_BRAVE, STR_MENU_BRAVE_ON,
    STR_MATCH_LEFT3, STR_MATCH_LEFT2, STR_MATCH_LEFT1, STR_MATCH_LAST, STR_MATCH_FOUND,
    STR_STORY_MATCHES_TITLE, STR_STORY_MATCHES,
    /* the dream bridge (docs/planer/PLAN_DROMBRON.md): the tit's tip by a hölje with no bridge,
       waking with the bridge, and the brave setting's sentence after the page before Myren 4-1 */
    STR_HOLJE_TIP, STR_DREAM_BRIDGE, STR_STORY_MYREN_BRAVE,
    /* the trio (docs/planer/PLAN_TRE.md): the book's fourth answer to who plays, after STR_BOOK_PAIR2 */
    STR_BOOK_PAIR_ALL,
    /* the pause menu's row for the level from its start, where it takes a match in the brave
       setting (campaign_restart_costs) */
    STR_MENU_RESTART_MATCH,
    /* and the row for the page again, which takes one on the same terms (campaign_reread_page) */
    STR_MENU_REREAD_MATCH,
    STR_COUNT
} string_id;

/* Swedish is the standard; English (strings_en*.c) falls back on the Swedish text where it has
   none. New ids go last, before STR_COUNT: the game state keeps the ids, and moving them would
   change the game's hash and the network's fingerprint. */
typedef enum { LANG_SV = 0, LANG_EN, LANG_COUNT } language;

const char *str_get(string_id id);
void str_set_language(language lang);
language str_language(void);
/* The Christmas night (docs/JUL.md): 1 makes str_get give the Christmas texts
   (strings_sv_jul.c) where there is one. Only words change; the game plays the same. */
void str_set_jul(int on);
int str_jul(void);
/* The pair (core/figure.h's PAIR_*): the texts that name a figure or what it carries follow it
   (strings_sv_pair.c, and the trio's, PAIR_ALL, strings_sv_trio.c). campaign_set_pair sets it; a
   menu that shows the pair's pages does too. */
#define STR_PAIRS 4
void str_set_pair(int pair);
int str_pair(void);
/* the text of id for one pair and Christmas setting, whatever is set (for the tests) */
const char *str_get_for(string_id id, int pair, int jul);
/* Whether the Christmas night is on: setting JUL_AUTO follows the date (1 November to 6 January),
   JUL_ON and JUL_OFF hold all year. month 1..12, day 1..31. */
enum { JUL_AUTO = 0, JUL_ON = 1, JUL_OFF = 2 };
int str_jul_on(int setting, int month, int day);

/* A room's made-up name from its four-digit code, like "Mossiga Gläntan": every version makes
   the same name from the same code, so nobody names a room, and nothing more goes over the net. */
void str_room_name(int code, char *out, int max);

#endif
