/* The texts that change with the pair (docs/PLAN_STINA.md): Tomten's tips, the story pages and
   the hints that name a figure or what it carries. Lasse + Stina and Majken + Stina have their
   own; every other id falls back to strings_sv.c. {L..} are the keys of the one in place 0,
   {M..} of the one in place 1. The _JUL tables are the Christmas night's: str_get takes one of
   them first, and every id with both a Christmas text and a pair text has one there
   (test_strings). The core never reads a text, so the game plays the same. */
#include "strings.h"

/* ---- Lasse + Stina: Pappa carries, lifts and has the key; Stina rides, pushes, whistles ---- */
const char *const STRINGS_SV_LASSE_STINA[STR_COUNT] = {
    [STR_KEYS_LASSE] = "Pappa Lasse: attack slår med nyckeln, ner i luften magplask, ner+attack fickuret, attack med Stina på axlarna kastar henne.",
    [STR_KEYS_MAJKEN] = "Stina: attack blåser en ljudvåg i sälgpipan, ner+attack en lång ton, ner kryper. Hoppa ner på pappa: upp på axlarna, hoppa högt, ner av.",
    [STR_MENU_NET_HELP] =
        "Var och en spelar på sin egen dator. Den som bjuder in väljer vilka två, och spelar Pappa Lasse, eller Stina om det är "
        "valt under Inställningar. Spelare och rum får påhittade namn.",

    [STR_TOMTE_0] = "Tomten: Mosstussarna är hans spår. Följ dem! Pappa går med {L0} {L1} och Stina med {M0} {M1}.",
    [STR_TOMTE_1] = "Tomten: Upp på hässjan! Pappa hoppar med {L2} och Stina med {M2}.",
    [STR_TOMTE_3] = "Tomten: En vittra! Pappa slår med stålnyckeln, {L4}, och Stina blåser en ljudvåg i sälgpipan med {M4}.",
    [STR_TOMTE_4] = "Tomten: Stina, hoppa ner på pappas axlar! Därifrån når du högt med {M2}, och pappas {L4} kastar dig.",
    [STR_TOMTE_6] = "Tomten: Stina kryper under det som är lågt med {M3}, och {M3} med {M4} blåser en lång ton som skrämmer fåglarna.",
    [STR_TOMTE_11] = "Tomten: Ta lyktan, den som bär den har en hand fri. Irrblossen somnar av Stinas långa ton, {M3} med {M4}.",

    [STR_STONE_TOWER] = "Pappa lyfter stenen – med Stina på!",
    [STR_TOWER_TIP] = "Hällen på hyllan öppnar rötterna. Stina på en sten – och pappa lyfter stenen!",
    [STR_TROLL_TIP] = "Pappa bär klockan nära trollet. När det vrålar: ring på den med nyckeln eller en ljudvåg!",
    [STR_DROP_SHOT] = "Stina blåser bort den i tid!",
    [STR_BARROW_LINE] = "Stina fick en skjorta i ansiktet!",
    [STR_CRACK_TIP] = "Stina kryper genom springan med ↓. Pappa är för stor!",
    [STR_FENCE_TIP] = "Gärdesgården är tät, men Stina är så liten att hon kryper under med ↓!",
    [STR_VATTE_TIP] = "Vätten rullade ihop sig till sten! Lasse öppnar den med magplask, eller blås på den på avstånd.",
    [STR_BUSH_TIP] = "Lasse tränger sig genom busken. Stina kryper, eller hoppar över.",
    [STR_TRIP_TIP] = "En snubbeltråd! Hoppa över dem, eller blås av dem med sälgpipan.",
    [STR_CHASE_TIP] = "Han springer mot skogen! Träffa honom med nyckeln eller ljudvågorna.",
    [STR_DAWN_CHASE_TIP] = "Han springer mot toppen! Häng med solen och träffa honom med nyckeln eller ljudvågorna.",
    [STR_RADE_TIP] = "Skogsrået lockar! Spring fram och ta den andra i handen, eller träffa henne med nyckeln eller ljudvågorna.",

    [STR_HOWTO_0] =
        "Mosslurven har stulit farmors speldosa och midsommarnattens ljud. Pappa Lasse och lillasyster Stina följer hans spår av "
        "mossa genom natten, region för region. I slutet av varje bana är ni honom nära, men han slinker undan till nästa.\n\n"
        "Fickuret högst upp i mitten visar hur långt natten har kommit. Varje del av resan har sin egen bit av natten. "
        "Hinner ni inte igenom den kallnar spåret, och ni börjar om där den delen började. Spelet sparas mellan banorna.\n\n"
        "Är du ensam väljer du under Inställningar om du är Lasse eller Stina. Datorn spelar den andra: den följer dig, "
        "väntar in dig och hjälper till där det behövs två.",
    [STR_HOWTO_2] =
        "{L0} och {L1} går, och håller han in tangenten springer han. {L2} hoppar.\n\n"
        "{L4} slår med stålnyckeln. Stål skrämmer väsen och Mosslurven.\n"
        "{L3} i luften är ett magplask som skrämmer allt runt omkring.\n"
        "{L3} med {L4} drar upp fickuret: väsendena och Mosslurven står still en stund, men natten rusar. Hinner någon fram "
        "till honom tar den ett ljud ur hans säck.\n"
        "{L3} bredvid en sten lyfter den, {L4} kastar den och {L3} ställer ner den.\n\n"
        "När Stina sitter på pappas axlar kastar {L4} upp henne.",
    [STR_HOWTO_3_TITLE] = "Stina",
    [STR_HOWTO_3] =
        "{M0} och {M1} går och springer, och {M2} hoppar. Hon är liten och lätt: gungflyet bär henne, men en träff "
        "knuffar henne långt.\n\n"
        "{M4} blåser en ljudvåg i sälgpipan. Den fäller det första väsen den möter en kort stund och tar ner det som "
        "flyger mot er.\n"
        "{M3} med {M4} blåser en lång ton: fåglarna flyger i väg och irrblossen somnar.\n"
        "{M3} vid en springa eller en gärdesgård kryper hon under.\n"
        "Lyktan hon bär viker undan dimman runt henne.\n\n"
        "Hoppa ner på pappas axlar. Därifrån hoppar hon högt med {M2}, och {M3} tar henne ner.\n"
        "Hon knuffar en sten genom att gå mot den. Står hon på en sten när pappa lyfter den, bär han henne.",

    [STR_STORY_INTRO] =
        "Medan familjen dansade kring stången smög någon ut genom huset. Det var Mosslurven, "
        "det ensamma skogsväsendet, och under armen bar han farmors speldosa.\n\n"
        "Han hade tagit fler ljud den natten: klockor, en koskälla och en visselpipa – allt som "
        "lät och klingade. Majken hade somnat i hängmattan, så Pappa Lasse tog farfars stålnyckel och fickur, "
        "och lillasyster Stina tog sin sälgpipa och sin lykta. Spåret av mossa ledde ut i natten. Före soluppgången "
        "måste dosan vara hemma – annars blir den kvar under hans kulle för alltid.",
    [STR_STORY_DAWN] =
        "Medan de dröjde torkade mossan, och spåret efter Mosslurven bleknade bort. Men sagor kan läsas om: Lasse och "
        "Stina börjar om där den här delen av natten började, och natten är lika ung som då.",
    [STR_STORY_END] =
        "Så kom speldosan hem till slut. Mosslurven hade inte varit elak, bara ensam, och tystnaden i skogen "
        "hade varit för stor för honom.\n\n"
        "Den kvällen dansade han runt midsommarstången med Lasse och Stina – och Majken, som hade vaknat i "
        "hängmattan – och alla ljuden han hade tagit spelade med.",
    [STR_STORY_NACKEN] =
        "Bäcken rann ut i en tjärn till, och där satt Näcken på en sten och spelade. Mosslurven smög förbi bakom "
        "honom – men en av de stulna klockorna hade fastnat i Näckens hår.\n\n"
        "Farfar brukade säga att stål i vattnet binder Näcken, men bara när fiolen tystnar. Stina lovade att blåsa "
        "bort tonerna.",
    [STR_STORY_BACKEN] =
        "Där tjärnen tog slut rann en bäck ut i skogen, och Mosslurven satte sig på ett stort näckrosblad och lät "
        "strömmen ta honom.\n\n"
        "Lasse och Stina tog var sitt blad efter, som flottar. Akta stenarna, grenarna och virvlarna – och plocka "
        "upp ljuden som flyter förbi!",
    [STR_STORY_MYREN] =
        "Bortom tjärnen tog skogen slut, och myren bredde ut sig i mörkret. Där var natten så svart att man inte "
        "såg sina egna fötter, för dimman låg tät över mossen. Vid stigens början stod en lykta och lyste.\n\n"
        "– Gå varsamt, sa pappa. Mossan gungar, och står man still för länge sjunker man. Och den som bär lyktan "
        "har ingen hand över till att slåss.\n\n"
        "Ute över vattnet dansade små ljus. De var vackra, men Stina mindes vad farmor brukade säga: följ aldrig "
        "ett irrbloss.",
    [STR_STORY_BERGET] =
        "Visselpipan låg tryggt i Stinas ficka, bredvid hennes egen sälgpipa, men spåren efter Mosslurven ledde "
        "vidare, upp mot berget. Där hade vittrorna som sprungit omkring hela natten sina gångar, och längst in "
        "bodde bergtrollet. Någon hade gömt kyrkklockan där.\n\n"
        "– Prata tyst i grottorna, sa pappa. Vittrorna tål inte oväsen, och taket är gammalt.\n\n"
        "Stigen var full av stenar. Pappa spottade i nävarna och lyfte den första.",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Sju sorters blommor låg i Stinas bukett, och då hände något. Midsommarstången på gården började snurra av "
        "sig själv, och kransarna på armarna svängde runt som en karusell. I gräset under lyste midsommarsmultron, "
        "fler än någon kunde räkna.\n\n"
        "– Bara en liten stund, sa pappa. Mosslurven springer inte långt på en minut.\n\n"
        "Men Tomtens katt satt redan och väntade, och den tycker också om smultron.",
    [STR_STORY_BONUS_TJARNEN] =
        "Tjärnen låg blank, och mitt i den dansade näckrosbladen, upp och ner, dubbelt så fort som förut. På varje "
        "blad låg ett smultron.\n\n"
        "– De dansar för oss, sa Stina. Kom!",
    [STR_STORY_BONUS_MYREN] =
        "I mörkret på myren tändes irrblossen, ett efter ett, och där de svävade låg smultron.\n\n"
        "– Inte alla, sa pappa. Några av dem vill bara locka ut oss i gölen.\n\n"
        "Stina höll sin lykta högt.",
    [STR_STORY_BONUS_KULLEN] =
        "På kullen låg allt Mosslurven hade tagit, i hyllor och högar. Mellan kittlarna och spinnrockarna växte "
        "smultron.\n\n"
        "– Försiktigt, viskade Stina. Vittrorna vaktar.",
    [STR_STORY_BATEN] =
        "Där bäcken rann ut i tjärnen låg en gammal roddbåt förtöjd vid en al. Långt ute på det svarta vattnet gled "
        "Mosslurven fram på sitt blad, mot den plats där fiolen spelade.\n\n"
        "– Du tar den högra åran, sa pappa. Jag tar den vänstra.\n\n"
        "– Och om bara en av oss ror? frågade Stina.\n\n"
        "– Då åker vi runt i ring, sa pappa. Så vi får ro i takt.",
    [STR_STORY_GANGARNA] =
        "Inne i berget delade sig gången i två, en uppe på en hylla och en nere vid golvet. Mellan dem var berget "
        "tjockt, och varje gång stängdes av luckor.\n\n"
        "– En plåt där uppe öppnar en lucka här nere, sa pappa och pekade.\n\n"
        "– Då tar jag den övre, sa Stina. Och vi öppnar för varandra.",
    [STR_STORY_SECRET6] =
        "Nu sitter han på kullen med säcken full av ljud, och speldosan i knät.\n\n"
        "Han tror att den som har alla ljud aldrig blir ensam.\n\n"
        "Men någonstans i skogen är det två som springer efter honom. En pappa och hans minsta flicka, som inte har "
        "gett upp. Kanske är det just det han har väntat på.",
    [STR_STORY_NET] =
        "Dimman drog in från skogen, tjock som ull, och en stund kunde de inte se varandra.\n\n"
        "– Pappa? ropade Stina.\n\n"
        "– Stina? ropade pappa.\n\n"
        "När dimman lättade stod de sida vid sida igen. Men den ena gick lite stelt, som i sömnen, och talgoxen "
        "tittade undrande på dem.\n\n"
        "– Vi fortsätter ändå, sa de. Mosslurven får inte komma undan.\n\n"
        "(Den andra spelaren försvann från nätet. Datorn spelar nu den figuren, och ingenting sparas.)",
    [STR_STORY_RING] =
        "Mitt ute på myren dansade lyktgubbarna i ring. De var fem, små och krokiga, och var och en bar sitt eget "
        "ljus – det var de som var irrblossen. Ur ett av ljusen hördes en visselpipa, den som Mosslurven hade tagit "
        "från vallflickan.\n\n"
        "– Håll ögonen på det som visslar, viskade Stina. De byter plats när de dansar.\n\n"
        "– Och i lyktans sken syns det vilka som ljuger, sa pappa.",
    [STR_STORY_KARRAN] =
        "Mosslurven sprang nerför backen mot ängen, fortare än någon kunde springa. Vid ladan stod Tomtens "
        "skottkärra.\n\n"
        "– Hoppa i, sa pappa, så kör jag!\n\n"
        "Stina satte sig i kärran, och så bar det av nerför backen, förbi gärdesgårdarna och hönsen och tvätten som "
        "hängde på tork.",
    [STR_STORY_HASTEN] =
        "Ute på myren stod en vit häst och betade, blek som dimman. Mosslurven var redan långt borta bland "
        "tuvorna.\n\n"
        "– Den springer fortare än vi, sa Stina. Men den vill ner i vattnet.\n\n"
        "– Då hoppar vi av innan, sa pappa.\n\n"
        "Och så satt de upp, båda två, och hästen for i väg över myren.",
    [STR_STORY_FROET] =
        "Mosslurven klättrade upp i den högsta granen och hoppade, och ett maskrosfrö stort som ett paraply bar honom "
        "bort över skogen.\n\n"
        "– Där står fler, sa Stina och pekade.\n\n"
        "De tog var sitt frö och sprang. Vinden lyfte dem över trädtopparna, högt över mossan, där kråkorna flög och "
        "någon sjöng långt borta.",
    [STR_STORY_SOLUPPGANG] =
        "Högst upp på kullen tog stigen slut. Där låg Mosslurvens bo, av allt han hade tagit: kittlar och klockor, "
        "pallar och spinnrockar, och mitt i alltihop speldosan.\n\n"
        "– Nu kan han inte springa längre, viskade Stina.\n\n"
        "Talgoxen satt på en av högarna och pep. Den visste var han var.",
    [STR_STORY_GRYNING] =
        "Högst upp på kullen glimmade något, och där sprang Mosslurven med speldosan under armen. Bakom Lasse och "
        "Stina steg solen upp över skogen.\n\n"
        "– Nu kan han inte gömma sig längre, sa pappa. Solen hinner ifatt honom.\n\n"
        "Men solen hann ifatt dem också. Den som blev efter fick gryningsljuset i ryggen, och det knuffade på.",
    [STR_STORY_KULLEN] =
        "Bakom berget sluttade marken ner mot en mossig kulle, och himlen bakom den hade börjat ljusna. Överallt låg "
        "saker som Mosslurven hade burit hem: klockor och bjällror, kittlar, en spinnrock och gamla stolar i "
        "högar.\n\n"
        "– Det är så tyst, viskade Stina. Allt som brukar låta är alldeles tyst.\n\n"
        "Längs stigen stod tomma ställningar. Pappa såg på bjällran, koskällan, fiolen, visselpipan och näverluren "
        "som de hade fått tillbaka under natten.\n\n"
        "– Då får vi låta åt dem, sa han.",
    [STR_STORY_GRUVAN] =
        "Bakom porten stod en gammal gruvvagn på rälsen, och långt nere i gången hördes ett gnissel: Mosslurven hade "
        "tagit en egen vagn.\n\n"
        "– Hoppa i, sa pappa. Du lägger om växlarna, Stina, och jag duckar för bjälkarna.\n\n"
        "Vittrornas gångar grenade sig åt alla håll, och på sidospåren glimmade något som klang.",
};

