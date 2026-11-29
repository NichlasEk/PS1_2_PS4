# Worms Armageddon • 2026-11-29

Den svenska PAL-utgåvans SYSTEM.CNF valde SLES_023.32. Startfilen var 198656 byte med SHA-256 96f0bad58b1d18a9dfc593f3e52eee5efe44b430eb8ca3a4be16b5f8e8dbb9c7. Omkompilatorn identifierade 768 funktioner och 23 hopptabeller. Den redovisade 28865 täckta instruktionsord av 49152 ord i EXE-payloaden, som också innehåller data.

Linux körde det omkompilerade testprogrammet till retur och Worms till ett synligt intro. Bildruta 600 gav 24937 upplysta pixlar och bildruta 1500 visade en Worms-animation med 76676 upplysta pixlar. Bildruta 3000 var svart. Ett separat prov med Start och kryss gav svarta bilder vid 3500, 4100 och 5000. Loggarna innehåller VSync-timeouter. Meny och match återstår.

I shadPS4 0.18.0 överskred första försöket tillgängligt flexibelt minne när CD-läsaren försökte läsa hela skivan på en gång. Orbis-bygget läser nu sektorer från fil. En SDL-assertion för en tom textur vid första bildrutan korrigerades också. Testprogrammet skrev sin BIOS-hälsning i emulatorn. Slutbygget av Worms öppnade skivan, körde CD_init och ResetGraph och rapporterade 24937 upplysta pixlar i bildruta 600. Testet var tidsbegränsat till 65 sekunder och 4 GiB. Ljudåtergivning, styrning och fysisk PS4 är oprövade.

Slutpaketet IV0000-WRMS02332_00-PS1RECOMPTEST001.pkg är 560660480 byte med SHA-256 1b1a4e86ea764146f3e16aa1c51494d86aea86601854b46724807d3c867c0e97. boot.exe, eboot.bin och disc.bin jämfördes bytevis efter extraktion. Paketets SFO anger WRMS02332 och 0.01. Protokoll och skärmbilder ligger under build/.

## Övergången efter introt

En Linux-körning utan inmatning gav svart bild även vid bildruta 11000. CD-loggen visar en läsning från LBA 23 (FRONT.BIN) redan vid bildruta 22, före introfilmerna. Spelet skickade Pause vid bildruta 2190 efter den andra filmens läsning. Vid 2191 läste gästen INT2-svaret och kvitterade det. Många efterföljande läsningar av CD-status gav 0x18.

En separat RAM-dump vid bildruta 2300 matchade åtta 128-byteblock från FRONT.BIN på avstånd mellan filoffset 0x4 och 0x40004. Filoffset 0x4 motsvarar gästadress 0x800426D4. Vid bildruta 3100 visade instruktionsspårning att tolken exekverade adresser i denna modul, bland annat 0x8007B56C och 0x8007B610. Detta bekräftar modulens placering och användning. Orsaken till svart bild är ännu öppen. Nästa jämförelse gäller vad frontkoden väntar på efter CD Pause och vilket avbrott eller statusbyte som skiljer mot en fungerande PS1-körning. Underlag finns i build/transition.log, build/transition-cd.log.gz och build/worms-trace.log.

## Från CD-paus till svensk snabbmatch

Vid bildruta 2300 satt huvudtråden i f_800371B0, anropad från f_8003EBE8. PS1-instruktionen vid 0x8003723C läste CD-status i en slinga tills bit 6 blev satt. Spelet hade satt BFRD. Den tidigare modellen höll statusbiten låg när den senast buffrade sektorn redan var förbrukad. Linux och PS4 delar nu korrigeringen i patches/cd-data-request.patch. Sektorpositionen återställs när BFRD nollställs och begäran tas bort vid fullbordad överföring. Registerbeteendet jämfördes med den lokala DuckStation-källan. Före ändringen var bildruta 11000 svart. Efter ändringen visar bildruta 3000 språkvalet. Beetle PSX med verifierad europeisk BIOS och samma CUE nådde också språkvalet utan inmatning.

