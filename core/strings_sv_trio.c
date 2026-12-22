/* The trio's texts (docs/planer/PLAN_TRE.md, phase 7): Lasse, Majken and Stina all go out. Only
   the texts that would be wrong with three, or leave Stina out where she does something, are
   here; every other id falls back to the usual one (strings_sv.c), which names Pappa and Majken,
   who are both there. Stina, in place 2, plays with a game pad or the computer, so no text gives
   her keys. The _JUL table is the Christmas night's, for every id here that has a Christmas text
   (test_strings). The core never reads a text, so the game plays the same. */
#include "strings.h"

const char *const STRINGS_SV_TRIO[STR_COUNT] = {
    [STR_STORY_INTRO] =
        "Medan familjen dansade kring stången smög någon ut genom huset. Det var Mosslurven, "
        "det ensamma skogsväsendet, och under armen bar han farmors speldosa.\n\n"
        "Han hade tagit fler ljud den natten: klockor, en koskälla och en visselpipa – allt som "
        "lät och klingade. Pappa Lasse tog farfars stålnyckel och fickur, Majken plockade en stor maskros, "
        "och lillasyster Stina tog sin sälgpipa och sin lykta. Ingen av dem ville stanna hemma. "
        "Spåret av mossa ledde ut i natten. Före soluppgången måste dosan vara hemma – annars blir "
        "den kvar under hans kulle för alltid.",
    [STR_STORY_DAWN] =
        "Medan de dröjde torkade mossan, och spåret efter Mosslurven bleknade bort. Men sagor kan "
        "läsas om: Lasse, Majken och Stina börjar om där den här delen av natten började, och natten "
        "är lika ung som då.",
    [STR_STORY_END] =
        "Så kom speldosan hem till slut. Mosslurven hade inte varit elak, bara ensam, och tystnaden "
        "i skogen hade varit för stor för honom.\n\n"
        "Den kvällen dansade han runt midsommarstången med Lasse, Majken och Stina, och alla ljuden "
        "han hade tagit spelade med.",
    [STR_STORY_NACKEN] =
        "Bäcken rann ut i en tjärn till, och där satt Näcken på en sten och spelade. Mosslurven smög "
        "förbi bakom honom – men en av de stulna klockorna hade fastnat i Näckens hår.\n\n"
        "Farfar brukade säga att stål i vattnet binder Näcken, men bara när fiolen tystnar. Majken "
        "lovade att hålla grodorna borta, och Stina att blåsa bort tonerna.",
    [STR_STORY_BACKEN] =
        "Där tjärnen tog slut rann en bäck ut i skogen, och Mosslurven satte sig på ett stort "
        "näckrosblad och lät strömmen ta honom.\n\n"
        "Lasse, Majken och Stina tog var sitt blad efter, som flottar. Akta stenarna, grenarna och "
        "virvlarna – och plocka upp ljuden som flyter förbi!",
    [STR_STORY_BATEN] =
        "Där bäcken rann ut i tjärnen låg en gammal roddbåt förtöjd vid en al. Långt ute på det "
        "svarta vattnet gled Mosslurven fram på sitt blad, mot den plats där fiolen spelade.\n\n"
        "– Du tar den högra åran, Majken, sa pappa. Jag tar den vänstra.\n\n"
        "– Och jag då? frågade Stina.\n\n"
        "– Du sitter i aktern och håller utkik, sa pappa. Ror bara en av oss åker vi runt i ring.",
    [STR_STORY_GANGARNA] =
        "Inne i berget delade sig gången i två, en uppe på en hylla och en nere vid golvet. Mellan "
        "dem var berget tjockt, och varje gång stängdes av luckor.\n\n"
        "– En plåt där uppe öppnar en lucka här nere, sa pappa och pekade.\n\n"
        "– Då tar jag den övre, sa Majken. Och Stina följer med den som behöver henne mest.",
    [STR_STORY_KARRAN] =
        "Mosslurven sprang nerför backen mot ängen, fortare än någon kunde springa. Vid ladan stod "
        "Tomtens skottkärra.\n\n"
        "– Hoppa i, båda två, sa pappa, så kör jag!\n\n"
        "Majken och Stina satte sig i kärran, och så bar det av nerför backen, förbi gärdesgårdarna "
        "och hönsen och tvätten som hängde på tork.",
    [STR_STORY_HASTEN] =
        "Ute på myren stod en vit häst och betade, blek som dimman. Mosslurven var redan långt borta "
        "bland tuvorna.\n\n"
        "– Den springer fortare än vi, sa Majken. Men den vill ner i vattnet.\n\n"
        "– Då hoppar vi av innan, sa pappa.\n\n"
        "Och så satt de upp, alla tre, och hästen for i väg över myren.",
    [STR_STORY_FROET] =
        "Mosslurven klättrade upp i den högsta granen och hoppade, och ett maskrosfrö stort som ett "
        "paraply bar honom bort över skogen.\n\n"
        "– Där står fler, sa Majken och pekade.\n\n"
        "– Tre stycken! sa Stina.\n\n"
        "De tog var sitt frö och sprang. Vinden lyfte dem över trädtopparna, högt över mossan, där "
        "kråkorna flög och någon sjöng långt borta.",
    [STR_STORY_GRUVAN] =
        "Bakom porten stod en gammal gruvvagn på rälsen, och långt nere i gången hördes ett "
        "gnissel: Mosslurven hade tagit en egen vagn.\n\n"
        "– Hoppa i, sa pappa. Du lägger om växlarna, Majken, och Stina håller utkik. Jag duckar för "
        "bjälkarna.\n\n"
        "Vittrornas gångar grenade sig åt alla håll, och på sidospåren glimmade något som klang.",
    [STR_STORY_SOLUPPGANG] =
        "Högst upp på kullen tog stigen slut. Där låg Mosslurvens bo, av allt han hade tagit: "
        "kittlar och klockor, pallar och spinnrockar, och mitt i alltihop speldosan.\n\n"
        "– Nu kan han inte springa längre, viskade Majken.\n\n"
        "– Han har ju fem högar, viskade Stina. Vi får ta var sin ände.\n\n"
        "Talgoxen satt på en av högarna och pep. Den visste var han var.",
    [STR_STORY_GRYNING] =
        "Högst upp på kullen glimmade något, och där sprang Mosslurven med speldosan under armen. "
        "Bakom Lasse, Majken och Stina steg solen upp över skogen.\n\n"
        "– Nu kan han inte gömma sig längre, sa pappa. Solen hinner ifatt honom.\n\n"
        "Men solen hann ifatt dem också. Den som blev efter fick gryningsljuset i ryggen, och det "
        "knuffade på.",
    [STR_STORY_NET] =
        "Dimman drog in från skogen, tjock som ull, och en stund kunde de inte se varandra.\n\n"
        "– Pappa? ropade Majken.\n\n"
        "– Majken? Stina? ropade pappa.\n\n"
        "När dimman lättade stod de sida vid sida igen. Men en av dem gick lite stelt, som i sömnen, "
        "och talgoxen tittade undrande på dem.\n\n"
        "– Vi fortsätter ändå, sa de. Mosslurven får inte komma undan.\n\n"
        "(Den andra spelaren försvann från nätet. Datorn spelar nu den figuren, och ingenting sparas.)",
    [STR_STORY_SECRET6] =
        "Nu sitter han på kullen med säcken full av ljud, och speldosan i knät.\n\n"
        "Han tror att den som har alla ljud aldrig blir ensam.\n\n"
        "Men någonstans i skogen är det tre som springer efter honom. En pappa och hans två flickor, "
        "som inte har gett upp. Kanske är det just det han har väntat på.",

    [STR_CHASE_TIP] = "Han springer mot skogen! Träffa honom med nyckeln, maskrosfröna eller ljudvågorna.",
    [STR_DAWN_CHASE_TIP] = "Han springer mot toppen! Häng med solen och träffa honom med nyckeln, maskrosfröna eller ljudvågorna.",
    [STR_RADE_TIP] = "Skogsrået lockar! Spring fram och ta den som lockas i handen, eller träffa henne med nyckeln, maskrosfröna eller ljudvågorna.",
    [STR_CRACK_TIP] = "Majken kryper genom springan med {M3}, och Stina kryper efter. Pappa är för stor!",
    [STR_FENCE_TIP] = "Gärdesgården är tät. Majken glidtacklar under med {M3}, och Stina är så liten att hon kryper under!",
    [STR_BUSH_TIP] = "Lasse tränger sig genom busken. Majken och Stina kryper, eller hoppar över.",
    /* the rides: with three, the two in the cart or the barrow duck, and either may shoot */
    [STR_CART_BEAM] = "Aj! Rakt i bjälken – ducka i vagnen, båda två!",
    [STR_BARROW_LINE] = "En skjorta rakt i ansiktet – ducka i kärran, båda två!",
    [STR_DROP_SHOT] = "Prickad i tid!",
    [STR_VATTE_TIP] = "Vätten rullade ihop sig till sten! Lasse öppnar den med magplask, eller träffa den på avstånd.",
    [STR_TRIP_TIP] = "En snubbeltråd! Hoppa över dem, eller blås av dem med maskrosfrön eller sälgpipan.",
    [STR_BOTH_OUT] = "Alla tre hämtar andan … Försök igen!",
    [STR_CHECKPOINT] = "En lykta tänds. Hämtar ni alla tre andan börjar ni om här.",
    [STR_RADE_MEET_TIP] = "Bara ryggen är ihålig. En håller hennes blick, och de andra smyger bakom henne.",
    [STR_STORY_RADET] =
        "I en glänta stod hon: en vacker kvinna med långt hår, som log och sjöng. Bakom henne "
        "hängde en koskälla i en gren – en som Mosslurven hade stulit och lämnat hos henne.\n\n"
        "– Den som hon tittar på får hålla hennes blick, sa pappa, medan de andra smyger runt. "
        "Ett skogsrå är vackert bara framifrån. Ryggen är ihålig som en murken stubbe, och den "
        "vill hon aldrig visa. En träff i ryggen, så flyr hon.",
};