/* ---- Majken + Stina: no Pappa. Majken carries Stina on her back, lifts and has the sling;
        nobody has the key, the watch or the belly flop ---- */
const char *const STRINGS_SV_MAJKEN_STINA[STR_COUNT] = {
    [STR_KEYS_LASSE] = "Majken: attack slangbella, ner i spring glid, ner+attack maskros, ner vid en sten lyfter den, attack med Stina på ryggen kastar henne.",
    [STR_KEYS_MAJKEN] = "Stina: attack blåser en ljudvåg i sälgpipan, ner+attack en lång ton, ner kryper. Hoppa ner på Majken: upp på ryggen, hoppa högt, ner av.",
    [STR_MENU_NET_HELP] =
        "Var och en spelar på sin egen dator. Den som bjuder in väljer vilka två, och spelar Majken, eller Stina om det är "
        "valt under Inställningar. Spelare och rum får påhittade namn.",

    [STR_TOMTE_0] = "Tomten: Mosstussarna är hans spår. Följ dem! Majken går med {L0} {L1} och Stina med {M0} {M1}.",
    [STR_TOMTE_1] = "Tomten: Upp på hässjan! Majken hoppar med {L2} och Stina med {M2}.",
    [STR_TOMTE_3] = "Tomten: En vittra! Majken skjuter kottar med {L4}, och Stina blåser en ljudvåg i sälgpipan med {M4}.",
    [STR_TOMTE_4] = "Tomten: Stina, hoppa ner på Majkens rygg! Därifrån når du högt med {M2}, och Majkens {L4} kastar upp dig.",
    [STR_TOMTE_5] = "Tomten: Majken, spring och tryck {L3}. En glidtackling går under det som är lågt.",
    [STR_TOMTE_6] = "Tomten: Majken blåser maskrosfrön som söver med {L3} och {L4}. Stina blåser en lång ton med {M3} och {M4}, och fåglarna flyger i väg.",
    [STR_TOMTE_8] = "Tomten: Där är han! Utan pappas fickur står han aldrig still, så håll er tätt efter honom – natten rusar.",
    [STR_TOMTE_11] = "Tomten: Ta lyktan, den som bär den har en hand fri. Irrblossen söver Majken med maskrosfrön, {L3} med {L4}, och Stina med sin långa ton, {M3} med {M4}.",
    [STR_TOMTE_12] = "Tomten: Majken lyfter stenar med {L3}. Sitter en fast slår hennes glidtackling loss den.",

    [STR_STONE_LIFTED] = "Majken lyfter stenen!",
    [STR_STONE_TIP] = "Majken lyfter en sten med ner, kastar den med attack och ställer ner den med ner igen. Ställ den som ett trappsteg, eller på den platta hällen vid grinden.",
    [STR_STONE_TOWER] = "Majken lyfter stenen – med Stina på!",
    [STR_TOWER_TIP] = "Hällen på hyllan öppnar rötterna. Stina på en sten – och Majken lyfter stenen!",
    [STR_STONE_STUCK] = "Den sitter fast i berget – en glidtackling kanske?",
    [STR_TROLL_TIP] = "Majken bär klockan nära trollet. När det vrålar: ring på den med en kotte eller en ljudvåg!",
    [STR_BELL_LIFTED] = "Majken lyfter kyrkklockan. Den är tung!",
    [STR_CART_BEAM] = "Aj! Majken slog huvudet i bjälken.",
    [STR_DROP_SHOT] = "Prickad i tid!",
    [STR_BARROW_LINE] = "Stina fick en skjorta i ansiktet!",
    [STR_CRACK_TIP] = "Majken och Stina kryper genom springan med ↓.",
    [STR_FENCE_TIP] = "Gärdesgården är tät. Stina kryper under med ↓, och Majken springer och glidtacklar under!",
    [STR_VATTE_TIP] = "Vätten rullade ihop sig till sten! Backa undan, och träffa den på avstånd när den rullar upp sig.",
    [STR_BUSH_TIP] = "Busken är för tät att tränga sig igenom. Kryp under den, eller hoppa över.",
    [STR_HOLE_TIP] = "Grävlingen gräver hål i vägen! Hoppa över dem.",
    [STR_TRIP_TIP] = "En snubbeltråd! Hoppa över dem, eller skjut av dem med slangbellan eller sälgpipan.",
    [STR_NACK_TIP] = "Åk ut på bladet när fiolen tystnar, och träffa Näcken med kottar eller ljudvågor.",
    [STR_CHASE_TIP] = "Han springer mot skogen! Träffa honom med kottarna eller ljudvågorna.",
    [STR_DAWN_CHASE_TIP] = "Han springer mot toppen! Häng med solen och träffa honom med kottarna eller ljudvågorna.",
    [STR_RADE_TIP] = "Skogsrået lockar! Spring fram och ta den andra i handen, eller träffa henne med kottarna eller ljudvågorna.",

    [STR_HOWTO_0] =
        "Mosslurven har stulit farmors speldosa och midsommarnattens ljud. Majken och lillasyster Stina följer hans spår av "
        "mossa genom natten, region för region. I slutet av varje bana är ni honom nära, men han slinker undan till nästa.\n\n"
        "Fickuret högst upp i mitten visar hur långt natten har kommit. Varje del av resan har sin egen bit av natten. "
        "Hinner ni inte igenom den kallnar spåret, och ni börjar om där den delen började. Spelet sparas mellan banorna.\n\n"
        "Är du ensam väljer du under Inställningar om du är Majken eller Stina. Datorn spelar den andra: den följer dig, "
        "väntar in dig och hjälper till där det behövs två.",
    [STR_HOWTO_2_TITLE] = "Majken",
    [STR_HOWTO_2] =
        "{L0} och {L1} går och springer, och {L2} hoppar.\n\n"
        "{L4} skjuter kottar med slangbellan. Kottarna skjuter också ner det som flyger mot er.\n"
        "{L3} när hon springer är en glidtackling under det som är lågt. Den slår också loss en sten som sitter fast.\n"
        "{L3} med {L4} blåser maskrosfrön som söver väsen.\n"
        "{L3} bredvid en sten lyfter den, {L4} kastar den och {L3} ställer ner den.\n\n"
        "Utan pappa är det Majken som bär: Stina sitter på hennes rygg, och {L4} kastar upp henne.",
    [STR_HOWTO_3_TITLE] = "Stina",
    [STR_HOWTO_3] =
        "{M0} och {M1} går och springer, och {M2} hoppar. Hon är liten och lätt: gungflyet bär henne, men en träff "
        "knuffar henne långt.\n\n"
        "{M4} blåser en ljudvåg i sälgpipan. Den fäller det första väsen den möter en kort stund och tar ner det som "
        "flyger mot er.\n"
        "{M3} med {M4} blåser en lång ton: fåglarna flyger i väg och irrblossen somnar.\n"
        "{M3} vid en springa eller en gärdesgård kryper hon under.\n"
        "Lyktan hon bär viker undan dimman runt henne.\n\n"
        "Hoppa ner på Majkens rygg. Därifrån hoppar hon högt med {M2}, och {M3} tar henne ner.\n"
        "Hon knuffar en sten genom att gå mot den. Står hon på en sten när Majken lyfter den, bär Majken henne.",

    [STR_STORY_INTRO] =
        "Medan familjen dansade kring stången smög någon ut genom huset. Det var Mosslurven, "
        "det ensamma skogsväsendet, och under armen bar han farmors speldosa.\n\n"
        "Han hade tagit fler ljud den natten: klockor, en koskälla och en visselpipa – allt som "
        "lät och klingade. Pappa var kvar vid dansen, så systrarna gick själva: Majken tog sin slangbella, och "
        "lillasyster Stina tog sin sälgpipa och sin lykta. Spåret av mossa ledde ut i natten. Före soluppgången "
        "måste dosan vara hemma – annars blir den kvar under hans kulle för alltid.",
    [STR_STORY_DAWN] =
        "Medan de dröjde torkade mossan, och spåret efter Mosslurven bleknade bort. Men sagor kan läsas om: Majken och "
        "Stina börjar om där den här delen av natten började, och natten är lika ung som då.",
    [STR_STORY_END] =
        "Så kom speldosan hem till slut. Mosslurven hade inte varit elak, bara ensam, och tystnaden i skogen "
        "hade varit för stor för honom.\n\n"
        "Den kvällen dansade han runt midsommarstången med Majken och Stina, och med pappa, som aldrig hade sett "
        "dem så stolta. Alla ljuden han hade tagit spelade med.",
    [STR_STORY_NACKEN] =
        "Bäcken rann ut i en tjärn till, och där satt Näcken på en sten och spelade. Mosslurven smög förbi bakom "
        "honom – men en av de stulna klockorna hade fastnat i Näckens hår.\n\n"
        "Farfar brukade säga att stål i vattnet binder Näcken, men stålnyckeln var hemma hos pappa.\n\n"
        "– Då får kottar och toner duga, sa Majken. Men bara när fiolen tystnar.",
    [STR_STORY_BACKEN] =
        "Där tjärnen tog slut rann en bäck ut i skogen, och Mosslurven satte sig på ett stort näckrosblad och lät "
        "strömmen ta honom.\n\n"
        "Majken och Stina tog var sitt blad efter, som flottar. Akta stenarna, grenarna och virvlarna – och plocka "
        "upp ljuden som flyter förbi!",
    [STR_STORY_MYREN] =
        "Bortom tjärnen tog skogen slut, och myren bredde ut sig i mörkret. Där var natten så svart att man inte "
        "såg sina egna fötter, för dimman låg tät över mossen. Vid stigens början stod en lykta och lyste.\n\n"
        "– Gå varsamt, sa Majken, som pappa brukade säga. Mossan gungar, och står man still för länge sjunker man. "
        "Och den som bär lyktan har ingen hand över till att slåss.\n\n"
        "Ute över vattnet dansade små ljus. De var vackra, men Stina mindes vad farmor brukade säga: följ aldrig "
        "ett irrbloss.",
    [STR_STORY_BERGET] =
        "Visselpipan låg tryggt i Stinas ficka, bredvid hennes egen sälgpipa, men spåren efter Mosslurven ledde "
        "vidare, upp mot berget. Där hade vittrorna som sprungit omkring hela natten sina gångar, och längst in "
        "bodde bergtrollet. Någon hade gömt kyrkklockan där.\n\n"
        "– Prata tyst i grottorna, sa Majken. Vittrorna tål inte oväsen, och taket är gammalt.\n\n"
        "Stigen var full av stenar. Majken spottade i nävarna, precis som pappa, och lyfte den första.",
    [STR_STORY_RADET] =
        "I en glänta stod hon: en vacker kvinna med långt hår, som log och sjöng. Bakom henne hängde en koskälla i en "
        "gren – en som Mosslurven hade stulit och lämnat hos henne.\n\n"
        "– Den som hon tittar på får hålla hennes blick, sa Majken, medan den andra smyger runt. Ett skogsrå är "
        "vackert bara framifrån. Ryggen är ihålig som en murken stubbe, och den vill hon aldrig visa. En träff i "
        "ryggen, så flyr hon.",
    [STR_STORY_TROLLET] =
        "Djupt inne under berget stod en port av sten, och framför den stod ett troll. Det var större än ladan hemma, "
        "med mossa i håret och en näsa som en rotknöl. Bakom porten väntade gruvvagnen, och någonstans där inne "
        "sprang Mosslurven.\n\n"
        "– Troll tål inte klockklang, viskade Majken. Det säger pappa, och det vet varenda kyrkbacke.\n\n"
        "Och kyrkklockan som Mosslurven hade tappat låg kvar på stigen bakom dem.",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Sju sorters blommor låg i Stinas bukett, och då hände något. Midsommarstången på gården började snurra av "
        "sig själv, och kransarna på armarna svängde runt som en karusell. I gräset under lyste midsommarsmultron, "
        "fler än någon kunde räkna.\n\n"
        "– Bara en liten stund, sa Majken. Mosslurven springer inte långt på en minut.\n\n"
        "Men Tomtens katt satt redan och väntade, och den tycker också om smultron.",
    [STR_STORY_BONUS_SKOGEN] =
        "Ute bland granarna stod maskrosfröna så tätt att det såg ut som snö. Vinden tog i, och fröna lyfte mot "
        "trädtopparna, där smultronen lyste som små lyktor.\n\n"
        "– Bara en minut, sa Majken. Sedan springer vi efter Mosslurven igen.",
    [STR_STORY_BONUS_TJARNEN] =
        "Tjärnen låg blank, och mitt i den dansade näckrosbladen, upp och ner, dubbelt så fort som förut. På varje "
        "blad låg ett smultron.\n\n"
        "– De dansar för oss, sa Stina. Kom!",
    [STR_STORY_BONUS_MYREN] =
        "I mörkret på myren tändes irrblossen, ett efter ett, och där de svävade låg smultron.\n\n"
        "– Inte alla, sa Majken. Några av dem vill bara locka ut oss i gölen.\n\n"
        "Stina höll sin lykta högt.",
    [STR_STORY_BONUS_BERGET] =
        "Under berget låg stenarna i högar, och uppe på klipporna växte smultron i varje skreva.\n\n"
        "– Jag bygger en trappa, sa Majken och lyfte den första stenen. Du plockar.\n\n"
        "Men taket över dem knakade när hon tappade den.",
    [STR_STORY_BONUS_KULLEN] =
        "På kullen låg allt Mosslurven hade tagit, i hyllor och högar. Mellan kittlarna och spinnrockarna växte "
        "smultron.\n\n"
        "– Försiktigt, viskade Stina. Vittrorna vaktar.",
    [STR_STORY_BATEN] =
        "Där bäcken rann ut i tjärnen låg en gammal roddbåt förtöjd vid en al. Långt ute på det svarta vattnet gled "
        "Mosslurven fram på sitt blad, mot den plats där fiolen spelade.\n\n"
        "– Du tar den högra åran, sa Majken. Jag tar den vänstra.\n\n"
        "– Och om bara en av oss ror? frågade Stina.\n\n"
        "– Då åker vi runt i ring, sa Majken. Så vi får ro i takt.",
    [STR_STORY_GANGARNA] =
        "Inne i berget delade sig gången i två, en uppe på en hylla och en nere vid golvet. Mellan dem var berget "
        "tjockt, och varje gång stängdes av luckor.\n\n"
        "– En plåt där uppe öppnar en lucka här nere, sa Majken och pekade.\n\n"
        "– Då tar jag den övre, sa Stina. Och vi öppnar för varandra.",
    [STR_STORY_SECRET6] =
        "Nu sitter han på kullen med säcken full av ljud, och speldosan i knät.\n\n"
        "Han tror att den som har alla ljud aldrig blir ensam.\n\n"
        "Men någonstans i skogen är det två som springer efter honom. Två systrar, som inte har gett upp. Kanske är "
        "det just det han har väntat på.",
    [STR_STORY_NET] =
        "Dimman drog in från skogen, tjock som ull, och en stund kunde de inte se varandra.\n\n"
        "– Majken? ropade Stina.\n\n"
        "– Stina? ropade Majken.\n\n"
        "När dimman lättade stod de sida vid sida igen. Men den ena gick lite stelt, som i sömnen, och talgoxen "
        "tittade undrande på dem.\n\n"
        "– Vi fortsätter ändå, sa de. Mosslurven får inte komma undan.\n\n"
        "(Den andra spelaren försvann från nätet. Datorn spelar nu den figuren, och ingenting sparas.)",
    [STR_STORY_RING] =
        "Mitt ute på myren dansade lyktgubbarna i ring. De var fem, små och krokiga, och var och en bar sitt eget "
        "ljus – det var de som var irrblossen. Ur ett av ljusen hördes en visselpipa, den som Mosslurven hade tagit "
        "från vallflickan.\n\n"
        "– Håll ögonen på det som visslar, viskade Stina. De byter plats när de dansar.\n\n"
        "– Och i lyktans sken syns det vilka som ljuger, sa Majken.",
    [STR_STORY_KARRAN] =
        "Mosslurven sprang nerför backen mot ängen, fortare än någon kunde springa. Vid ladan stod Tomtens "
        "skottkärra.\n\n"
        "– Hoppa i, sa Majken, så kör jag!\n\n"
        "Stina satte sig i kärran, och så bar det av nerför backen, förbi gärdesgårdarna och hönsen och tvätten som "
        "hängde på tork.",
    [STR_STORY_HASTEN] =
        "Ute på myren stod en vit häst och betade, blek som dimman. Mosslurven var redan långt borta bland "
        "tuvorna.\n\n"
        "– Den springer fortare än vi, sa Stina. Men den vill ner i vattnet.\n\n"
        "– Då hoppar vi av innan, sa Majken.\n\n"
        "Och så satt de upp, båda två, och hästen for i väg över myren.",
    [STR_STORY_FROET] =
        "Mosslurven klättrade upp i den högsta granen och hoppade, och ett maskrosfrö stort som ett paraply bar honom "
        "bort över skogen.\n\n"
        "– Där står fler, sa Stina och pekade.\n\n"
        "De tog var sitt frö och sprang. Vinden lyfte dem över trädtopparna, högt över mossan, där kråkorna flög och "
        "någon sjöng långt borta.",
    [STR_STORY_SOLUPPGANG] =
        "Högst upp på kullen tog stigen slut. Där låg Mosslurvens bo, av allt han hade tagit: kittlar och klockor, "
        "pallar och spinnrockar, och mitt i alltihop speldosan.\n\n"
        "– Nu kan han inte springa längre, viskade Stina.\n\n"
        "Talgoxen satt på en av högarna och pep. Den visste var han var.",
    [STR_STORY_GRYNING] =
        "Högst upp på kullen glimmade något, och där sprang Mosslurven med speldosan under armen. Bakom Majken och "
        "Stina steg solen upp över skogen.\n\n"
        "– Nu kan han inte gömma sig längre, sa Majken. Solen hinner ifatt honom.\n\n"
        "Men solen hann ifatt dem också. Den som blev efter fick gryningsljuset i ryggen, och det knuffade på.",
    [STR_STORY_KULLEN] =
        "Bakom berget sluttade marken ner mot en mossig kulle, och himlen bakom den hade börjat ljusna. Överallt låg "
        "saker som Mosslurven hade burit hem: klockor och bjällror, kittlar, en spinnrock och gamla stolar i "
        "högar.\n\n"
        "– Det är så tyst, viskade Stina. Allt som brukar låta är alldeles tyst.\n\n"
        "Längs stigen stod tomma ställningar. Majken såg på bjällran, koskällan, fiolen, visselpipan och näverluren "
        "som de hade fått tillbaka under natten.\n\n"
        "– Då får vi låta åt dem, sa hon.",
    [STR_STORY_GRUVAN] =
        "Bakom porten stod en gammal gruvvagn på rälsen, och långt nere i gången hördes ett gnissel: Mosslurven hade "
        "tagit en egen vagn.\n\n"
        "– Hoppa i, sa Majken. Du lägger om växlarna, Stina, och jag duckar för bjälkarna.\n\n"
        "Vittrornas gångar grenade sig åt alla håll, och på sidospåren glimmade något som klang.",
};