Spelets residenta modultabell innehåller tre ingångar för varje modul. SLES_023.32 laddar FRONT.BIN till 0x800426D0. Bygget genererade 464 funktioner från modulen. Laddarens två övergångar avregistrerar gamla funktioner och aktiverar FRONT-tabellen efter kontroll av de nyligen inlästa byten. Den korrigerade körningen med tolkad FRONT och den med statisk FRONT gav identiska PNG-filer vid bildruta 3000 (svenska markerat) och 3550 (huvudmeny).

Linux-testet valde svenska och ett snabbt spel mot datorn. Vid modulbytet identifierade loggen index 5, GAMESW.BIN enligt modultabellen. Matchkoden kördes i tolken. Bildruta 5100 visar en aktiv spelare med 40 sekunder på klockan, bildruta 5165 visar förflyttning och vid 5500 är en del av bron borta. Options/Start öppnade pausmenyn i en separat körning. Skärmbilderna finns i build/static_3550.png och build/turn-grid.png. Det finns kvar VSync-timeouter och provet omfattar första turen.

PKG 0.02 är 562495488 byte, SHA-256 0a6bc504e9f6136d4b67ce0ecea6180f73d796e633a626490c7c2b2963dffd49. PKG-extraktion och FTP-återläsning lyckades. Konsolens appmetadata visade WRMS02332 med APP_VER 0.02. shadPS4 0.18.0 nådde språkmenyn, men bilden beskars i 720p och testets knapptryck flyttade inte markeringen. Loggen visade att 0.02 öppnade en typ 1-pad i shadPS4. I 0.03 öppnas den inloggade spelarens standardpad direkt med OpenOrbis och bildytan anpassas till SDL:s aktuella skärmstorlek. Den gamla paketfilen finns kvar i byggkatalogen med suffixet -v002.

I slutbyggets Linux-binär träffade GDB den kompilerade funktionen f_80049D9C från resident kod f_80022FF0 vid första FRONT-anropet. Kommandoprotokollet finns i build/v003-front-breakpoint.log. 0.03-paketet är 562495488 byte med SHA-256 2db3fa9dafd7944ec608863823b428ea90337072af9f40c14eecc71836623556. eboot.bin, boot.exe och disc.bin var byteidentiska efter extraktion. Hela paketet återlästes över FTP och fick samma SHA-256. Konsolens sökväg är /data/pkg/Worms-Armageddon-SLES02332-Recomp-0.03.pkg.

Användaren bekräftade att 0.02 startade på den fysiska PS4:an, med låg upplevd bildfrekvens och utebliven kontrollrespons. I shadPS4 öppnade 0.03 standardpad 0 på handtag 1. Hela 4:3-bilden syntes centrerad på 1280×720. Ned, höger och kryss valde svenska. Inmatningen fungerade genom huvudmenyn och valet av snabbmatch. Efter övergången till modul 5 rapporterade gästruntimen en otillåten MIPS-instruktion vid 0x801AF8CC med returadress 0x801AF8A8. Linux-provet nådde en spelbar tur. Skärmbilderna finns i build/shad03-selected.png och build/shad03-single.png och händelsen i build/shad-v003.log.

## Paketikon och triangelritning i 0.04

PS4-paketet använder profiles/worms/assets/icon0.png, en 512×512-pixel stor RGB-PNG. Den extraherades ur paketets ICON0_PNG-post och jämfördes bytevis med projektfilen. Paketstorleken är 562495488 byte och SHA-256 är 3b2c581d68811e9b1de7c484c1a5c575d7eaaf865041e740c9cb9607039caa79, verifierad efter FTP-återläsning från /data/pkg/Worms-Armageddon-SLES02332-Recomp-0.04.pkg.