/* ---- the Christmas night's: Stina has her Lucia crown and jingle bell ---- */
const char *const STRINGS_SV_JUL_TRIO[STR_COUNT] = {
    [STR_STORY_INTRO] =
        "Medan familjen dansade kring granen smög någon ut genom huset. Det var Mosslurven, det "
        "ensamma skogsväsendet, och under armen bar han farmors speldosa.\n\n"
        "Han hade tagit fler ljud den natten: klockor, bjällrorna från släden och en visselpipa – "
        "allt som lät och klingade. Pappa Lasse tog farfars stålnyckel och fickur, Majken tog "
        "maskrosen hon hade torkat i somras, och lillasyster Stina tog sin Luciakrona och sin bjällra. Ingen av dem ville "
        "stanna hemma. Spåret av mossa ledde ut i snön. Före julottan måste dosan vara hemma – "
        "annars blir den kvar under hans kulle för alltid.",
    [STR_STORY_END] =
        "Så kom speldosan hem till slut. Mosslurven hade inte varit elak, bara ensam, och tystnaden "
        "i den snöiga skogen hade varit för stor för honom.\n\n"
        "Den julaftonen satt han vid julbordet med Lasse, Majken och Stina, och alla ljuden han hade "
        "tagit spelade med när de dansade kring granen.",
    [STR_STORY_GRYNING] =
        "Högst upp på kullen glimmade något, och där sprang Mosslurven med speldosan under armen. "
        "Bakom Lasse, Majken och Stina steg julmorgonens sol upp över den snöiga skogen.\n\n"
        "– Nu kan han inte gömma sig längre, sa pappa. Solen hinner ifatt honom.\n\n"
        "Men solen hann ifatt dem också. Den som blev efter fick gryningsljuset i ryggen, och det "
        "knuffade på.",
    [STR_RADE_TIP] = "Tomtenissan lockar! Spring fram och ta den som lockas i handen, eller träffa henne med nyckeln, maskrosfröna eller ljudvågorna.",
    [STR_STORY_RADET] =
        "I en glänta stod hon: en tomtenissa i röd luva och långt hår, som log och sjöng. Bakom henne "
        "hängde bjällrorna från släden i en gren – de som Mosslurven hade stulit och lämnat hos henne.\n\n"
        "– Den som hon tittar på får hålla hennes blick, sa pappa, medan de andra smyger runt. "
        "En tomtenissa är snäll bara framifrån. Ryggen är ihålig som en murken stubbe, och den "
        "vill hon aldrig visa. En träff i ryggen, så flyr hon.",
};