/* ---- the Christmas night's, for the same two pairs ---- */
const char *const STRINGS_SV_JUL_LASSE_STINA[STR_COUNT] = {
    [STR_TOMTE_0] = "Jultomten: Mossan i snön är hans spår, följ den dit tjuven går! Pappa går med {L0} {L1} och Stina med {M0} {M1}.",
    [STR_TOMTE_1] = "Jultomten: Upp på hässjan, hopp och hej! Pappa hoppar med {L2} och Stina med {M2}.",
    [STR_TOMTE_3] = "Jultomten: En vittra i snön! Pappa slår med stålnyckeln, {L4}, och Stina klingar sin bjällra med {M4}.",
    [STR_TOMTE_4] = "Jultomten: Stina, upp på pappas axlar, hopp! Därifrån når du högt med {M2}, och pappas {L4} kastar dig mot topp.",
    [STR_TOMTE_6] = "Jultomten: Stina kryper under det som är lågt med {M3}, och {M3} med {M4} ger en lång ton som skrämmer fåglarna i sekunder.",
    [STR_TOMTE_11] = "Jultomten: Ta lyktan, den som bär den har en hand fri. Lussegubbarnas ljus somnar av Stinas långa ton, {M3} med {M4}.",
    [STR_RADE_TIP] = "Tomtenissan lockar! Spring fram och ta den andra i handen, eller träffa henne med nyckeln eller ljudvågorna.",
    [STR_HOWTO_0] =
        "Mosslurven har stulit farmors speldosa och julnattens ljud. Pappa Lasse och lillasyster Stina följer hans spår av "
        "mossa i snön, region för region. I slutet av varje bana är ni honom nära, men han slinker undan till nästa.\n\n"
        "Fickuret högst upp i mitten visar hur långt natten har kommit. Varje del av resan har sin egen bit av natten. "
        "Hinner ni inte igenom den kallnar spåret, och ni börjar om där den delen började. Spelet sparas mellan banorna.\n\n"
        "Är du ensam väljer du under Inställningar om du är Lasse eller Stina. Datorn spelar den andra: den följer dig, "
        "väntar in dig och hjälper till där det behövs två.",
    [STR_STORY_INTRO] =
        "Medan familjen dansade kring granen smög någon ut genom huset. Det var Mosslurven, det ensamma skogsväsendet, "
        "och under armen bar han farmors speldosa.\n\n"
        "Han hade tagit fler ljud den natten: klockor, bjällrorna från släden och en visselpipa – allt som lät och "
        "klingade. Majken hade somnat i soffan, så Pappa Lasse tog farfars stålnyckel och fickur, och lillasyster "
        "Stina tog sin Luciakrona och sin bjällra. Spåret av mossa ledde ut i snön. Före julottan måste dosan vara "
        "hemma – annars blir den kvar under hans kulle för alltid.",
    [STR_STORY_END] =
        "Så kom speldosan hem till slut. Mosslurven hade inte varit elak, bara ensam, och tystnaden i den snöiga "
        "skogen hade varit för stor för honom.\n\n"
        "Den julaftonen satt han vid julbordet med Lasse och Stina – och Majken, som hade vaknat i soffan – och alla "
        "ljuden han hade tagit spelade med när de dansade kring granen.",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Sju sorters julblommor låg i Stinas bukett, och då hände något. Julgranen på gården började snurra av sig "
        "själv, och girlangerna svängde runt som en karusell. I snön under lyste lussekatter, fler än någon kunde "
        "räkna.\n\n"
        "– Bara en liten stund, sa pappa. Mosslurven springer inte långt på en minut.\n\n"
        "Men Tomtens katt satt redan och väntade, och den tycker också om lussekatter.",
    [STR_STORY_BONUS_TJARNEN] =
        "Tjärnen låg blank under isen, men mitt i den dansade näckrosbladen, upp och ner, dubbelt så fort som förut. "
        "På varje blad låg en lussekatt.\n\n"
        "– De dansar för oss, sa Stina. Kom!",
    [STR_STORY_BONUS_MYREN] =
        "I mörkret på myren tändes ljusen, ett efter ett, och där de svävade låg lussekatter.\n\n"
        "– Inte alla, sa pappa. Några av dem vill bara locka ut oss på den tunna isen.\n\n"
        "Stina höll sitt ljus högt.",
    [STR_STORY_BONUS_KULLEN] =
        "På kullen låg allt Mosslurven hade tagit, i hyllor och högar. Mellan kittlarna och spinnrockarna låg "
        "lussekatter.\n\n"
        "– Försiktigt, viskade Stina. Vittrorna vaktar.",
    [STR_STORY_RING] =
        "Mitt ute på myren dansade lussegubbarna i ring. De var fem, små och krokiga, och var och en bar en krona av "
        "ljus – det var de som var irrblossen. Ur ett av ljusen hördes en visselpipa, den som Mosslurven hade tagit "
        "från vallflickan.\n\n"
        "– Håll ögonen på det som visslar, viskade Stina. De byter plats när de dansar.\n\n"
        "– Och i lyktans sken syns det vilka som ljuger, sa pappa.",
    [STR_STORY_KULLEN] =
        "Bakom berget sluttade marken ner mot en snöig kulle, och himlen bakom den hade börjat ljusna. Överallt låg "
        "saker som Mosslurven hade burit hem: klockor och bjällror, kittlar, en spinnrock och gamla stolar i "
        "högar.\n\n"
        "– Det är så tyst, viskade Stina. Allt som brukar låta är alldeles tyst.\n\n"
        "Längs stigen stod tomma ställningar. Pappa såg på bjällran, slädbjällrorna, fiolen, visselpipan och "
        "näverluren som de hade fått tillbaka under natten.\n\n"
        "– Då får vi låta åt dem, sa han.",
    [STR_STORY_GRYNING] =
        "Högst upp på kullen glimmade något, och där sprang Mosslurven med speldosan under armen. Bakom Lasse och "
        "Stina steg julmorgonens sol upp över den snöiga skogen.\n\n"
        "– Nu kan han inte gömma sig längre, sa pappa. Solen hinner ifatt honom.\n\n"
        "Men solen hann ifatt dem också. Den som blev efter fick gryningsljuset i ryggen, och det knuffade på.",
};