Ikonen genererades med inbyggda imagegen. Prompten var “Square PS4 game tile for Worms Armageddon. A cheeky pink cartoon worm in a dented olive helmet, eyebrows cocked and a broad grin, peeking over a little island of earth. Bold hand-inked late-1990s game cover illustration, warm orange sky against cool dark silhouettes. One striking close-up, clean silhouette and easily readable at 64 pixels. Full bleed, no text, no frame.”

En Linux-perfprofil av 3000 bildrutor visade 60,3 % av CPU-proverna i draw_triangle. Triangelns area är konstant för alla dess pixlar. 0.04 beräknar en avrundad heltalsreciprok en gång per triangel och använder multiplikation vid interpolering. Gränsen för triangelarean gör kvoten exakt för 8-bitars färg- och texturkoordinater. Konstant färg behöver ingen interpolering.

Två Linux-körningar per bygge, utan fönster, med turbo och samma fem PNG-kontroller vid 600, 1500, 2300, 3000 och 3100. Väggtid i sekunder för ordningen 0.03, 0.04, 0.04, 0.03 var 28,009, 16,813, 16,191 och 29,049. Alla fem PNG-kontroller var byteidentiska i alla körningar. Det motsvarar 42 % kortare körtid i detta test. Alla körningar loggade 781 VSync-timeouter. Konsolens bildfrekvens behöver mätas separat.

0.04 startade svensk snabbmatch även i shadPS4 med en snöbana. Knappinmatning valde svenska, startade enspelarläget och öppnade pausmenyn på banan. Bildbevis finns i build/shad04-game.png och build/shad04-pause.png. Den tidigare laddningskraschen i 0.03 var inte reproducerad i detta enskilda prov med en annan bana. På Linux var även de fyra bilderna från första turen vid 5100, 5165, 5265 och 5500 byteidentiska mellan 0.03 och 0.04.
Konsolens installerade APP_VER kontrollerades till 0.04. Spel- och kontrolltest på fysisk PS4 för 0.04 väntar på användarens observation.
Även /user/appmeta/WRMS02332/icon0.png återlästes från fysisk PS4 och var byteidentisk med den genererade paketikonen.

## Fysisk matchstart och presentation via VideoOut

Användaren spelade på fysisk PS4 med 0.04, kom in i matchen, upplevde långsamt tempo och fick en krasch kort därefter. Konsolens Worms-rapport från 2026-11-29 08:20:27 UTC finns lokalt under `build/physical-crash/`. Rapportens reason är 0x00000001. Underlaget identifierar varken felande instruktion eller minnesbrist. Den tidigare emulatorträffen på 0x801AF8CC avsåg 0.03.

Otomedius använder två registrerade VideoOut-buffertar i sin direkta presentationsväg. Worms 0.05 använder samma princip med 1280×720, närmaste granne och en centrerad bild på 960×720. Det ersätter SDL:s mjukvarutextur, skalning och helskärmskopiering. PS1-trianglar ritas fortfarande i emulerat VRAM på CPU:n. 0.05 väntade när den andra bufferten var upptagen. 0.06 låter gästmaskinen fortsätta och visar nästa färdiga bild när en buffert är ledig. Pad och ljud behåller gästmaskinens takt.

Samma introsekvens i shadPS4, nio intervall om 120 gästbildrutor från och med bildruta 121 till och med 1200, tog 36,747 s med 0.05 och 18,003 s med 0.06. Det motsvarar 29,39 respektive 59,99 gästbildrutor per sekund. Emulatorloggen skiljer antal skickade bilder från gästens takt. 0.06 lämnade den separata loggfilen tom i shadPS4 vid omdirigering av stderr. 0.07 använder egen fil för tidsmätning, ledigt flexibelt minne och fatalmeddelanden. Minnesmåttet avser en minnespool och representerar inte processens totala förbrukning.

