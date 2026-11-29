# PS1 till PS4 med statisk omkompilering

Första spelprofilen är Worms Armageddon, den europeiska utgåvan med svenska, SLES_023.32. Bygget läser BOOT ur skivans SYSTEM.CNF, extraherar en PS-X EXE och översätter identifierad R3000A-kod till C med [psx-recomp](https://github.com/nicoSWD/psx-recomp/tree/56ba6bf5794e360ae83022a36e329960f0707213). Linux och OpenOrbis kompilerar samma genererade C-filer. Runtime hanterar bland annat GPU, CD, SPU, BIOS-anrop och indirekta hopp. Kod som laddas senare kan gå via runtimens MIPS-tolk.

## Bygg lokalt

Kräver Linux, Git, Python 3, patch, CMake, Ninja, SDL3 för värden, Clang, LLD och OpenOrbis inklusive SDL2 och SDK-exemplet SDL2. Byggskriptet hittar den lokala SDK:n i /opt/openorbis/OpenOrbis/PS4Toolchain. Variabeln OO_PS4_TOOLCHAIN kan ange en annan installation. Första bygget hämtar den låsta versionen av psx-recomp.

```sh
python3 build.py --smoke
disc='/run/media/nichlas/Atlas/psx/Spel/Worms Armageddon (Europe) (Fr,Nl,Sv,No,Da).cue'
python3 build.py --disc "$disc"
out=build/disc-96f0bad58b1d18a9-v013
python3 package.py "$out"
```

Worms-profilen använder en rå MODE2/2352-databana med INDEX 01 vid sektor noll. CUE och dess BIN ska ligga tillsammans. Byggkatalogens namn identifierar den extraherade EXE-filens SHA-256. Startfilens genererade C ligger i `$out/host/ps1-host_generated/`. SLES_023.32-profilen genererar även C från FRONT.BIN i `$out/front/`. De tre startadresserna hämtas ur spelets modultabell. När laddningen är klar kontrolleras modulen i gästminnet innan funktionerna aktiveras. Runtimen tar bort dem inför nästa modulbyte. GAMESW.BIN körs med runtimens MIPS-tolk. PS4-filerna ligger under `$out/app0/`. PKG-filen i `$out/` innehåller även den lokala skivavbilden. Katalogerna build, vendor och private är Git-ignorerade. Paketverktygets spelmetadata är avsedda för Worms-testet.

## Återskapa Linux-provet

```sh
"$out/host/ps1-host" --cue "$disc" --headless --turbo --frames 1500 \
    --screenshot 1500 build/worms
```

För interaktiv körning används `"$out/host/ps1-host" --cue "$disc"`. På Linux motsvarar Enter Start och Z kryss. På PS4 visar VideoOut tre bildbuffertar i konsolens upplösning med en centrerad 4:3-bild. Runtimen avkodar XA-ljud från filmskivans sektorer och mixar det med SPU-rösterna. PS4-versionen skickar stereo till AudioOut vid 48 kHz. Menymusikens XA-kanal spelas från skivans 37,8 kHz med AudioOut som klocka. Övrigt spelljud förbuffras cirka 93 ms och anpassas efter gästens hastighet. Första spelarens DualShock 4 läses via scePadReadState. PS4-versionen läser skivsektorer vid behov. Minneskort, rumble och full spelkompatibilitet återstår att validera eller implementera.

## Kontroller på PS4

När pilen står över din mask är det din tur. **Klicka ned den stora pekplattan**, så öppnas vapenpanelen till höger. Från och med 0.13 kan du också klicka in höger styrspak (R3).

| DualShock 4 | Funktion i Worms Armageddon |
| --- | --- |
| Pekplattans klick eller R3 | PS1 Select. Öppnar och stänger vapenpanelen under din tur. |
| Styrkorset | Flyttar markeringen mellan vapen eller menyalternativ. |
| Cirkel (○) | Väljer det markerade vapnet och stänger vapenpanelen. |
| Kryss (×) | Bekräftar val i spelets huvudmeny och vid start av en snabbmatch. |
| Options | PS1 Start. |

### Svensk snabbmatch

Följande Linux-prov väljer svenska, öppnar enspelarmenyn och startar ett snabbt spel mot datorn. Skärmbilderna skrivs till build/.

```sh
"$out/host/ps1-host" --cue "$disc" --headless --turbo --frames 5500 \
    --press DOWN@2920+6,RIGHT@2960+6,CROSS@3080+6,START@3440+6,CROSS@3650+6,CROSS@3920+8,CROSS@4500+8,RIGHT@5130+30,CROSS@5250+12 \
    --screenshot 3000,3550,5100,5165,5500 build/svensk-match
```

Worms-paketet använder projektets genererade 512×512-ikon i `profiles/worms/assets/icon0.png`. På konsolen ligger testpaket 0.13 under `/data/pkg/Worms-Armageddon-SLES02332-Recomp-0.13.pkg`.

0.13 skriver körtid för 120 gästbildrutor, presentationstid, antal inlämnade bilder, ljudtopp efter AudioOut-anrop, antal ljudramar som saknades eller tappades i gästljudkön, antal utmatade ramar med den separata menymusiken, ledigt flexibelt minne och eventuella fatalfel till `/data/worms-recomp-013.log` om katalogen är skrivbar. Nästa start flyttar föregående logg till `/data/worms-recomp-013.previous.log`.