const char *const STRINGS_SV_JUL_MAJKEN_STINA[STR_COUNT] = {
    [STR_TOMTE_0] = "Jultomten: Mossan i snön är hans spår, följ den dit tjuven går! Majken går med {L0} {L1} och Stina med {M0} {M1}.",
    [STR_TOMTE_1] = "Jultomten: Upp på hässjan, hopp och hej! Majken hoppar med {L2} och Stina med {M2}.",
    [STR_TOMTE_3] = "Jultomten: En vittra i snön! Majken skjuter kottar med {L4}, och Stina klingar sin bjällra med {M4}.",
    [STR_TOMTE_4] = "Jultomten: Stina, upp på Majkens rygg, hopp! Därifrån når du högt med {M2}, och Majkens {L4} kastar dig mot topp.",
    [STR_TOMTE_5] = "Jultomten: Majken, spring och tryck {L3} – en glidtackling i snön går under det som är lågt.",
    [STR_TOMTE_6] = "Jultomten: Majken blåser frön som söver med {L3} och {L4}, och Stina ger en lång ton med {M3} och {M4} – då flyger fåglarna i sekunder.",
    [STR_TOMTE_8] = "Jultomten: Där är han! Utan pappas fickur står han aldrig still, så håll er tätt efter – natten rusar, så gå!",
    [STR_TOMTE_11] = "Jultomten: Ta lyktan, den som bär den har en hand fri. Lussegubbarnas ljus somnar av Majkens frön, {L3} med {L4}, och Stinas långa ton, {M3} med {M4}.",
    [STR_TOMTE_12] = "Jultomten: Majken lyfter stenar med {L3}. Sitter en fast slår hennes glidtackling loss den!",
    [STR_RADE_TIP] = "Tomtenissan lockar! Spring fram och ta den andra i handen, eller träffa henne med kottarna eller ljudvågorna.",
    [STR_HOWTO_0] =
        "Mosslurven har stulit farmors speldosa och julnattens ljud. Majken och lillasyster Stina följer hans spår av "
        "mossa i snön, region för region. I slutet av varje bana är ni honom nära, men han slinker undan till nästa.\n\n"
        "Fickuret högst upp i mitten visar hur långt natten har kommit. Varje del av resan har sin egen bit av natten. "
        "Hinner ni inte igenom den kallnar spåret, och ni börjar om där den delen började. Spelet sparas mellan banorna.\n\n"
        "Är du ensam väljer du under Inställningar om du är Majken eller Stina. Datorn spelar den andra: den följer dig, "
        "väntar in dig och hjälper till där det behövs två.",
    [STR_STORY_INTRO] =
        "Medan familjen dansade kring granen smög någon ut genom huset. Det var Mosslurven, det ensamma skogsväsendet, "
        "och under armen bar han farmors speldosa.\n\n"
        "Han hade tagit fler ljud den natten: klockor, bjällrorna från släden och en visselpipa – allt som lät och "
        "klingade. Pappa var kvar vid granen, så systrarna gick själva: Majken tog sin slangbella, och lillasyster "
        "Stina tog sin Luciakrona och sin bjällra. Spåret av mossa ledde ut i snön. Före julottan måste dosan vara "
        "hemma – annars blir den kvar under hans kulle för alltid.",
    [STR_STORY_END] =
        "Så kom speldosan hem till slut. Mosslurven hade inte varit elak, bara ensam, och tystnaden i den snöiga "
        "skogen hade varit för stor för honom.\n\n"
        "Den julaftonen satt han vid julbordet med Majken och Stina, och med pappa, som aldrig hade sett dem så "
        "stolta. Alla ljuden han hade tagit spelade med när de dansade kring granen.",
    [STR_STORY_RADET] =
        "I en glänta stod hon: en tomtenissa i röd luva och långt hår, som log och sjöng. Bakom henne hängde "
        "bjällrorna från släden i en gren – de som Mosslurven hade stulit och lämnat hos henne.\n\n"
        "– Den som hon tittar på får hålla hennes blick, sa Majken, medan den andra smyger runt. En tomtenissa är "
        "snäll bara framifrån. Ryggen är ihålig som en murken stubbe, och den vill hon aldrig visa. En träff i "
        "ryggen, så flyr hon.",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Sju sorters julblommor låg i Stinas bukett, och då hände något. Julgranen på gården började snurra av sig "
        "själv, och girlangerna svängde runt som en karusell. I snön under lyste lussekatter, fler än någon kunde "
        "räkna.\n\n"
        "– Bara en liten stund, sa Majken. Mosslurven springer inte långt på en minut.\n\n"
        "Men Tomtens katt satt redan och väntade, och den tycker också om lussekatter.",
    [STR_STORY_BONUS_SKOGEN] =
        "Ute bland granarna föll snön så tätt att det såg ut som maskrosfrön. Vinden tog i, och flingorna lyfte mot "
        "trädtopparna, där lussekatterna lyste som små lyktor.\n\n"
        "– Bara en minut, sa Majken. Sedan springer vi efter Mosslurven igen.",
    [STR_STORY_BONUS_TJARNEN] =
        "Tjärnen låg blank under isen, men mitt i den dansade näckrosbladen, upp och ner, dubbelt så fort som förut. "
        "På varje blad låg en lussekatt.\n\n"
        "– De dansar för oss, sa Stina. Kom!",
    [STR_STORY_BONUS_MYREN] =
        "I mörkret på myren tändes ljusen, ett efter ett, och där de svävade låg lussekatter.\n\n"
        "– Inte alla, sa Majken. Några av dem vill bara locka ut oss på den tunna isen.\n\n"
        "Stina höll sitt ljus högt.",
    [STR_STORY_BONUS_BERGET] =
        "Under berget låg stenarna i högar, och uppe på klipporna låg lussekatter i varje skreva.\n\n"
        "– Jag bygger en trappa, sa Majken och lyfte den första stenen. Du plockar.\n\n"
        "Men taket över dem knakade när hon tappade den.",
    [STR_STORY_BONUS_KULLEN] =
        "På kullen låg allt Mosslurven hade tagit, i hyllor och högar. Mellan kittlarna och spinnrockarna låg "
        "lussekatter.\n\n"
        "– Försiktigt, viskade Stina. Vittrorna vaktar.",
    [STR_STORY_RING] =
        "Mitt ute på myren dansade lussegubbarna i ring. De var fem, små och krokiga, och var och en bar en krona av "
        "ljus – det var de som var irrblossen. Ur ett av ljusen hördes en visselpipa, den som Mosslurven hade tagit "
        "från vallflickan.\n\n"
        "– Håll ögonen på det som visslar, viskade Stina. De byter plats när de dansar.\n\n"
        "– Och i lyktans sken syns det vilka som ljuger, sa Majken.",
    [STR_STORY_KULLEN] =
        "Bakom berget sluttade marken ner mot en snöig kulle, och himlen bakom den hade börjat ljusna. Överallt låg "
        "saker som Mosslurven hade burit hem: klockor och bjällror, kittlar, en spinnrock och gamla stolar i "
        "högar.\n\n"
        "– Det är så tyst, viskade Stina. Allt som brukar låta är alldeles tyst.\n\n"
        "Längs stigen stod tomma ställningar. Majken såg på bjällran, slädbjällrorna, fiolen, visselpipan och "
        "näverluren som de hade fått tillbaka under natten.\n\n"
        "– Då får vi låta åt dem, sa hon.",
    [STR_STORY_GRYNING] =
        "Högst upp på kullen glimmade något, och där sprang Mosslurven med speldosan under armen. Bakom Majken och "
        "Stina steg julmorgonens sol upp över den snöiga skogen.\n\n"
        "– Nu kan han inte gömma sig längre, sa Majken. Solen hinner ifatt honom.\n\n"
        "Men solen hann ifatt dem också. Den som blev efter fick gryningsljuset i ryggen, och det knuffade på.",
};