0.07 körde samma 1080 gästbildrutor på 17,999 s i shadPS4. Den egna filen innehöll fortlöpande mätvärden. I svensk snabbmatch laddades modul 5. Spelplanen visade Worm 1 med 100 i hälsa och 37 sekunder kvar. Efter inmatning ändrades terrängen, 25 skadepoäng visades och maskens hälsa sjönk till 75. Bildbevis finns i `build/shad07-game.png` och `build/shad07-action.png`. Under bildrutorna 9601–9960 skickades 115 bilder på cirka sex sekunder. Gästtakten var cirka 60 per sekund. Ledigt flexibelt minne var 458145792 byte i dessa prov. Fysisk prestanda och orsaken till konsolkraschen återstår att fastställa.

0.07-paketet innehåller den verifierade projektikonen, APP_VER 0.07 och TITLE_ID WRMS02332. Extraherad körfil, startprogram och skivavbild matchade byggkatalogen. Hela paketet återlästes via FTP med SHA-256 `1f3e97819c0b2f84230990ae75cba50b04c5aa9a65a5b702a81f9b1f5ccdaaef`. Den fysiskt provade 0.04 finns kvar som återgång.

## Fysisk startkrasch i 0.07

Konsolens logg för 0.07 innehöll `FATAL frame=0 VideoOut registration failed`. Klog visade Worms-kraschrapport WRMS02332_1795941849. 0.07 använde samma fatalmeddelande för öppning och registrering. Delanropets returkod sparades inte. Klog visade 1920×1080 för systemets bildutgång. 0.07 begärde 1280×720 med 16 KiB justering, medan konsolens tidigare fungerande SDL-väg använde bildutgångens upplösning och 1 MiB justering för varje buffert.

0.08 frågar VideoOut efter upplösningen och använder 1 MiB justering för basadress och avståndet mellan buffertarna. Varje initieringssteg loggar sin returkod. Om direkt initiering misslyckas frigörs resurserna och SDL öppnar bilden. Initieringsresultat och vald bildväg finns i `/data/worms-recomp-008.log`.

I shadPS4 visade både den paketerade körfilen och ett separat testbygge med avvisad första buffertregistrering introt och nådde bildruta 600. Det senare loggade `Display path=SDL`. Hela 0.08 återlästes från /data/pkg med SHA-256 `46d67d6903a20a2e38c86cc3005e403e9552b74717e89f3ca23d2561ae82a057`. Fysisk start av 0.08 återstår.

## Matchkrasch, menyer och filmljud i 0.09

Fysisk 0.08 registrerade VideoOut i 1920×1080. På f4427 avbröt tolken med `illegal instruction 0000001F at 801B2194 (ra=801B2170)`. Sista mätningen visade 449839104 byte ledigt i den flexibla poolen. Ett lokalt matchtest gav samma ord och samma avstånd till returadressen med en annan heapadress. Instruktionsspåret visade att spelets kontextåterställning på 800355B4 bytte stack och returadress. Vid återgång från omkompilerad kod fortsatte tolken ändå efter anropet på den gamla kodvägen och använde fel stack. För normala länkade anrop via r31 använder tolken nu gästens återställda returadress. Med enbart den ändringen i det äldre Linux-bygget kördes samma inmatning klart till 12500 bildrutor. Även 0.09 körde igenom provet. Vid f12000 syns Worm 3 på banan.

Under 0.08:s f3121–4080 på konsolen var gästens takt 53,26 bildrutor/s och 47,82 bilder/s skickades till VideoOut. Räknaren i 0.08 omfattar även upprepade bilder. 0.09 jämför synligt VRAM innan uppskalning och tillåter en ytterligare bildbuffert för att kunna visa nästa bild medan föregående bildbyte väntar. GPU-rasterisering och PS4-presentation kompileras nu med -O3.

Filmerna innehåller interfolierat 4-bitars XA-ljud i mono vid 37800 Hz. Runtimen avkodar ljudsektorer, resamplar linjärt och blandar via CD- och SPU-volymerna. De första 256 sektorerna av MICRO.STR gav korrelation 0,99969 med FFmpegs XA-avkodare för 10752 tidsmässigt sammanfallande sampel. SDL-testet gav fortsatt noll i ljudkön i shadPS4. Den slutliga körfilen använder en separat AudioOut-tråd på 48 kHz. Under introt registrerades ljudtopp 3909 efter ett lyckat AudioOut-anrop. Lyssning på fysisk konsol återstår.

