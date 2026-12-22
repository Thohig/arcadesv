/* The Christmas night (docs/JUL.md): the texts that change when the midsummer night is a
   Christmas night. Only these; every other id falls back to strings_sv.c. The core never reads
   a text, so the game plays the same with or without them. */
#include "strings.h"

const char *const STRINGS_SV_JUL[STR_COUNT] = {
    [STR_TITLE] = "Julnattens tjuv",
    [STR_BOOK_INTRO] = "Det var julnatt, snön låg tjock, och Mosslurven hade stulit ljuden ur trädgården.",
    [STR_BOOK_PAIR_PRE] = "Ut i snön smög",
    [STR_BOOK_SAVED_BONUS1] = "men först plockar de lussekatter kring granen",
    [STR_BOOK_SAVED_BONUS4] = "men först plockar de lussekatter bland lussegubbarna",
    [STR_BOOK_EASY_OFF] = "modiga som snögubbar.",
    [STR_BOOK_ASK_SAVED] = "Jultomten gäspar: – Ska ni vakna där ni somnade, eller börja om?",
    [STR_BOOK_ASK_PAIR] = "Jultomten undrar: – Vilka två smyger ut i snön i natt?",
    [STR_BOOK_ASK_HOW] = "Jultomten räknar på vantarna: – Hur många är ni som ska jaga Mosslurven?",
    [STR_BOOK_ASK_ME] = "Jultomten pekar: – Och vem vill du själv vara?",
    [STR_BOOK_ASK_FRIEND] = "Jultomten kikar bakom granen: – Var gömmer sig kompisen?",
    [STR_BOOK_ASK_EASY] = "Jultomten blinkar: – Hur modiga känner ni er i natt?",
    [STR_BOOK_ASK_TURN] = "Jultomten nickar: – Då så! Vänd blad, så börjar sagan.",
    [STR_BOOK_JUL_POST] = "snön låg tjock, och Mosslurven hade stulit ljuden ur trädgården.",
    [STR_BOOK_ASK_JUL] = "Jultomten borstar snö ur skägget: – Ska det vara jul i sagan i natt, eller midsommar ändå?",
    [STR_BOOK_ASK_HELPER] = "Jultomten kliar sig i skägget: – Vill ni att talgoxen viskar ett råd när ni kör fast?",
    [STR_BERRY_SPARE] = "En lussekatt! En pepparkakshäst i reserv",
    [STR_BERRY_FULL] = "Mums! Alla pepparkakshästar är redan med.",
    [STR_BOOK_ASK_KEYS] = "Jultomten visar vantarna: – Här står vilka tangenter som gör vad. Där kan ni byta dem också.",
    [STR_TIP_NIGHT] = "Jultomten: Ser ni fickuret högst upp? Hinner ni inte fram innan natten är slut kallnar spåret i snön. Skynda er!",
    [STR_TIP_HORSE] = "Aj! Ett väsen tog en pepparkakshäst. En lussekatt ger tillbaka den.",
    [STR_TIP_FLOWER] = "En julblomma! Fem sorter i samma bana öppnar en hemlighet …",
    [STR_SPLASH_SUB] = "En saga om en julnatt, för en eller två",
    [STR_BONUS_FLOWERS] = "Fem sorters julblommor! En bonusbana väntar när banan är klar.",
    [STR_BERRY] = "En lussekatt! +1 pepparkakshäst",
    [STR_ALL_FLOWERS] = "Sju sorters julblommor! Alla pepparkakshästar tillbaka",
    [STR_FLOWER_0] = "Julros",
    [STR_FLOWER_1] = "Hyacint",
    [STR_FLOWER_2] = "Amaryllis",
    [STR_FLOWER_3] = "Julstjärna",
    [STR_FLOWER_4] = "Mistel",
    [STR_FLOWER_5] = "Lingonris",
    [STR_FLOWER_6] = "Granris",
    [STR_STORY_INTRO_TITLE] = "Julafton",
    [STR_STORY_INTRO] =
        "Medan familjen dansade kring granen smög någon ut genom huset. Det var Mosslurven, "
        "det ensamma skogsväsendet, och under armen bar han farmors speldosa.\n\n"
        "Han hade tagit fler ljud den natten: klockor, bjällrorna från släden och en visselpipa – allt "
        "som lät och klingade. Pappa Lasse tog farfars stålnyckel och fickur, och Majken tog sin slangbella. "
        "Spåret av mossa ledde ut i snön. Före julottan måste dosan vara hemma – "
        "annars blir den kvar under hans kulle för alltid.",
    [STR_STORY_END] =
        "Så kom speldosan hem till slut. Mosslurven hade inte varit elak, bara ensam, och tystnaden "
        "i den snöiga skogen hade varit för stor för honom.\n\n"
        "Den julaftonen satt han vid julbordet med Lasse och Majken, och alla ljuden han "
        "hade tagit spelade med när de dansade kring granen.",
    [STR_STORY_TRADGARDEN] =
        "Granen stod tänd i fönstret, och snön låg orörd på gården. I snön låg "
        "en tuss mossa, och en till, ända bort mot ladan. Vid grinden väntade jultomten med "
        "sin lykta och sin säck.\n\n"
        "– Han tog vägen genom trädgården, sa han. Kom, så visar jag er.",
    [STR_STORY_JAKT] =
        "Bakom ladan fick de syn på honom. Mosslurven sprang över den snöiga ängen med speldosan under "
        "armen och kastade snöbollar av mossa efter dem.\n\n"
        "I brynet väntade den mörka skogen. Hann han dit skulle han bli svår att hitta i mörkret.",
    /* Jultomten's tips, in rhyme where it goes */
    [STR_TOMTE_0] = "Jultomten: Mossan i snön är hans spår, följ den dit tjuven går! Pappa går med {L0} {L1} och Majken med {M0} {M1}.",
    [STR_TOMTE_1] = "Jultomten: Upp på hässjan, hopp och hej! Pappa hoppar med {L2} och Majken med {M2}.",
    [STR_TOMTE_2] = "Jultomten: Håll gå-tangenten kvar en stund, så springer ni som en hund.",
    [STR_TOMTE_3] = "Jultomten: En vittra i snön! Pappa slår med stålnyckeln, {L4}, och Majken skjuter kottar med {M4}.",
    [STR_TOMTE_4] = "Jultomten: Majken, upp på pappas axlar, hopp! Därifrån når du högt med {M2}, och pappas {L4} kastar dig mot topp.",
    [STR_TOMTE_5] = "Jultomten: Pappa, tryck {L3} i luften – ett magplask i snön skrämmer allt som är ont.",
    [STR_TOMTE_6] = "Jultomten: Majken springer och trycker {M3} för att glida under, och {M3} med {M4} blåser frön som söver i sekunder.",
    [STR_TOMTE_7] = "Jultomten: En lussekatt ger en pepparkakshäst. Plocka julblommorna, alla sju är bäst!",
    [STR_TOMTE_8] = "Jultomten: Där är han! Pappas fickur, {L3} med {L4}, får honom att stå. Spring fram och ta ett ljud ur säcken – men natten rusar, så gå!",
    [STR_TOMTE_9] = "Jultomten: Skylten pekar fel – stockstigarna går i ring. Följ mossan i snön, och håll ihop: Tomtenissan lockar den som går ensam.",
    [STR_TOMTE_10] = "Jultomten: Näckrosbladen går under i takt, trots isen och snön. Vänta tills de flyter upp, och hoppa sedan!",
    [STR_TOMTE_11] = "Jultomten: Ta lyktan, den som bär den har en hand fri. Lussegubbarnas ljus når bara Majkens frön, {M3} med {M4}.",
    [STR_TOMTE_12] = "Jultomten: Pappa lyfter stenar med {L3}. Sitter en fast hjälper ett magplask – men inte under grottans tak!",
    [STR_TOMTE_13] = "Jultomten: Här står ställen för ljuden ni fått tillbaka. Ställ er vid ett och tryck {L3} eller {M3}, så öppnar ljudet vägen.",
    [STR_TOMTE_14] = "Jultomten: Här delar sig gången. En går uppe på hyllan och en nere vid golvet – plåtarna på den ena öppnar luckorna på den andra.",
    [STR_TOMTE_15] = "Jultomten: Hoppa ner på väsendena uppifrån, så somnar de och ni studsar upp! Flugsvamparna kastar er högt – håll {L2} eller {M2} så kommer ni ännu högre.",
    [STR_TOMTE_16] = "Jultomten: Stöt i fågelholkarna underifrån, där har fåglarna gömt något. Och vid grytet kryper den som är liten nog ner med ↓.",
    [STR_TOMTE_17] = "Jultomten: Stockarna här åker fram och tillbaka – vänta in dem. De murkna rasar när man står på dem, så spring över fort!",
    [STR_TOMTE_18] = "Jultomten: Akta klyftorna, och hoppa över stenarna som rullar. Gungbrädan: en står på den låga änden, och den andra hoppar ner hårt på den höga!",
    [STR_RADE_TIP] = "Tomtenissan lockar! Spring fram och ta den andra i handen, eller träffa henne med nyckeln eller kottarna.",
    [STR_RADE_SKEN] = "Bara ett sken av snö! Tomtenissan skrattar.",
    [STR_RING_WRONG] = "Fel ljus! Lussegubbarna skrattar.",
    [STR_RING_GIVES] = "Lussegubbarna skingras och tappar visselpipan!",
    [STR_STORY_BONUS_TRADGARDEN_TITLE] = "Kring julgranen",
    [STR_STORY_BONUS_TRADGARDEN] =
        "Sju sorters julblommor låg i Majkens bukett, och då hände något. Julgranen på gården "
        "började snurra av sig själv, och girlangerna svängde runt som en karusell. I "
        "snön under lyste lussekatter, fler än någon kunde räkna.\n\n"
        "– Bara en liten stund, sa pappa. Mosslurven springer inte långt på en halv minut.\n\n"
        "Men Tomtens katt satt redan och väntade, och den tycker också om lussekatter.",
    [STR_STORY_BONUS_SKOGEN] =
        "Ute bland granarna föll snön så tätt att det såg ut som maskrosfrön. Vinden tog i, och flingorna lyfte mot trädtopparna, där lussekatterna lyste som små lyktor.\n\n– Bara en halv minut, sa pappa. Sedan springer vi efter Mosslurven igen.",
    [STR_STORY_BONUS_TJARNEN] =
        "Tjärnen låg blank under isen, men mitt i den dansade näckrosbladen, upp och ner, dubbelt så fort som förut. På varje blad låg en lussekatt.\n\n– De dansar för oss, sa Majken. Kom!",
    [STR_STORY_BONUS_MYREN_TITLE] = "Lussegubbarnas lussekatter",
    [STR_STORY_BONUS_MYREN] =
        "I mörkret på myren tändes ljusen, ett efter ett, och där de svävade låg lussekatter.\n\n– Inte alla, sa pappa. Några av dem vill bara locka ut oss på den tunna isen.\n\nMajken tog lyktan och höll den högt.",
    [STR_STORY_BONUS_BERGET] =
        "Under berget låg stenarna i högar, och uppe på klipporna låg lussekatter i varje skreva.\n\n– Jag bygger en trappa, sa pappa och lyfte den första stenen. Du plockar.\n\nMen taket över dem knakade när han tappade den.",
    [STR_STORY_BONUS_KULLEN] =
        "På kullen låg allt Mosslurven hade tagit, i hyllor och högar. Mellan kittlarna och spinnrockarna låg lussekatter.\n\n– Försiktigt, viskade Majken. Vittrorna vaktar.",
    [STR_BONUS_START] = "Plocka lussekatter innan timglaset runnit ut!",
    [STR_BONUS_ROUND] = "Fem lussekatter! En ny stämma i visan",
    [STR_BONUS_HORSE] = "Tio lussekatter! En pepparkakshäst i reserv",
    [STR_BONUS_LOST] = "Lussekatterna rullade iväg!",
    [STR_BONUS_RAIN] = "Lussekattsregn! Men en vittra vaknade.",
    [STR_BONUS_BEAT] = "Lussekatterna syns bara i takt med musiken.",
    [STR_BONUS_CAT] = "Tomtens katt snor lussekatterna ingen hunnit ta!",
    [STR_SPARE_HORSE] = "Reservhästen av pepparkaka kommer springande!",
    /* Skogsrået is Tomtenissan, and the lantern men carry Lucia crowns */
    [STR_RADE_HAS] = "Hon fnissar och är borta. Hon tog en pepparkakshäst!",
    [STR_RADE_TWIN] = "Två tomtenissor? Den ena är bara ett sken – den fladdrar som snö.",
    [STR_STORY_RADET_TITLE] = "Tomtenissan",
    [STR_STORY_RADET] =
        "I en glänta stod hon: en tomtenissa i röd luva och långt hår, som log och sjöng. Bakom henne "
        "hängde bjällrorna från släden i en gren – de som Mosslurven hade stulit och lämnat hos henne.\n\n"
        "– Den som hon tittar på får hålla hennes blick, sa pappa, medan den andra smyger runt. "
        "En tomtenissa är snäll bara framifrån. Ryggen är ihålig som en murken stubbe, och den "
        "vill hon aldrig visa. En träff i ryggen, så flyr hon.",
    [STR_STORY_RING_TITLE] = "Lussegubbarna",
    [STR_STORY_RING] =
        "Mitt ute på myren dansade lussegubbarna i ring. De var fem, små och krokiga, och var och "
        "en bar en krona av ljus – det var de som var irrblossen. Ur ett av ljusen hördes en "
        "visselpipa, den som Mosslurven hade tagit från vallflickan.\n\n"
        "– Håll ögonen på det som visslar, viskade Majken. De byter plats när de dansar.\n\n"
        "– Och i lyktans sken syns det vilka som ljuger, sa pappa.",
    [STR_RING_SHOW] = "Lussegubbarna dansar. Följ ljuset som visslar!",
    [STR_STORY_SECRET1] =
        "Det var länge sedan. En julnatt hade ett barn tappat en liten speldosa i snön bakom ladan, "
        "och ingen kom tillbaka för att leta.\n\n"
        "Mosslurven hittade den. Han vred på den lilla veven, och den spelade en visa så fin att han satte sig "
        "alldeles stilla i mossan.\n\n"
        "– Den här är min nu, viskade han. Ingen annan ville ha den.",
    [STR_STORY_SECRET2] =
        "Varje jul hörde Mosslurven dansen kring granen, fiolerna och skratten. Men ingen bjöd in honom.\n\n"
        "Så han satt under granarna i snön och vevade sin speldosa i stället.\n\n"
        "Visan hade blivit kortare. För varje år tappade den en ton, som en flinga som smälter.",
    [STR_STORY_SECRET4] =
        "Över myren dansade lussegubbarna i ring, och Mosslurven tittade på dem från en tuva.\n\n"
        "– Om jag hade en hel julnatt i min speldosa, tänkte han, så skulle jag också kunna dansa.\n\n"
        "Speldosan spelade bara tre toner nu. Sedan blev den tyst.",
    [STR_STORY_SECRET5] =
        "Uppe på berget ropade han ut i natten:\n\n"
        "– Är det någon som vill lyssna?\n\n"
        "– … lyssna … lyssna, svarade berget. Det var bara hans eget eko.\n\n"
        "Det var då han bestämde sig. Han skulle samla alla julnattens ljud i sin säck, så att speldosan aldrig "
        "mer skulle bli tyst.",
    [STR_STORY_KULLEN] =
        "Bakom berget sluttade marken ner mot en snöig kulle, och himlen bakom den hade börjat "
        "ljusna. Överallt låg saker som Mosslurven hade burit hem: klockor och bjällror, kittlar, "
        "en spinnrock och gamla stolar i högar.\n\n"
        "– Det är så tyst, viskade Majken. Allt som brukar låta är alldeles tyst.\n\n"
        "Längs stigen stod tomma ställningar. Pappa såg på bjällran, slädbjällrorna, fiolen, visselpipan "
        "och näverluren som de hade fått tillbaka under natten.\n\n"
        "– Då får vi låta åt dem, sa han.",
    [STR_STORY_GRYNING_TITLE] = "Mot julottan",
    [STR_STORY_GRYNING] =
        "Högst upp på kullen glimmade något, och där sprang Mosslurven med speldosan under armen. "
        "Bakom Lasse och Majken steg julmorgonens sol upp över den snöiga skogen.\n\n"
        "– Nu kan han inte gömma sig längre, sa pappa. Solen hinner ifatt honom.\n\n"
        "Men solen hann ifatt dem också. Den som blev efter fick gryningsljuset i ryggen, och det "
        "knuffade på.",
    [STR_RADE_GIVES] = "Hon flyr in i skogen och tappar slädbjällrorna!",
    [STR_STORY_SECRET1_TITLE] = "Speldosan i snön",
    [STR_STORY_SOLUPPGANG_TITLE] = "Mot julmorgonen",
    [STR_STORY_JAKT_TITLE] = "Jakten i snön",
    [STR_FINALE_BOUQUET] = "Atjoo! Han nyser, och julblommorna yr åt alla håll.",
    [STR_FINALE_HORSE] = "Han vill rida på pepparkakshästen, men den går sönder. Han trillar omkull.",
    [STR_FINALE_DANCE] = "Han bjuds in till julbordet, och han dansar kring granen!",
    [STR_FINALE_GUESTS] = "Jultomten, tomtenissan, Näcken, lussegubbarna och bergtrollet kommer också!",
};
