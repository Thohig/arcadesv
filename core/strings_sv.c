/* Swedish texts (UTF-8). Add strings_en.c with the same ids for an English version. */
#include "strings.h"

const char *const STRINGS_SV[STR_COUNT] = {
    [STR_NONE] = "",
    [STR_ALMOST] = "Nästan!",
    [STR_ESCAPED] = "Han slapp undan igen …",
    [STR_MOSS_SCARED] = "Skrämd av stål!",
    [STR_WATCH] = "Fickuret! Tiden står still",
    [STR_DANDELION] = "Fffuu …",
    [STR_LASSE_RESPAWN] = "Pappa hämtar andan …",
    [STR_MAJKEN_RESPAWN] = "Majken hämtar andan …",
    [STR_BERRY] = "Smultron! +1 dalahäst",
    [STR_ALREADY_HAVE] = " (har redan)",
    [STR_ALL_FLOWERS] = "Sju sorters blommor! Alla dalahästar tillbaka",
    [STR_SOUND_FOUND] = "+1 ljud",
    [STR_HUD_VERY_NEAR] = "Han är alldeles nära …",
    [STR_HUD_BELLS] = "Klockorna hörs",
    [STR_NIGHT_DUSK] = "Skymning",
    [STR_NIGHT_MIDNIGHT] = "Midnatt",
    [STR_NIGHT_LATE] = "Sen natt",
    [STR_NIGHT_DAWN] = "Gryning",
    [STR_DAWN_CAME] = "Gryningen kom … Försök igen!",
    [STR_CREATURE_SLEEP] = "zzz",
    [STR_CREATURE_FALL] = "* * *",
    [STR_CREATURE_SCARED] = "Iiih!",
    [STR_FLOWER_0] = "Prästkrage",
    [STR_FLOWER_1] = "Rödklöver",
    [STR_FLOWER_2] = "Blåklocka",
    [STR_FLOWER_3] = "Midsommarblomster",
    [STR_FLOWER_4] = "Humleblomster",
    [STR_FLOWER_5] = "Kråkvicker",
    [STR_FLOWER_6] = "Käringtand",
    [STR_NAME_LASSE] = "Pappa Lasse",
    [STR_NAME_MAJKEN] = "Majken",
    [STR_NAME_MOSS] = "Mosslurven",
    [STR_TITLE] = "Midsommarnattens tjuv",
    [STR_PRESS_START] = "Tryck på mellanslag för att spela",
    [STR_KEYS_LASSE] = "Pappa Lasse: A D gå, W hoppa, E nyckel, S i luften magplask, S+E fickur, E med Majken på axlarna kastar henne",
    [STR_KEYS_MAJKEN] = "Majken: ← → gå, ↑ hoppa, Enter slangbella, ↓ glid, ↓+Enter maskros. Hoppa ner på Lasse: upp på axlarna, ↑ högt hopp, ↓ ner",
    [STR_PAUSED] = "Paus – tryck Esc",
    [STR_CATCH_MAJKEN] = "Majken fick tag i svansen … men bara en mosstofs!",
    [STR_CATCH_LASSE] = "Han kröp genom en springa – för trång för pappa!",
    [STR_BOTH_OUT] = "Båda hämtar andan … Försök igen!",
    [STR_CONTINUE] = "Enter: fortsätt jakten",
    [STR_PAGE_NEXT] = "W, ↑, E eller Enter: vänd blad",
    [STR_STORY_INTRO_TITLE] = "Midsommarafton",
    [STR_STORY_INTRO] =
        "Medan familjen dansade kring stången smög någon ut genom huset. Det var Mosslurven, "
        "det ensamma skogsväsendet, och under armen bar han farmors speldosa.\n\n"
        "Pappa Lasse tog farfars stålnyckel och fickur, och Majken tog sin slangbella. "
        "Spåret av mossa ledde ut i natten. Före soluppgången måste dosan vara hemma – "
        "annars blir den kvar under hans kulle för alltid.",
    [STR_STORY_TJARNEN_TITLE] = "Tjärnen",
    [STR_STORY_TJARNEN] =
        "Månen låg i vattnet, och från en sten hördes en fiol. Längs stranden låg "
        "fallna stockar, och vittrorna var vakna.\n\n"
        "Någonstans framför dem klingade de stulna klockorna.",
    [STR_STORY_DAWN_TITLE] = "Gryningen kom",
    [STR_STORY_DAWN] =
        "Solen steg över granarna, och spåret av mossa bleknade bort. Men sagor kan läsas om: "
        "Lasse och Majken börjar om där regionen började, och natten är lika ung som då.",
    [STR_STORY_END_TITLE] = "Fortsättning följer …",
    [STR_STORY_END] =
        "Mer av natten är inte skriven än. Skogen, myren, berget och Mosslurvens kulle väntar.\n\n"
        "Tack för att ni spelade!",
    [STR_RIDE_ROCK] = "Pang! Flotten snurrar som en snurra",
    [STR_RIDE_BRANCH] = "Rakt i en mossig gren … pfft!",
    [STR_RIDE_WHIRL] = "Runt, runt, runt …",
    [STR_RIDE_LOG] = "Bom! Över stocken – fast baklänges",
    [STR_RIDE_END] = "Han klev i land! Efter honom!",
    [STR_NACK_SILENT] = "Fiolen tystnar … nu!",
    [STR_NACK_HIT] = "Plask! Stålet binder Näcken",
    [STR_NACK_LAUGH] = "Näcken skrattar och spelar vidare",
    [STR_NACK_GIVES] = "Näcken släpper en stulen klocka!",
    [STR_NACK_NEAR] = "Så nära! Dubbelt bunden",
    [STR_NACK_TIP] = "Kasta nyckeln i vattnet när fiolen tystnar",
    [STR_STORY_NACKEN_TITLE] = "Näcken",
    [STR_STORY_NACKEN] =
        "Bäcken rann ut i en tjärn till, och där satt Näcken på en sten och spelade. "
        "Mosslurven smög förbi bakom honom – men en av de stulna klockorna hade fastnat "
        "i Näckens hår.\n\n"
        "Farfar brukade säga att stål i vattnet binder Näcken, men bara när fiolen tystnar. "
        "Majken lovade att hålla tonerna borta.",
    [STR_STORY_BACKEN_TITLE] = "Bäcken",
    [STR_STORY_BACKEN] =
        "Där tjärnen tog slut rann en bäck ut i skogen, och Mosslurven satte sig på ett stort "
        "näckrosblad och lät strömmen ta honom.\n\n"
        "Lasse och Majken tog var sitt blad efter. Akta stenarna, grenarna och virvlarna – "
        "och plocka upp ljuden som flyter förbi!",
    [STR_MENU_CONTINUE] = "Fortsätt jakten",
    [STR_MENU_NEW] = "Ny jakt",
    [STR_MENU_RESUME] = "Fortsätt",
    [STR_MENU_RESTART] = "Börja om banan",
    [STR_MENU_REREAD] = "Läs sidan igen (banan börjar om)",
    [STR_MENU_PLAYERS_TWO] = "Spelare: två",
    [STR_MENU_PLAYERS_LASSE] = "Spelare: en, som Lasse",
    [STR_MENU_PLAYERS_MAJKEN] = "Spelare: en, som Majken",
    [STR_MENU_SOUND_ON] = "Ljud: på",
    [STR_MENU_SOUND_OFF] = "Ljud: av",
    [STR_MENU_DETAIL_FULL] = "Detaljnivå: full",
    [STR_MENU_DETAIL_LOW] = "Detaljnivå: låg",
    [STR_MENU_FULLSCREEN] = "Helskärm",
    [STR_MENU_KEYS] = "Tangenter",
    [STR_MENU_TITLE] = "Till titeln (jakten är sparad)",
    [STR_MENU_QUIT] = "Avsluta",
    [STR_MENU_NEW_ASK] = "Börja en ny jakt? Den sparade jakten försvinner.",
    [STR_MENU_YES] = "Ja, en ny jakt",
    [STR_MENU_NO] = "Nej",
    [STR_MENU_BACK] = "Tillbaka",
    [STR_MENU_PAUSE] = "Paus",
    [STR_MENU_HELP] = "↑ ↓ välj · ← → ändra · mellanslag eller Enter · Esc tillbaka",
    [STR_MENU_SOLO_NOTE] = "Med en spelare styr datorn den andra, och båda tangentuppsättningarna styr din figur.",
    [STR_MENU_SHELL_KEYS] = "Esc meny · R börja om banan · F1 felsökning · F2 detaljnivå",
    [STR_MENU_NET] = "Spela över nätet",
    [STR_MENU_NET_HELP] = "Var och en spelar på sin egen dator. Den som kommer först väljer bana och figur i menyn.",
    [STR_MENU_NET_WAIT] = "Väntar på medspelaren …",
    [STR_MENU_NET_NONE] = "Hittar inget relä. Starta det på en dator i samma nätverk med node tools/relay/relay.mjs och öppna adressen det visar.",
    [STR_MENU_NET_GONE] = "Förbindelsen med medspelaren bröts.",
    [STR_MENU_NET_OTHER] = "Medspelaren har en annan version av spelet. Ladda om sidan på båda datorerna.",
    [STR_MENU_NET_TITLE] = "Till titeln",
    [STR_MENU_NET_HOST] = "Vänta på en medspelare",
    [STR_MENU_NET_WITH] = "Spela med ",
    [STR_MENU_NET_RELAY] = "Relä: ",
    [STR_MENU_NET_MAC_HELP] = "Macar i samma AppleTalk-nät syns här och kan välja varandra. Mot webben: skriv reläets adress med siffror, till exempel 192.168.1.20, och tryck Enter.",
    [STR_MENU_NET_LOOKING] = "Letar efter andra Macar …",
    [STR_MENU_NET_HOSTING] = "Väntar på en medspelare. De andra Macarna ser dig nu i sin lista.",
    [STR_MENU_NET_CONNECTING] = "Ansluter …",
    [STR_MENU_NET_NO_APPLETALK] = "AppleTalk är inte påslaget. Slå på det i Väljaren.",
    [STR_MENU_NET_NO_TCP] = "Den här Macen har inte MacTCP eller TCP/IP.",
    [STR_MENU_NET_NO_REPLY] = "Inget relä svarar på den adressen.",
    [STR_MENU_NET_BAD_ADDRESS] = "Skriv adressen med siffror, till exempel 192.168.1.20 eller 192.168.1.20:8661.",
    [STR_MENU_NET_DESYNC] = "Spelen på de två datorerna gick isär. Det är ett fel i spelet; berätta gärna vilken bana det hände på.",
    [STR_LEVEL] = "Bana",
    [STR_SHOULDER_THROW] = "Hoppsan, upp!",
    [STR_PIP] = "titi-pyh!",
    [STR_HORSE] = "Bäckahästen! Hoppa av före vattnet!",
    [STR_TOMTE_0] = "Tomten: Mosstussarna är hans spår. Följ dem! Pappa går med A D och Majken med ← →.",
    [STR_TOMTE_1] = "Tomten: Upp på hässjan! Pappa hoppar med W och Majken med ↑.",
    [STR_TOMTE_2] = "Tomten: Håll kvar gå-tangenten en stund, så springer ni.",
    [STR_TOMTE_3] = "Tomten: En vittra! Pappa kastar stålnyckeln med E och Majken skjuter kottar med Enter.",
    [STR_TOMTE_4] = "Tomten: Majken, hoppa ner på pappas axlar! Därifrån når du högt med ↑, och pappas E kastar dig.",
    [STR_TOMTE_5] = "Tomten: Pappa, tryck S i luften. Ett magplask skrämmer allt runt omkring.",
    [STR_TOMTE_6] = "Tomten: Majken glider under med ↓, och ↓ med Enter blåser maskrosfrön som söver.",
    [STR_TOMTE_7] = "Tomten: Bären ger tillbaka en dalahäst. Och plocka midsommarblommorna, alla sju!",
    [STR_TOMTE_8] = "Tomten: Där är han! Pappas fickur, S med E, får honom att stå still en stund.",
    [STR_CHASE_TIP] = "Han springer mot skogen! Träffa honom med nyckeln eller kottarna.",
    [STR_CHASE_HIT] = "Pladask!",
    [STR_CHASE_GIVES] = "Han tappade något!",
    [STR_CHASE_FOREST] = "In i skogen …",
    [STR_STORY_TRADGARDEN_TITLE] = "Trädgården",
    [STR_STORY_TRADGARDEN] =
        "Stången stod kvar på ängen med sina kransar, och fiolerna hade tystnat. I gräset låg "
        "en tuss mossa, och en till, ända bort mot ladan.\n\n"
        "Vid grinden väntade gårdstomten med sin lykta. – Han tog vägen genom trädgården, "
        "sa han. Kom, så visar jag er.",
    [STR_STORY_JAKT_TITLE] = "Jakten över ängen",
    [STR_STORY_JAKT] =
        "Bakom ladan fick de syn på honom. Mosslurven sprang över ängen med speldosan under "
        "armen och kastade mossa efter dem.\n\n"
        "I brynet väntade den mörka skogen. Hann han dit, var han borta.",
};