I shadPS4 samplades den animerade huvudmenyn från X11 i 60 Hz. Av 480 rutor på 7,98 s gav 0.08 203 synliga bildändringar (25,4/s) och 0.09 293 (36,7/s). Samma menyval var markerat, med norsk respektive svensk etikett. En körning per version. 0.09 återlästes från konsolen med SHA-256 `2e36cdb34642e3fe5e71eac49b539fc32e58aaf00a5be304d250cf47dbcd92c2`.

## Menyljud och vapenpanel i 0.10

Fysisk 0.09 nådde bildruta 17760 och användaren beskrev spelet som spelbart, med skorrande menyljud. AudioOut använde redan en egen tråd. En instrumenterad 0.09 i shadPS4 visade att ljudutgången fyllde ut med tystnad när kön tömdes. I den lokala gästkörningen var korrekt fil och kanal (1/0) vald för MUSIC1.XA och XA-kön hade ljud i samtliga samplade steg under huvudmenyn. 0.10 förbuffrar 2048 stereo-ljudramar (cirka 46 ms), reglerar omvandlingen från gästens 44,1 kHz till konsolens 48 kHz efter köns fyllnadsgrad och tonar kort vid omstart. Lägre gästtakt kan ge lägre tonhöjd.

Två shadPS4-körningar, en per bygge, med samma menyprov. I fyra loggintervall som slutade vid f3240–3600 saknades ljud för 1542 ms av 9548 ms (16,2 %) i 0.09 och 228 ms av 9463 ms (2,4 %) i 0.10. Det mäter utmatningens luckor. Ljudkvalitet på fysisk PS4 kräver lyssning. Filerna finns i build/sound009-test/audio.log och build/audio010-menu.log. 0.10-paketet återlästes från /data/pkg med SHA-256 `63c7368ce26b576cc3d1d7d1b27bba248389a8ad1587427939741c152efc7315`.

PS1 Select öppnade vapenpanelen under en aktiv svensk snabbmatch och styrkorset flyttade markeringen. På DualShock 4 läser 0.09 och 0.10 pekplattans klick som Select. Se build/weapon010_5160.png.

## Luckfri menymusik som testmål i 0.11

En Linux-profil av den animerade huvudmenyn (0.10, f3600–4700) gav 65,01 % CPU-prover i triangelritning och 23,43 % i pixelskrivning. 0.11 klipper homogena eller vertikalt skuggade opaka trianglar radvis med samma kantregel. Dithering använder det fyra pixlar breda upprepade mönstret för raden. Texturer, halvtransparens, läsmask och horisontella färggradienter går genom den tidigare rasteriseraren. Ändringen körs på CPU. I ett par Linux-körningar med samma inmatning tog f3600–4700 20,42 respektive 7,12 CPU-sekunder. PNG-bilderna vid båda kontrollpunkterna var byteidentiska. Ett separat prov med 800 trianglar jämförde fullständiga VRAM-ögonblicksbilder i båda byggena med identiskt resultat.

Ljudbufferten börjar spela vid 4096 ingångsramar (cirka 93 ms). Ljudtråden skattar producenttakten över flera utmatningsblock och anpassar samplingsomvandlingen efter återstående kö. Om spelet saktar ned kraftigt kan tonhöjden sjunka. En modell som matades med 0.09-konsolloggens intervalltider, jämnt fördelade över respektive 120 gästbildrutor, gav noll saknade utgångsramar efter första intervallet för 15476224 utgångsramar. Det är en simulering av tidsförloppet, inte hårdvarumätning av 0.11.

