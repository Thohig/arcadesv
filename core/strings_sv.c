#include <stdio.h>
/* Swedish texts (UTF-8), the standard. strings_en.c has the English ones, with the same ids. */
#include "strings.h"

const char *const STRINGS_SV[STR_COUNT] = {
    [STR_NONE] = "",
    [STR_ALMOST] = "Nästan!",
    [STR_ESCAPED] = "Han slapp undan igen …",
    [STR_MOSS_SCARED] = "Skrämd!",
    [STR_WATCH] = "Fickuret! Tiden står still",
    [STR_WATCH_GRAB] = "Ett ljud ur säcken!",
    [STR_BONUS_FLOWERS] = "Fem sorters blommor! En bonusbana väntar när banan är klar.",
    [STR_DANDELION] = "Fffuu …",
    [STR_LASSE_RESPAWN] = "Pappa hämtar andan …",
    [STR_MAJKEN_RESPAWN] = "Majken hämtar andan …",
    [STR_BERRY] = "Smultron! +1 dalahäst",
    [STR_ALREADY_HAVE] = " (har redan)",
    [STR_ALL_FLOWERS] = "Sju sorters blommor! Alla dalahästar tillbaka.",
    [STR_SOUND_FOUND] = "+1 ljud",
    [STR_CHURCHBELL_FOUND] = "Kyrkklockan! Bergtrollet tål inte klockklang.",
    [STR_HUD_VERY_NEAR] = "Han är alldeles nära …",
    [STR_HUD_BELLS] = "Klockorna hörs",
    [STR_NIGHT_DUSK] = "Skymning",
    [STR_NIGHT_MIDNIGHT] = "Midnatt",
    [STR_NIGHT_LATE] = "Sen natt",
    [STR_NIGHT_DAWN] = "Snart gryning",
    [STR_NIGHT_HURRY] = "Spåret kallnar",
    [STR_DAWN_CAME] = "Spåret kallnade … Försök igen!",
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
    [STR_KEYS_LASSE] = "Pappa Lasse: attack slår med nyckeln, ner i luften magplask, attack med Majken på axlarna kastar henne.",
    [STR_KEYS_MAJKEN] = "Majken: attack blåser maskrosfrön, ner i spring glid. Hoppa ner på pappa: upp på axlarna, hoppa högt, ner av.",
    [STR_PAUSED] = "Paus – tryck Esc",
    [STR_CATCH_MAJKEN] = "Majken fick tag i svansen … men bara en mosstofs!",
    [STR_CATCH_LASSE] = "Han kröp genom en springa – för trång för pappa!",
    [STR_BOTH_OUT] = "Båda hämtar andan … Försök igen!",
    [STR_CONTINUE] = "Enter: fortsätt jakten",
    [STR_PAGE_NEXT] = "Hopp eller attack: vänd blad",
    [STR_STORY_INTRO_TITLE] = "Midsommarafton",
    [STR_STORY_INTRO] =
        "Medan familjen dansade kring stången smög någon ut genom huset. Det var Mosslurven, "
        "det ensamma skogsväsendet, och under armen bar han farmors speldosa.\n\n"
        "Han hade tagit fler ljud den natten: klockor, en koskälla och en visselpipa – allt som "
        "lät och klingade. Pappa Lasse tog farfars stålnyckel och fickur, och Majken plockade en stor maskros. "
        "Spåret av mossa ledde ut i natten. Före soluppgången måste dosan vara hemma – "
        "annars blir den kvar under hans kulle för alltid.",
    [STR_STORY_TJARNEN_TITLE] = "Tjärnen",
    [STR_STORY_TJARNEN] =
        "Skogen öppnade sig mot en tjärn, och månen låg i vattnet. Långt bort, bortom vattnet, "
        "hördes en fiol. Längs stranden låg fallna stockar, och vittrorna var vakna.\n\n"
        "Någonstans framför dem klingade de stulna klockorna, och i leran syntes Mosslurvens spår.",
    [STR_STORY_DAWN_TITLE] = "Spåret kallnade",
    [STR_STORY_DAWN] =
        "Medan de dröjde torkade mossan, och spåret efter Mosslurven bleknade bort. Men sagor kan "
        "läsas om: Lasse och Majken börjar om där den här delen av natten började, och natten är "
        "lika ung som då.",
    [STR_STORY_END_TITLE] = "Hemma igen",
    [STR_STORY_END] =
        "Så kom speldosan hem till slut. Mosslurven hade inte varit elak, bara ensam, och tystnaden "
        "i skogen hade varit för stor för honom.\n\n"
        "Den kvällen dansade han runt midsommarstången med Lasse och Majken, och alla ljuden han "
        "hade tagit spelade med.",
    [STR_RIDE_ROCK] = "Pang! Rakt på stenen – allt snurrar som en snurra",
    [STR_RIDE_BRANCH] = "Rakt i en mossig gren … pfft!",
    [STR_RIDE_WHIRL] = "Runt, runt, runt …",
    [STR_RIDE_LOG] = "Bom! Över stocken – fast baklänges",
    [STR_RIDE_END] = "Han hoppade av! Efter honom!",
    [STR_BOAT_IN_TIME] = "I takt! Båten flyger fram!",
    [STR_BOAT_START] = "Ro båda två med hopp! Den som ror ensam svänger båten.",
    [STR_NACK_SILENT] = "Fiolen tystnar … nu!",
    [STR_NACK_HIT] = "Plask! Stålet binder Näcken",
    [STR_NACK_LAUGH] = "Näcken skrattar och spelar vidare",
    [STR_NACK_GIVES] = "Näcken släpper en stulen klocka!",
    [STR_NACK_NEAR] = "Nära stenen – dubbelt bunden!",
    [STR_NACK_TIP] = "Slå nyckeln i vattnet när fiolen tystnar.",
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
        "Lasse och Majken tog var sitt blad efter, som flottar. Akta stenarna, grenarna och virvlarna – "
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
    [STR_MENU_NEW_ASK] = "Tomten kliar sig i skägget: – Börja om vid grinden? Säkert? Då glömmer jag var ni var.",
    [STR_MENU_YES] = "Ja, vi börjar om",
    [STR_MENU_NO] = "Nej, vänta",
    [STR_MENU_BACK] = "Tillbaka",
    [STR_MENU_PAUSE] = "Paus",
    [STR_MENU_HELP] = "↑ ↓ välj · ← → ändra · mellanslag eller Enter · Esc tillbaka",
    [STR_MENU_SOLO_NOTE] = "Med en spelare styr datorn den andra, och båda tangentuppsättningarna styr din figur.",
    [STR_MENU_SHELL_KEYS] = "Esc meny · R börja om banan · F1 felsökning · F2 detaljnivå",
    [STR_MENU_NET] = "Spela över nätet",
    [STR_MENU_NET_HELP] = "Var och en spelar på sin egen dator. Den som bjuder in bestämmer i sagoboken vilka två som smyger ut och vem den själv är. Spelare och rum får påhittade namn.",
    [STR_MENU_NET_WAIT] = "Väntar på medspelaren …",
    [STR_MENU_NET_NONE] = "Får ingen kontakt för nätspel just nu. Försök igen om en stund.",
    [STR_MENU_NET_GONE] = "Förbindelsen med medspelaren bröts.",
    [STR_MENU_NET_OTHER] = "Medspelaren har en annan version av spelet. Ladda om sidan på båda datorerna.",
    [STR_MENU_NET_TITLE] = "Till titeln",
    [STR_MENU_NET_HOST] = "Vänta på en Mac i närheten",
    [STR_MENU_NET_WITH] = "Spela med ",
    [STR_MENU_NET_MAC_HELP] = "Bjud in eller gå med med en kod för att spela över internet, också mot webben. Macar i samma AppleTalk-nät syns här direkt.",
    [STR_MENU_NET_LOOKING] = "Letar efter andra Macar …",
    [STR_MENU_NET_HOSTING] = "Väntar på en medspelare. De andra Macarna ser dig nu i sin lista.",
    [STR_MENU_NET_CONNECTING] = "Ansluter …",
    [STR_MENU_NET_NO_APPLETALK] = "AppleTalk är inte påslaget. Slå på det i Väljaren.",
    [STR_MENU_NET_NO_TCP] = "Den här Macen har inte MacTCP eller TCP/IP.",
    [STR_MENU_NET_NO_REPLY] = "Inget relä svarar på den adressen.",
    [STR_MENU_NET_BAD_ADDRESS] = "Skriv adressen med siffror, till exempel 192.168.1.20 eller 192.168.1.20:8661.",
    [STR_MENU_NET_DESYNC] = "Spelen på de två datorerna gick isär. Det är ett fel i spelet, och en rapport om det har skickats så att det kan rättas.",
    [STR_LEVEL] = "Bana",
    [STR_SHOULDER_THROW] = "Hoppsan, upp!",
    [STR_PIP] = "titi-pyh!",
    [STR_HORSE] = "Bäckahästen! Hoppa av före vattnet!",
    [STR_TOMTE_0] = "Tomten: Mosstussarna är hans spår. Följ dem! Pappa går med {L0} {L1} och Majken med {M0} {M1}.",
    [STR_TOMTE_1] = "Tomten: Upp på hässjan! Pappa hoppar med {L2} och Majken med {M2}.",
    [STR_TOMTE_2] = "Tomten: Håll in gå-tangenten en stund, så springer ni.",
    [STR_TOMTE_3] = "Tomten: En vittra! Pappa slår med stålnyckeln, {L4}, och Majken blåser maskrosfrön som söver med {M4}.",
    [STR_TOMTE_4] = "Tomten: Majken, hoppa ner på pappas axlar! Därifrån når du högt med {M2}, och pappas {L4} kastar dig.",
    [STR_TOMTE_5] = "Tomten: Pappa, tryck {L3} i luften för ett magplask. Det fyller igen hål och lossar stenar som sitter fast.",
    [STR_TOMTE_6] = "Tomten: Majken springer och trycker {M3} för att glida under det som är lågt.",
    [STR_TOMTE_7] = "Tomten: Smultronen ger tillbaka en dalahäst. Och plocka midsommarblommorna, alla sju!",
    [STR_TOMTE_8] = "Tomten: Där är han! Han står aldrig still, så håll er tätt efter honom – natten rusar.",
    [STR_TOMTE_9] = "Tomten: Skylten pekar fel – stockstigarna går i ring. Följ mossan på marken, och håll ihop: Skogsrået lockar den som går ensam.",
    [STR_TOMTE_10] = "Tomten: Näckrosbladen går under i takt. Vänta tills de flyter upp, och hoppa sedan!",
    [STR_TOMTE_11] = "Tomten: Ta lyktan, den som bär den har en hand fri. Irrblossen somnar av Majkens maskrosfrön, {M4}.",
    [STR_TOMTE_12] = "Tomten: Pappa lyfter stenar med {L3}. Sitter en sten fast lossnar den av hans magplask – men inte under grottans tak!",
    [STR_TOMTE_13] = "Tomten: Här står ställen för ljuden ni fått tillbaka. Ställ er vid ett och tryck {L3} eller {M3}, så öppnar ljudet vägen.",
    [STR_TOMTE_14] = "Tomten: Här delar sig gången. En går uppe på hyllan och en nere vid golvet – plåtarna på den ena öppnar luckorna på den andra.",
    [STR_TOMTE_15] = "Tomten: Hoppa ner på väsendena uppifrån, så somnar de och ni studsar upp! Flugsvamparna kastar er högt – håll {L2} eller {M2} så kommer ni ännu högre.",
    [STR_TOMTE_16] = "Tomten: Vid grytet kryper den som är liten nog ner med {L3} eller {M3} och kommer upp längre fram.",
    [STR_TOMTE_17] = "Tomten: Stockarna här åker fram och tillbaka – vänta in dem. De murkna rasar när man står på dem, så spring över fort!",
    [STR_TOMTE_18] = "Tomten: Akta klyftorna, och hoppa över stenarna som rullar. Gungbrädan: en står på den låga änden, och den andra hoppar ner hårt på den höga!",
    [STR_CHASE_TIP] = "Han springer mot skogen! Träffa honom med nyckeln eller maskrosfröna.",
    [STR_CHASE_HIT] = "Pladask!",
    [STR_CHASE_GIVES] = "Han tappade något!",
    [STR_CHASE_FOREST] = "In i skogen …",
    [STR_STORY_TRADGARDEN_TITLE] = "Trädgården",
    [STR_STORY_TRADGARDEN] =
        "Stången stod kvar på ängen med sina kransar, och fiolerna hade tystnat. I gräset låg "
        "en tuss mossa, och en till, ända bort mot ladan. Vid grinden väntade gårdstomten med "
        "sin lykta.\n\n"
        "– Han tog vägen genom trädgården, sa han. Kom, så visar jag er.",
    [STR_STORY_JAKT_TITLE] = "Jakten över ängen",
    [STR_STORY_JAKT] =
        "Bakom ladan fick de syn på honom. Mosslurven sprang över ängen med speldosan under "
        "armen och kastade mossa efter dem.\n\n"
        "I brynet väntade den mörka skogen. Hann han dit, skulle han bli svår att hitta i mörkret.",
    [STR_MENU_KEY_RESET] = "Standardtangenter",
    [STR_MENU_KEY_PRESS] = "Tryck på den nya tangenten (Esc ångrar)",
    [STR_MENU_KEY_TAKEN] = "Den tangenten kan inte användas i spelet. Välj en annan (Esc ångrar)",
    [STR_KEY_LEFT] = "Vänster",
    [STR_KEY_RIGHT] = "Höger",
    [STR_KEY_JUMP] = "Hoppa",
    [STR_KEY_DOWN] = "Ner",
    [STR_KEY_ATTACK] = "Attack",
    [STR_KEY_SPACE] = "Mellanslag",
    [STR_MENU_WEB_KEYS] = "Esc meny · R börja om banan · M ljud · F helskärm · F1 felsökning",
    [STR_RADE_SING] = "Någon sjunger mellan träden …",
    [STR_RADE_LURE_LASSE] = "Pappa går som i en dröm mot henne …",
    [STR_RADE_LURE_MAJKEN] = "Majken går som i en dröm mot henne …",
    [STR_RADE_HAND] = "Ett tag i handen – vaken igen!",
    [STR_RADE_HAS] = "Hon skrattar och är borta. Hon tog en dalahäst!",
    [STR_RADE_TURNED] = "Hon vände sig om – ryggen är ihålig!",
    [STR_RADE_TIP] = "Skogsrået lockar! Spring fram och ta den andra i handen, eller träffa henne med nyckeln eller maskrosfröna.",
    [STR_RADE_MEET_TIP] = "Bara ryggen är ihålig. En håller hennes blick, den andra smyger bakom henne.",
    [STR_RADE_LAUGH] = "Hon ser det komma och skrattar …",
    [STR_RADE_HIT] = "Ihålig som en murken stubbe!",
    [STR_RADE_LISTEN] = "Hon lyssnar mot skogen …",
    [STR_NACK_FASTER] = "Näcken spelar fortare! Bladen dansar i dubbel takt.",
    [STR_NACK_CHOIR] = "Grodkören sjunger med Näcken! Skräm ner grodorna, annars spelar han en runda till.",
    [STR_NACK_FROGS_DIVE] = "Plask! Grodorna dök. Nu kan fiolen tystna.",
    [STR_RADE_TWIN] = "Två skogsrån? Det ena är bara ett sken – det fladdrar som löv.",
    [STR_RADE_SKEN] = "Bara ett sken av löv! Skogsrået skrattar.",
    [STR_RADE_GIVES] = "Hon flyr in i skogen och tappar koskällan!",
    [STR_WRONG_PATH] = "Stigen gick i ring! Mossan på marken visar vägen.",
    [STR_SEED_TAKEN] = "Ett jättelikt maskrosfrö!",
    [STR_SEED_GONE] = "Fröet blåste bort.",
    [STR_CHECKPOINT] = "En lykta tänds. Hämtar ni båda andan börjar ni om här.",
    [STR_CHECKPOINT_BACK] = "Tillbaka vid lyktan!",
    [STR_LANTERN_TAKEN] = "Lyktan lyser upp myren!",
    [STR_LANTERN_TIP] = "Den som bär lyktan kan inte attackera. Attack ställer ner den, och den som går fram till den tar den.",
    [STR_SEED_TIP] = "Håll in hopp i luften för att glida under fröet. Uppvinden lyfter. Attack släpper det.",
    [STR_STORY_SKOGEN_TITLE] = "Skogen",
    [STR_STORY_SKOGEN] =
        "Inne i skogen var natten ljus och lila. Stigarna delade sig hela tiden, och en skylt "
        "pekade uppför, mot kullen. Men tussarna av mossa låg kvar på marken.\n\n"
        "Mellan granarna sjöng någon, så vackert att man ville gå dit och aldrig sluta lyssna.",
    [STR_STORY_MYREN_TITLE] = "Myren",
    [STR_STORY_MYREN] =
        "Bortom tjärnen tog skogen slut, och myren bredde ut sig i mörkret. Där var natten så "
        "svart att man inte såg sina egna fötter, för dimman låg tät över mossen. Vid stigens början "
        "stod en lykta och lyste.\n\n"
        "– Gå varsamt, sa pappa. Mossan gungar, och står man still för länge sjunker man. Och den "
        "som bär lyktan har ingen hand över till att slåss.\n\n"
        "Ute över vattnet dansade små ljus. De var vackra, men Majken mindes vad farmor brukade "
        "säga: följ aldrig ett irrbloss.",
    [STR_STORY_BERGET_TITLE] = "Berget",
    [STR_STORY_BERGET] =
        "Visselpipan låg tryggt i Majkens ficka, men spåren efter Mosslurven ledde vidare, upp "
        "mot berget. Där hade vittrorna som sprungit omkring hela natten sina gångar, och längst "
        "in bodde bergtrollet. Någon hade gömt kyrkklockan där.\n\n"
        "– Prata tyst i grottorna, sa pappa. Vittrorna tål inte oväsen, och taket är gammalt.\n\n"
        "Stigen var full av stenar. Pappa spottade i nävarna och lyfte den första.",
    [STR_STONE_LIFTED] = "Pappa lyfter stenen!",
    [STR_STONE_STUCK] = "Den sitter fast i berget – ett magplask kanske?",
    [STR_STONE_LOOSE] = "Stenen lossnade!",
    [STR_STONE_TIP] = "Pappa lyfter en sten med ner, kastar den med attack och ställer ner den med ner igen. Ställ den som ett trappsteg, eller på den platta hällen vid grinden.",
    [STR_CAVE_CREAK] = "Det knakar i taket …",
    [STR_STONE_TOWER] = "Pappa lyfter stenen – med Majken på!",
    [STR_ROOTS_GONE] = "Rötterna drar sig undan för gott!",
    [STR_HELP_PLATE] = "Talgoxen: Den ena står kvar på hällen, så går den andra under luckan!",
    [STR_HELP_HIGH] = "Talgoxen: För högt att hoppa! Bär dit en sten att stå på, eller leta efter en högre plats att hoppa från.",
    [STR_HELP_STUCK] = "Talgoxen: Prova en annan väg! Hoppa med fart, glidtackla med {M3} eller hjälp varandra upp.",
    [STR_HELP_SHOW] = "Talgoxen: Här! Kvitt kvitt – titta var jag sitter.",
    [STR_MENU_HELPER_ON] = "Hjälp när vi fastnar: på",
    [STR_MENU_HELPER_OFF] = "Hjälp när vi fastnar: av",
    [STR_SPLIT_TIP] = "En uppe på hyllan och en nere! Plåtarna på den ena vägen öppnar luckorna på den andra.",
    [STR_TOWER_TIP] = "Hällen på hyllan öppnar rötterna. Majken på en sten – och pappa lyfter stenen!",
    [STR_BONUS_START] = "Plocka midsommarsmultron innan timglaset runnit ut!",
    [STR_BONUS_ROUND] = "Fem smultron! En ny stämma i visan",
    [STR_BONUS_HORSE] = "Tio smultron! En dalahäst i reserv",
    [STR_BONUS_LOST] = "Smultronen rullade iväg!",
    [STR_BONUS_TIME] = "Timglaset har runnit ut",
    [STR_SPARE_HORSE] = "Reservhästen kommer springande!",
    [STR_BONUS_VOICES] = "Nya stämmor: ",
    [STR_BONUS_SPARES] = "Reservhästar: ",
    [STR_DREAM_BEGINS] = "Maran red in er i drömmen. Spring!",
    [STR_DREAM_WOKE] = "Ni vaknade med ett ryck. Det var bara en dröm.",
    [STR_DREAM_VOICE] = "En drömton! Speldosan fick en ny stämma.",
    [STR_MARA_NEAR] = "Hör ni hovarna?",
    [STR_STORY_BONUS_TRADGARDEN_TITLE] = "Kring midsommarstången",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Sju sorters blommor låg i Majkens bukett, och då hände något. Midsommarstången på gården "
        "började snurra av sig själv, och kransarna på armarna svängde runt som en karusell. I "
        "gräset under lyste midsommarsmultron, fler än någon kunde räkna.\n\n"
        "– Bara en liten stund, sa pappa. Mosslurven springer inte långt på en halv minut.\n\n"
        "Men Tomtens katt satt redan och väntade, och den tycker också om smultron.",
    [STR_STORY_BONUS_SKOGEN_TITLE] = "I grantopparna",
    [STR_STORY_BONUS_SKOGEN] =
        "Ute bland granarna stod maskrosfröna så tätt att det såg ut som snö. Vinden tog i, och fröna lyfte mot trädtopparna, där smultronen lyste som små lyktor.\n\n– Bara en halv minut, sa pappa. Sedan springer vi efter Mosslurven igen.",
    [STR_STORY_BONUS_TJARNEN_TITLE] = "Näckrosdansen",
    [STR_STORY_BONUS_TJARNEN] =
        "Tjärnen låg blank, och mitt i den dansade näckrosbladen, upp och ner, dubbelt så fort som förut. På varje blad låg ett smultron.\n\n– De dansar för oss, sa Majken. Kom!",
    [STR_STORY_BONUS_MYREN_TITLE] = "Irrblossens smultron",
    [STR_STORY_BONUS_MYREN] =
        "I mörkret på myren tändes irrblossen, ett efter ett, och där de svävade låg smultron.\n\n– Inte alla, sa pappa. Några av dem vill bara locka ut oss i gölen.\n\nPappa tog lyktan och höll den högt.",
    [STR_STORY_BONUS_BERGET_TITLE] = "Stentrappan",
    [STR_STORY_BONUS_BERGET] =
        "Under berget låg stenarna i högar, och uppe på klipporna växte smultron i varje skreva.\n\n– Jag bygger en trappa, sa pappa och lyfte den första stenen. Du plockar.\n\nMen taket över dem knakade när han tappade den.",
    [STR_STORY_BONUS_KULLEN_TITLE] = "Bland de stulna sakerna",
    [STR_STORY_BONUS_KULLEN] =
        "På kullen låg allt Mosslurven hade tagit, i hyllor och högar. Mellan kittlarna och spinnrockarna växte smultron.\n\n– Försiktigt, viskade Majken. Vittrorna vaktar.",
    [STR_STORY_BATEN_TITLE] = "Båten över tjärnen",
    [STR_STORY_BATEN] =
        "Där bäcken rann ut i tjärnen låg en gammal roddbåt förtöjd vid en al. Långt ute på det "
        "svarta vattnet gled Mosslurven fram på sitt blad, mot den plats där fiolen spelade.\n\n"
        "– Du tar den högra åran, sa pappa. Jag tar den vänstra.\n\n"
        "– Och om bara en av oss ror? frågade Majken.\n\n"
        "– Då åker vi runt i ring, sa pappa. Så vi får ro i takt.",
    [STR_STORY_GANGARNA_TITLE] = "Gångarna delar sig",
    [STR_STORY_GANGARNA] =
        "Inne i berget delade sig gången i två, en uppe på en hylla och en nere vid golvet. "
        "Mellan dem var berget tjockt, och varje gång stängdes av luckor.\n\n"
        "– En plåt där uppe öppnar en lucka här nere, sa pappa och pekade.\n\n"
        "– Då tar jag den övre, sa Majken. Och vi öppnar för varandra.",
    [STR_SECRET_FOUND] = "En gömd speldosa! Den spelar en visa som ingen har hört.",
    [STR_STORY_SECRET1_TITLE] = "Speldosan i gräset",
    [STR_STORY_SECRET1] =
        "Det var länge sedan. En midsommarnatt hade ett barn tappat en liten speldosa i gräset bakom ladan, "
        "och ingen kom tillbaka för att leta.\n\n"
        "Mosslurven hittade den. Han vred på den lilla veven, och den spelade en visa så fin att han satte sig "
        "alldeles stilla i mossan.\n\n"
        "– Den här är min nu, viskade han. Ingen annan ville ha den.",
    [STR_STORY_SECRET2_TITLE] = "Under granarna",
    [STR_STORY_SECRET2] =
        "Varje midsommar hörde Mosslurven dansen från ängen, fiolerna och skratten. Men ingen bjöd in honom.\n\n"
        "Så han satt under granarna och vevade sin speldosa i stället.\n\n"
        "Visan hade blivit kortare. För varje år tappade den en ton, som ett löv som faller.",
    [STR_STORY_SECRET3_TITLE] = "Vid vattnet",
    [STR_STORY_SECRET3] =
        "En natt satte han sig vid tjärnen där Näcken spelade. Han höll upp speldosan och försökte spela med.\n\n"
        "Men den lilla visan drunknade i fiolen, och Näcken märkte honom aldrig.\n\n"
        "Mosslurven gick hem genom vassen och var tyst hela vägen.",
    [STR_STORY_SECRET4_TITLE] = "Ljusen över myren",
    [STR_STORY_SECRET4] =
        "Över myren dansade irrbloss i ring, och Mosslurven tittade på dem från en tuva.\n\n"
        "– Om jag hade en hel midsommarnatt i min speldosa, tänkte han, så skulle jag också kunna dansa.\n\n"
        "Speldosan spelade bara tre toner nu. Sedan blev den tyst.",
    [STR_STORY_SECRET5_TITLE] = "Ekot",
    [STR_STORY_SECRET5] =
        "Uppe på berget ropade han ut i natten:\n\n"
        "– Är det någon som vill lyssna?\n\n"
        "– … lyssna … lyssna, svarade berget. Det var bara hans eget eko.\n\n"
        "Det var då han bestämde sig. Han skulle samla alla midsommarnattens ljud i sin säck, så att speldosan aldrig "
        "mer skulle bli tyst.",
    [STR_STORY_SECRET6_TITLE] = "Den sista tonen",
    [STR_STORY_SECRET6] =
        "Nu sitter han på kullen med säcken full av ljud, och speldosan i knät.\n\n"
        "Han tror att den som har alla ljud aldrig blir ensam.\n\n"
        "Men någonstans i skogen är det två som springer efter honom. En pappa och en flicka, som inte har gett upp. "
        "Kanske är det just det han har väntat på.",
    [STR_MENU_EASY_ON] = "Lätt läge: på",
    [STR_MENU_EASY_OFF] = "Lätt läge: av",
    [STR_MENU_JUL_AUTO] = "Jul: november–december",
    [STR_MENU_JUL_ON] = "Jul: alltid",
    [STR_MENU_JUL_OFF] = "Jul: aldrig",
    [STR_STINA_RESPAWN] = "Stina hämtar andan …",
    [STR_CATCH_STINA] = "Stina fick tag i svansen … men bara en mosstofs!",
    [STR_RADE_LURE_STINA] = "Stina går som i en dröm mot henne …",
    [STR_STINA_CALL] = "Piiiip!",
    [STR_NAME_STINA] = "Stina",
    [STR_NET_LIST] = "Väntar på en medspelare just nu:",
    [STR_NET_WAITED] = ", väntat ",
    [STR_NET_MINUTES] = " min",
    [STR_NET_JUST_NOW] = ", väntat nyss",
    [STR_NET_TAKEN] = "Någon hann före. Välj en annan.",
    [STR_NET_QUICK] = "Snabbspel",
    [STR_NET_INVITE_CODE] = "Bjud in – bara med koden",
    [STR_NET_INVITE_OPEN] = "Bjud in – synas för alla",
    [STR_NET_SEEN_AS] = "Du syns för alla som ",
    [STR_NET_SEEKING] = "Söker en medspelare … ",
    [STR_NET_QUICK_NO] = "Snabbspel går inte just nu. Försök igen om en stund.",
    [STR_NET_HIDDEN_LEFT] = "Du är inte längre med i listan, eftersom fönstret var dolt.",
    [STR_NET_QUICK_ASK] = "Ingen har kommit än. Vänta vidare, eller spela med datorn?",
    [STR_NET_QUICK_WAIT] = "Vänta vidare",
    [STR_NET_QUICK_BOT] = "Spela med datorn",
    [STR_BOOK_TITLE] = "Innan natten börjar",
    [STR_BOOK_INTRO] = "Det var midsommarnatt, och Mosslurven hade stulit ljuden ur trädgården.",
    [STR_BOOK_SAVED_PRE] = "Förra gången somnade de ",
    [STR_BOOK_WHERE1] = "i Trädgården,",
    [STR_BOOK_WHERE2] = "i Skogen,",
    [STR_BOOK_WHERE3] = "vid Tjärnen,",
    [STR_BOOK_WHERE4] = "på Myren,",
    [STR_BOOK_WHERE5] = "på Berget,",
    [STR_BOOK_WHERE6] = "på Kullen,",
    [STR_BOOK_SAVED_GO] = "och nu vaknar de där igen",
    [STR_BOOK_SAVED_NEW] = "men nu börjar de om vid grinden",
    [STR_BOOK_SAVED_BONUS1] = "men först plockar de smultron kring midsommarstången",
    [STR_BOOK_SAVED_BONUS2] = "men först plockar de smultron i grantopparna",
    [STR_BOOK_SAVED_BONUS3] = "men först dansar de bland näckrosorna",
    [STR_BOOK_SAVED_BONUS4] = "men först plockar de smultron bland irrblossen",
    [STR_BOOK_SAVED_BONUS5] = "men först plockar de smultron i stentrappan",
    [STR_BOOK_SAVED_BONUS6] = "men först plockar de smultron bland de stulna sakerna",
    [STR_BOOK_PAIR_PRE] = "Ut genom grinden smög",
    [STR_BOOK_PAIR0] = "Pappa Lasse och Majken.",
    [STR_BOOK_PAIR1] = "Pappa Lasse och lilla Stina.",
    [STR_BOOK_PAIR2] = "Majken och lilla Stina.",
    [STR_BOOK_HOW_PRE] = "De var",
    [STR_BOOK_HOW_TWO] = "två, vid samma tangentbord.",
    [STR_BOOK_HOW_ONE] = "bara en, och datorn hjälpte till.",
    [STR_BOOK_HOW_NET] = "två, men vid varsin dator.",
    [STR_BOOK_HOW_TV] = "framför tv:n, med varsin telefon.",
    [STR_BOOK_ME_PRE] = "Själv var du",
    [STR_BOOK_FRIEND_PRE] = "Kompisen",
    [STR_BOOK_FRIEND_INVITE] = "fick en hemlig kod av dig.",
    [STR_BOOK_FRIEND_CODE] = "hade redan gett dig en kod.",
    [STR_BOOK_FRIEND_QUICK] = "var vem som helst som ville leka.",
    [STR_BOOK_FRIEND_LIST] = "väntade redan någonstans.",
    [STR_BOOK_FRIEND_NEAR] = "satt vid en Mac alldeles i närheten.",
    [STR_BOOK_EASY_PRE] = "Och de kände sig",
    [STR_BOOK_EASY_ON] = "lite pirriga (lätt läge).",
    [STR_BOOK_EASY_OFF] = "modiga som bergtroll.",
    [STR_BOOK_TURN] = "Vänd blad →",
    [STR_BOOK_ASK_SAVED] = "Tomten gäspar: – Ska ni vakna där ni somnade, eller börja om?",
    [STR_BOOK_ASK_PAIR] = "Tomten undrar: – Vilka två smyger ut i natt?",
    [STR_BOOK_ASK_HOW] = "Tomten räknar på fingrarna: – Hur många är ni som ska jaga Mosslurven?",
    [STR_BOOK_ASK_ME] = "Tomten pekar: – Och vem vill du själv vara?",
    [STR_BOOK_ASK_FRIEND] = "Tomten kikar bakom stenen: – Var gömmer sig kompisen?",
    [STR_BOOK_ASK_EASY] = "Tomten blinkar: – Hur modiga känner ni er i natt?",
    [STR_BOOK_ASK_TURN] = "Tomten nickar: – Då så! Vänd blad, så börjar sagan.",
    [STR_BOOK_BLANK] = "…",
    [STR_BOOK_HELP] = "↑ ↓ välj rad · ← → byt ord · Enter vänd blad · Esc tillbaka",
    [STR_MENU_KEYCARD] = "Tangentkort",
    [STR_TIP_NIGHT] = "Tomten: Ser ni fickuret högst upp? Hinner ni inte fram innan natten är slut kallnar spåret. Skynda er!",
    [STR_TIP_HORSE] = "Aj! Ett väsen tog en dalahäst. Ett smultron ger tillbaka den.",
    [STR_TIP_FLOWER] = "En midsommarblomma! Fem sorter i samma bana öppnar en hemlighet …",
    [STR_STOMP] = "Studs!",
    [STR_MUSH_BOUNCE] = "Flugsvampen kastar högt!",
    [STR_PIT_FALL] = "Ner i stupet … tillbaka i en bubbla!",
    [STR_LOG_CREAKS] = "Det knakar – stocken är murken!",
    [STR_SEESAW_THROW] = "Iväg med gungbrädan!",
    [STR_NEST_BUMP] = "Det låg något i holken!",
    [STR_BURROW_IN] = "Ner i grytet …",
    [STR_BURROW_LOOT] = "Grävlingens förråd!",
    [STR_ROLL_COMES] = "Stenar rullar – hoppa!",
    [STR_PINE_FALLS] = "Kotten lossnar!",
    [STR_BOOK_JUL_PRE] = "Det var",
    [STR_BOOK_JUL_ON] = "julnatt,",
    [STR_BOOK_JUL_OFF] = "midsommarnatt,",
    [STR_BOOK_JUL_POST] = "och Mosslurven hade stulit ljuden ur trädgården.",
    [STR_BOOK_HELPER_PRE] = "Om de körde fast",
    [STR_BOOK_HELPER_ON] = "viskade talgoxen ett gott råd.",
    [STR_BOOK_HELPER_OFF] = "fick de klura ut det själva.",
    [STR_BOOK_ASK_JUL] = "Tomten tittar ut genom fönstret: – Är det jul i sagan i natt, eller midsommar?",
    [STR_BOOK_ASK_HELPER] = "Tomten kliar sig i skägget: – Vill ni att talgoxen viskar ett råd när ni kör fast?",
    [STR_BOOK_ASK_KEYS] = "Tomten visar händerna: – Här står vilka tangenter som gör vad. Där kan ni byta dem också.",
    [STR_BOOK_KEYS_FM] = "F helskärm · M ljud av eller på",
    [STR_BOOK_KEYS_F] = "F helskärm",
    [STR_BOOK_KEYS_M] = "M ljud av eller på",
    [STR_BERRY_SPARE] = "Smultron! En dalahäst i reserv",
    [STR_BERRY_FULL] = "Mums! Alla dalahästar är redan med.",
    [STR_BOOK_LANG_PRE] = "Sagan berättas på",
    [STR_BOOK_LANG_SV] = "svenska.",
    [STR_BOOK_LANG_EN] = "English.",
    [STR_BOOK_ASK_LANG] = "Tomten kliar sig i skägget: – Vilket språk pratar ni? (The Gnome asks which language you speak.)",
    [STR_BOOK_EASY_BRAVE] = "modigast i hela socknen (tändstickor).",
    [STR_MENU_BRAVE_ON] = "Modigt läge: på",
    [STR_MATCH_LEFT3] = "En tändsticka flammar upp, och lyktan lyser igen. Det skramlar fortfarande i asken.",
    [STR_MATCH_LEFT2] = "En tändsticka flammar upp, och lyktan lyser igen. Två stickor kvar i asken.",
    [STR_MATCH_LEFT1] = "En tändsticka flammar upp, och lyktan lyser igen. Bara en sticka kvar!",
    [STR_MATCH_LAST] = "Den sista tändstickan! Var rädda om lyktan nu.",
    [STR_MATCH_FOUND] = "I näverasken låg också en tändsticka. Den får följa med i asken!",
    [STR_STORY_MATCHES_TITLE] = "Asken är tom",
    [STR_STORY_MATCHES] =
        "Det skramlade inte längre i tändsticksasken. Lyktan slocknade, och mörkret föll tätt "
        "över dem.\n\n"
        "Långt borta satt Mosslurven på en sten och räknade de stulna ljuden, ett i taget, och han "
        "log i mörkret.\n\n"
        "Men sagor kan läsas om. I en lada fann de en ny ask med tre stickor, och de började om där "
        "den här delen av natten började.",
    [STR_HOLJE_TIP] = "Höljet har ingen botten … men i drömmen finns det alltid en väg. Våga stå stilla!",
    [STR_DREAM_BRIDGE] = "Dimman från drömmen ligger kvar över höljet!",
    [STR_STORY_MYREN_BRAVE] = "Och de som drömmer på myren, sa farmor, kommer dit ingen vaken kan gå.",
    [STR_BOOK_PAIR_ALL] = "alla tre: Pappa Lasse, Majken och lilla Stina.",
    [STR_MENU_RESTART_MATCH] = "Börja om banan (kostar en sticka)",
    [STR_MENU_REREAD_MATCH] = "Läs sidan igen (kostar en sticka)",
    [STR_REC_FLOWERS] = "Blommor som fattas här – ",
    [STR_REC_MISSED] = "Blommor ni gick förbi – ",
    [STR_REC_ALL_FOUND] = "Ni har hittat alla sju sorterna i den här banan.",
    [STR_REC_AT_START] = "i början: ",
    [STR_REC_AT_MIDDLE] = "i mitten: ",
    [STR_REC_AT_END] = "mot slutet: ",
    [STR_REC_WREATH] = "Krans: alla blommor och alla stulna ljud i en och samma bana.",
    [STR_REC_SECRETS] = "Gömda speldosor: ",
    [STR_STORY_NET_TITLE] = "Dimman mellan dem",
    [STR_STORY_NET] =
        "Dimman drog in från skogen, tjock som ull, och en stund kunde de inte se varandra.\n\n"
        "– Pappa? ropade Majken.\n\n"
        "– Majken? ropade pappa.\n\n"
        "När dimman lättade stod de sida vid sida igen. Men den ena gick lite stelt, som i sömnen, "
        "och talgoxen tittade undrande på dem.\n\n"
        "– Vi fortsätter ändå, sa de. Mosslurven får inte komma undan.\n\n"
        "(Den andra spelaren försvann från nätet. Datorn spelar nu den figuren, och ingenting sparas.)",
    [STR_STORY_RING_TITLE] = "Lyktgubbarna",
    [STR_STORY_RING] =
        "Mitt ute på myren dansade lyktgubbarna i ring. De var fem, små och krokiga, och var och "
        "en bar sitt eget ljus – det var de som var irrblossen. Ur ett av ljusen hördes en "
        "visselpipa, den som Mosslurven hade tagit från vallflickan.\n\n"
        "– Håll ögonen på det som visslar, viskade Majken. De byter plats när de dansar.\n\n"
        "– Och i lyktans sken syns det vilka som ljuger, sa pappa.",
    [STR_RING_SHOW] = "Lyktgubbarna dansar. Följ ljuset som visslar!",
    [STR_RING_ON] = "Ingen valde. De dansar igen …",
    [STR_RING_TURN] = "De vänder! Håll ögonen på den rätta.",
    [STR_RING_LAUGH] = "De skrattar och dansar vidare …",
    [STR_RING_WRONG] = "Fel ljus! Lyktgubbarna skrattar.",
    [STR_RING_RIGHT] = "Rätt ljus! Det visslar.",
    [STR_RING_GIVES] = "Lyktgubbarna skingras och tappar visselpipan!",
    [STR_RING_TIP] = "Bär lyktan nära: de falska ljusen grinar. Den andra träffar det rätta.",
    [STR_TROLL_ROARS] = "Trollet böjer sig ner och vrålar!",
    [STR_TROLL_EARS] = "Klockan! Trollet håller för öronen och backar.",
    [STR_TROLL_VITTRA] = "En vittra smyger efter klockan! Skräm bort henne.",
    [STR_TROLL_VITTRA_BELL] = "Vittran drar iväg med klockan!",
    [STR_TROLL_FAR] = "För långt bort! Trollet skrattar.",
    [STR_TROLL_LAUGH] = "Trollet skrattar: det vrålar inte nu.",
    [STR_TROLL_FLEES] = "Trollet flyr in i berget och tappar näverluren!",
    [STR_TROLL_TIP] = "Pappa bär klockan nära trollet. När det vrålar: ring på den med nyckeln eller ett maskrosfrö!",
    [STR_BELL_LIFTED] = "Pappa lyfter kyrkklockan. Den är tung!",
    [STR_CART_RAS] = "Ras! Spåret tar slut.",
    [STR_CART_BEAM] = "Aj! Pappa slog huvudet i bjälken.",
    [STR_CART_GAP] = "Vagnen skumpar ner i glappet!",
    [STR_CART_VITTRA] = "En vittra på rälsen!",
    [STR_CART_SCARED] = "Vittran hoppar undan!",
    [STR_DROP_SHOT] = "Majken prickar den i tid!",
    [STR_DROP_HIT] = "Aj! Rakt i huvudet!",
    [STR_CHASE_NEAR_FOX] = "Räven springer ikapp kärran!",
    [STR_CHASE_NEAR_NACK] = "Något simmar efter er under ytan …",
    [STR_CHASE_NEAR_VITTRA] = "En vittra rullar ikapp på spåret bredvid!",
    [STR_CHASE_GRAB] = "Den tog ett ljud ur korgen!",
    [STR_CHASE_NIP] = "Den nafsar efter er, men korgen är tom!",
    [STR_BARROW_FENCE] = "Rakt in i gärdesgården!",
    [STR_BARROW_HEN] = "Kackel och fjädrar!",
    [STR_BARROW_LINE] = "Majken fick en skjorta i ansiktet!",
    [STR_BARROW_SCARED] = "Hönan flaxar undan!",
    [STR_STORY_KARRAN_TITLE] = "Nerför backen",
    [STR_STORY_KARRAN] =
        "Mosslurven sprang nerför backen mot ängen, fortare än någon kunde springa. Vid ladan stod "
        "Tomtens skottkärra.\n\n"
        "– Hoppa i, sa pappa, så kör jag!\n\n"
        "Majken satte sig i kärran, och så bar det av nerför backen, förbi gärdesgårdarna och "
        "hönsen och tvätten som hängde på tork.",
    [STR_GLIDE_SHOVE] = "Vinden blåser på!",
    [STR_HORSE_SHOVE] = "Skynda efter hästen!",
    [STR_HORSE_BOLT] = "Hästen skenar! Den som sitter främst lugnar den med ner, lugnt i takt.",
    [STR_HORSE_CALM] = "Hästen lugnar sig.",
    [STR_HORSE_UP] = "Hästen kliver upp ur gölen!",
    [STR_STORY_HASTEN_TITLE] = "Den vita hästen",
    [STR_STORY_HASTEN] =
        "Ute på myren stod en vit häst och betade, blek som dimman. Mosslurven var redan långt "
        "borta bland tuvorna.\n\n"
        "– Den springer fortare än vi, sa Majken. Men den vill ner i vattnet.\n\n"
        "– Då hoppar vi av innan, sa pappa.\n\n"
        "Och så satt de upp, båda två, och hästen for i väg över myren.",
    [STR_STORY_FROET_TITLE] = "Över trädtopparna",
    [STR_STORY_FROET] =
        "Mosslurven klättrade upp i den högsta granen och hoppade, och ett maskrosfrö stort som ett "
        "paraply bar honom bort över skogen.\n\n"
        "– Där står fler, sa Majken och pekade.\n\n"
        "De tog var sitt frö och sprang. Vinden lyfte dem över trädtopparna, högt över mossan, "
        "där kråkorna flög och någon sjöng långt borta.",
    [STR_CART_SWITCH] = "Växeln slår om!",
    [STR_HEAP_UP] = "Högen reser sig ur vägen för gott!",
    [STR_CRACK_TIP] = "Majken kryper genom springan med {M3}. Pappa är för stor!",
    [STR_FENCE_TIP] = "Gärdesgården är för tät att krypa under. Majken springer och glidtacklar under med {M3}!",
    [STR_HOLE_TIP] = "Grävlingen gräver hål i vägen! Hoppa över dem, eller fyll igen ett med pappas magplask.",
    [STR_HOLE_FILLED] = "Hålet är igenfyllt!",
    [STR_NET_INVITE] = "Bjud in en medspelare",
    [STR_NET_JOIN] = "Gå med, kod: ",
    [STR_NET_CODE] = "Din kod: ",
    [STR_NET_INVITED] = "Be medspelaren välja Spela över nätet och Gå med, och skriva koden. Väntar …",
    [STR_NET_LINK] = "Eller skicka den här länken:",
    [STR_NET_JOIN_ASK] = "Skriv koden du har fått, fyra siffror:",
    [STR_NET_JOIN_GO] = "Gå med",
    [STR_NET_NO_CODE] = "Ingen väntar med den koden. Kontrollera siffrorna och försök igen.",
    [STR_NET_NO_RELAY] = "Nätspel över internet är inte igång än.",
    [STR_NET_WITH] = "Du spelar med ",
    [STR_NET_KIND_WEB] = " (webben)",
    [STR_NET_KIND_MAC] = " (Mac)",
    [STR_NET_KIND_SDL] = " (dator)",
    [STR_NET_SOMEONE] = "en medspelare",
    [STR_NET_NEAR] = "Spela med ",
    [STR_NET_RECONNECTING] = "Förbindelsen bröts. Ansluter igen …",
    [STR_NET_PEER_LOST] = "Medspelarens förbindelse bröts. Väntar på att den kommer tillbaka …",
    [STR_NET_BACK] = "Förbindelsen är tillbaka!",
    [STR_NET_IN] = " i ",
    [STR_MENU_MUSIC_ALWAYS] = "Musik: alltid",
    [STR_MENU_MUSIC_SOMETIMES] = "Musik: ibland",
    [STR_MENU_MUSIC_OFF] = "Musik: av",
    [STR_BOT_TAKES] = "Datorn spelar ",
    [STR_BOT_TAKES_KEY] = " – tryck på en tangent för att ta tillbaka",
    [STR_UPDATE_AVAILABLE] = "Ny version finns – hämta den",
    [STR_UPDATE_FETCHING] = "Hämtar ny version … ",
    [STR_UPDATE_DONE] = "Klart! Avsluta och starta den nya",
    [STR_UPDATE_FAILED] = "Hämtningen misslyckades – försök igen",
    [STR_NET_ALONE] = "Medspelaren kom inte tillbaka. Datorn spelar ",
    [STR_NET_AWAY] = "Datorn spelade din figur medan fönstret var dolt.",
    [STR_TRIP_TIP] = "En snubbeltråd! Hoppa över dem, eller blås av dem med maskrosfrön.",
    [STR_MOSSBALL_TIP] = "Mosslurven kastade en mossboll! Den blir en gungande matta. Stå inte still på den.",
    [STR_MAGPIE_TIP] = "Skatan snodde en blomma! Träffa den så tappar den blomman.",
    [STR_MAGPIE_STOLE] = "Skatan snodde en blomma!",
    [STR_MAGPIE_DROP] = "Skatan tappade blomman!",
    [STR_VATTE_TIP] = "Vätten rullade ihop sig till sten! Lasse öppnar den med magplask, eller träffa den på avstånd.",
    [STR_QUAG_TIP] = "Gungfly! Marken gungar och sjunker. Stå inte still!",
    [STR_FOG_TIP] = "Dimman! Plattformarna syns bara nära er. Den som går först visar vägen.",
    [STR_BUSH_TIP] = "Lasse tränger sig genom busken. Majken kryper, eller hoppar över.",
    [STR_OWL_TIP] = "Ugglan dyker mot den som står still! Håll dig i rörelse, eller stå under grenarna.",
    [STR_FENCE_OPEN] = "Grinden står öppen för gott!",
    [STR_CHIME_RUNG] = "Det klingar över kullen, och sakerna svarar!",
    [STR_CHIME_TIP] = "Ställ dig vid ställningen och tryck {L3} eller {M3}: ljudet väcker sakerna på kullen.",
    [STR_CHASE_HILLTOP] = "Upp mot toppen av kullen …",
    [STR_DAWN_SHOVE] = "Gryningsljuset knuffar på!",
    [STR_DAWN_FLOWER] = "Gryningsljuset knuffar på, och en blomma föll!",
    [STR_DAWN_CHASE_TIP] = "Han springer mot toppen! Häng med solen och träffa honom med nyckeln eller maskrosfröna.",
    [STR_KULLE_OUT] = "Ut ur högen!",
    [STR_KULLE_SIT] = "Han orkar inte mer. Han sätter sig ner …",
    [STR_FINALE_SAD] = "Mosslurven är ledsen. Vad kan ni ge honom?",
    [STR_FINALE_TIP] = "Ta upp en gåva och bär den till Mosslurven.",
    [STR_FINALE_BOUQUET] = "Atjoo! Han nyser, och blommorna yr åt alla håll.",
    [STR_FINALE_HORSE] = "Han vill rida på dalahästen, men den är för liten. Han trillar omkull.",
    [STR_FINALE_AGAIN] = "Han är lika ledsen. Försök med något annat!",
    [STR_FINALE_MELODY] = "Ni spelar speldosans visa på alla ljud ni har hittat …",
    [STR_FINALE_GIVE] = "Mosslurven ler försiktigt och räcker fram speldosan.",
    [STR_FINALE_DANCE] = "Han bjuds in till midsommarfesten, och han dansar!",
    [STR_FINALE_GUESTS] = "Tomten, skogsrået, Näcken, lyktgubbarna och bergtrollet kommer också!",
    [STR_KULLE_TIP] = "Den ena står vid högen han gömmer sig i, den andra väntar där han springer!",
    [STR_STORY_SOLUPPGANG_TITLE] = "Mot soluppgången",
    [STR_STORY_SOLUPPGANG] =
        "Högst upp på kullen tog stigen slut. Där låg Mosslurvens bo, av allt han hade tagit: "
        "kittlar och klockor, pallar och spinnrockar, och mitt i alltihop speldosan.\n\n"
        "– Nu kan han inte springa längre, viskade Majken.\n\n"
        "Talgoxen satt på en av högarna och pep. Den visste var han var.",
    [STR_STORY_GRYNING_TITLE] = "Gryningsjakten",
    [STR_STORY_GRYNING] =
        "Högst upp på kullen glimmade något, och där sprang Mosslurven med speldosan under armen. "
        "Bakom Lasse och Majken steg solen upp över skogen.\n\n"
        "– Nu kan han inte gömma sig längre, sa pappa. Solen hinner ifatt honom.\n\n"
        "Men solen hann ifatt dem också. Den som blev efter fick gryningsljuset i ryggen, och det "
        "knuffade på.",
    [STR_STORY_KULLEN_TITLE] = "Mosslurvens kulle",
    [STR_STORY_KULLEN] =
        "Bakom berget sluttade marken ner mot en mossig kulle, och himlen bakom den hade börjat "
        "ljusna. Överallt låg saker som Mosslurven hade burit hem: klockor och bjällror, kittlar, "
        "en spinnrock och gamla stolar i högar.\n\n"
        "– Det är så tyst, viskade Majken. Allt som brukar låta är alldeles tyst.\n\n"
        "Längs stigen stod tomma ställningar. Pappa såg på bjällran, koskällan, fiolen, visselpipan "
        "och näverluren som de hade fått tillbaka under natten.\n\n"
        "– Då får vi låta åt dem, sa han.",
    [STR_STORY_GRUVAN_TITLE] = "Gruvvagnen",
    [STR_STORY_GRUVAN] =
        "Bakom porten stod en gammal gruvvagn på rälsen, och långt nere i gången hördes ett gnissel: "
        "Mosslurven hade tagit en egen vagn.\n\n"
        "– Hoppa i, sa pappa. Du lägger om växlarna, Majken, och jag duckar för bjälkarna.\n\n"
        "Vittrornas gångar grenade sig åt alla håll, och på sidospåren glimmade något som klang.",
    [STR_STORY_TROLLET_TITLE] = "Bergtrollet",
    [STR_STORY_TROLLET] =
        "Djupt inne under berget stod en port av sten, och framför den stod ett troll. Det var "
        "större än ladan hemma, med mossa i håret och en näsa som en rotknöl. Bakom porten väntade "
        "gruvvagnen, och någonstans där inne sprang Mosslurven.\n\n"
        "– Troll tål inte klockklang, viskade pappa. Det vet varenda kyrkbacke.\n\n"
        "Och kyrkklockan som Mosslurven hade tappat låg kvar på stigen bakom dem.",
    [STR_STORY_RADET_TITLE] = "Skogsrået",
    [STR_STORY_RADET] =
        "I en glänta stod hon: en vacker kvinna med långt hår, som log och sjöng. Bakom henne "
        "hängde en koskälla i en gren – en som Mosslurven hade stulit och lämnat hos henne.\n\n"
        "– Den som hon tittar på får hålla hennes blick, sa pappa, medan den andra smyger runt. "
        "Ett skogsrå är vackert bara framifrån. Ryggen är ihålig som en murken stubbe, och den "
        "vill hon aldrig visa. En träff i ryggen, så flyr hon.",
    [STR_BONUS_RAIN] = "Smultronregn! Men en vittra vaknade.",
    [STR_BONUS_BEAT] = "Smultronen syns bara i takt med musiken.",
    [STR_BONUS_CAT] = "Tomtens katt snor smultronen ingen hunnit ta!",
    [STR_BONUS_STONES] = "Stenarna läggs tillbaka varje runda. Bygg trappan igen!",
    [STR_MENU_PLAY] = "Spela",
    [STR_MENU_SETTINGS] = "Inställningar",
    [STR_SPLASH_SUB] = "En saga om en midsommarnatt, för en till tre",
    [STR_SPLASH_PRESS] = "Tryck på en tangent",
    [STR_END_TITLE] = "Slut",
    [STR_END_SOUNDS] = "Stulna ljud som kom hem: ",
    [STR_END_VOICES] = "Stämmor i musiken: ",
    [STR_END_THANKS] = "Tack för att ni spelade!",
    [STR_TITLE_KNOCK] = "Knack!",
};

void str_room_name(int code, char *out, int max)
{
    /* the same room has its name in each language (the code is what is shared) */
    static const char *const ADJ[LANG_COUNT][12] = {
        { "Mossiga", "Gröna", "Soliga", "Dimmiga", "Tysta", "Gamla", "Ljusa", "Blommiga", "Lugna", "Hemliga", "Sköna", "Vilda" },
        { "Mossy", "Green", "Sunny", "Misty", "Quiet", "Old", "Bright", "Flowery", "Calm", "Secret", "Lovely", "Wild" },
    };
    static const char *const PLACE[LANG_COUNT][12] = {
        { "Gläntan", "Backen", "Tjärnen", "Ängen", "Hagen", "Stigen", "Lunden", "Kärret", "Stugan", "Bryggan", "Kullen", "Dungen" },
        { "Glade", "Slope", "Tarn", "Meadow", "Pasture", "Path", "Grove", "Fen", "Cottage", "Jetty", "Hill", "Thicket" },
    };
    unsigned n = code < 0 ? 0u : (unsigned)code;
    language l = str_language();
    if (max <= 0) return;
    snprintf(out, (size_t)max, "%s %s", ADJ[l][n % 12], PLACE[l][(n / 12) % 12]);
}