Slutlig 0.11 i shadPS4. Återkommande vänster/höger flyttade markeringen. Bildkontroller verifierade att huvudmenyn var kvar. 122.02 sekunder i kompletta mätintervall med aktiv musik gav 0 saknade och 0 tappade ljudramar. Den separata provkörningen med automatisk demofilm gav också noll efter startbuffringen. Testet för svensk snabbmatch passerade 12500 gästbildrutor och bilderna vid f5100 och f12000 matchade 0.09 byte för byte. SHA-256 vid full FTP-återläsning var `683e29664b190326e6c009959fbb51bac62d9840f1ae8a068c0ff9c0c7475ee1`. Konsolens hörbara resultat återstår att bekräfta.

## Menymusikens tempo i 0.12

I den fysiska PS4-loggen för 0.11 tog 120 gästbildrutor i genomsnitt 3,067 sekunder under de 13 intervallen som slutade vid f2520–3960. Två sekunder musik sträcktes därmed ut till drygt tre sekunder trots att ljudkön rapporterade noll saknade eller tappade ramar. Det stämmer med lyssningstestet på konsolen.

0.12 läser kanal 0 i skivans MUSIC/MUSIC1.XA i förväg. Spelets filtrerade CD-läsning startar musiken vid den begärda sektorn. AudioOut omvandlar sedan 37 800 till 48 000 stereoramar per sekund i fast förhållande 63/80 och följer spelets paus, sökning och volym. Banken består av 6917 sektorer med komprimerat ljud och upptar 15,2 MiB. Övrigt XA-ljud går genom den gemensamma avkodaren och spelmaskinens SPU som tidigare.

Ett lokalt prov spelade 20 sekunder med CD-sektorer levererade vid 65 respektive 100 procent av gästtakten. PCM-utdata var byteidentiska. En separat avkodning av samma skivsektorer med FFmpeg jämfördes med detta ljud per stereokanal i ensekundersfönster vid 1, 5, 10, 15 och 18 sekunder. Högsta korrelation låg vid noll samplers förskjutning i alla tio jämförelserna (0,9971–0,99999). Linuxprovet nådde en svensk snabbmatch och bilden vid f5100 matchade 0.11 byte för byte.

Första shadPS4-provet läste från en byggkatalog samtidigt som ett ombygge kopierade disc.bin dit. Det gav ett kort sektorläsfel medan kopieringen pågick. Provet kördes om från den färdiga katalogen.

I det slutliga shadPS4-provet verifierades huvudmenyn med återkommande inmatning och bildkontroller. Under 44.00 sekunder matades 2112000 stereoramar menymusik ut (47997.1 per sekund). Gästljudkön hade 0 saknade och 0 tappade ramar. Paketets APP_VER är 0.12. Full FTP-återläsning gav SHA-256 `ac63bf1ba2ba6fef4e05aee7b5345900f1ad11925554005ca30a3c099b35c0c9`. 0.11 finns kvar som återgång. Hörbart tempo på fysisk PS4 återstår att bekräfta.

## Vapenpanelen i 0.13

Användaren bekräftade att menymusiken i 0.12 fungerar på fysisk PS4. I en svensk snabbmatch på Linux öppnade ett ensamt Select-tryck vapenpanelen när turpilen stod över masken. Två tryck åt höger markerade Granatkastare. Kryss lämnade panelen öppen i ett separat prov. Cirkel stängde den och nästa gång panelen öppnades stod markeringen kvar på Granatkastare. Skärmbilder finns lokalt i build/013grenade_5240.png, build/013grenade_5350.png och build/013grenade_5460.png.

0.13 låter Worms använda både pekplattans klick och R3 som PS1 Select. Paketet återlästes i sin helhet från konsolens /data/pkg med SHA-256 `38264d5f554b78bed88e7a652a60c33fff481ea63db674d2dc08285ef2b62359`.

I shadPS4 under spelarens egen tur öppnade R3 panelen, höger flyttade markeringen, cirkel stängde panelen och R3 öppnade den igen. Bilderna från PS4-bygget finns lokalt i build/pad013-open.png, build/pad013-marked.png, build/pad013-chosen.png och build/pad013-reopened.png. R3 på fysisk konsol återstår att prova.

## Little Ralph 0.01 · SLPS-01853

Skivans SHA-256 är `c4fbdc43ed302671636b18851782140ac3f761377b858ec55d6c7d9b5e3979eb`. Analysen av startprogrammet hittade 778 funktioner. Första Linux-körningen gav en svart bild och återkommande CD-timeouter. CD-enheten signalerade avbrottet för kommandot CdlNop, men IRQ-spåret visade att BIOS försökte anropa adress noll. Gästens A0:13 (setjmp) hade returnerat utan att spara returadressen och registren i bufferten för HookEntryInt. Efter att dessa värden sparades i gästens RAM nådde samma bygge bana 1-1.

Spelets SDK-vänteloop för VBlank löpte därefter ut 2967 gånger under provet till f3001. Loopen gör fyra RAM-åtkomster per varv. Ralph-profilen lägger till åtta gästcykler per varv för att modellera väntetiden ungefärligt. Det gav noll VSync-timeouter under det nya Linux-provet. Med höger på f2750 och kryss på f2840 rullar kameran fram till kaféet och Ralph är i luften på f2855.

Testpaketet med eget titel-ID RALP01853 extraherades och eboot.bin, boot.exe och disc.bin jämfördes med byggkatalogen. Hela paketet (107085824 byte) återlästes från konsolens /data/pkg med SHA-256 `4a8b7d6a16d24952042b55dd8896a7d7ba491ccf8360ba3cb96baea1da8e546f`. Första körningen på fysisk konsol återstår.

Det slutliga PS4-bygget nådde 1-1 i shadPS4. Styrkorsinmatning flyttade Ralph från startporten till kaféet (build/ralph-final-shad-idle.png och build/ralph-final-shad-move.png). Samma gemensamma BIOS-ändring klarade smoke-testet och det separata Linux-provet för Worms. Den svenska snabbmatchens bild vid f5100 var byteidentisk med 0.11-referensen.

## Little Ralph 0.02 · ljud och paketikon

Den gemensamma PS4-ljudvägen omvandlar nu 147 SPU-sampel till 160 utgående sampel med fast kvot. Ljudkön styr gästtempot och vid låg kö prioriteras ny ljudproduktion framför nästa bild. Ett fyra sekunder långt 440 Hz-prov med jämn respektive pulserande inmatning gav byteidentisk stereo-PCM och förbrukade exakt 176400 källsampel i båda fallen.

PS4-bygget nådde banan 1-1 i shadPS4 och Ralph flyttade sig till kaféet. Första loggintervallet innehöll 1024 tysta utgående sampel medan kön fylldes. Samtliga följande intervall till och med bild 2400 hade audio_missing=0 och audio_dropped=0. Den genererade 512×512-ikonen verifierades byte för byte i paketet. FTP-återläsningen av 107610112 byte gav SHA-256 `528b9e8bab15a5e7a136df2b3c310a6828d827cba222d91df646541e1e97c483`. Lyssning på fysisk konsol återstår.

## Little Ralph 0.03 · fuskmeny

I shadPS4 pausade L3 + R3 bana 1-1. Kryss slog på No damage, ner och kryss ökade antalet reservliv från två till tre, cirkel återupptog spelet och ett nytt besök visade tre liv. No damage gick att slå av. Bild: build/ralph-003-menu.png.

Ett separat Linux-prov med samma kollisionsändring körde identiska start-, höger- och hoppinmatningar till bild 4500. Utan skydd återstod noll reservliv, med skydd återstod båda. Provet täcker första banan. Spikar, klämskador och senare banor har inte provats separat. Paketet återlästes från konsolens /data/pkg med SHA-256 `1d4a3239af84c3ef15f55cbea43d8cfaec6fbf251361daa530044aa675ac3e28`.
