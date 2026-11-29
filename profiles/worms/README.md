# Worms Armageddon for PS4

Play the European PlayStation edition of **Worms Armageddon** on PS4 using your own disc image. EutherPort is the small installer you launch first. It runs a local website on your PS4, receives your disc image from a browser, and builds the game package on the console.

## Before you start

| What you need | What to look for |
| --- | --- |
| PS4 | A console where you can install homebrew PKGs. Allow about 1.1 GiB free for the build, plus room to install the finished game. |
| Installer | [Download EutherPort-Worms-Installer-0.01.pkg](https://github.com/NichlasEk/PS1_2_PS4/releases/download/worms-0.13/EutherPort-Worms-Installer-0.01.pkg) (12.5 MiB). |
| Disc image | **Worms Armageddon**, Europe, **SLES-02332** (French, Dutch, Swedish, Norwegian, Danish). The supported dump has a single MODE2/2352 BIN of **552,863,472 bytes**. |
| Computer | A web browser on the same local network as the PS4. Firefox was used for the walkthrough below. |

**Which Worms disc do I have?** A folder containing `Worms (Track 1).bin` through `Worms (Track 8).bin` and a `Worms.cue` for **SLUS-00336** belongs to the earlier game *Worms*. For this installer, choose the single *Worms Armageddon* BIN. To check your copy, its SHA-256 is `29790c3926c8583eb38af993f60e2fe5db644250d4b9c244c903bbcb1d752132`.

## Install and play

### 1. Start the installer on the PS4

Install **EutherPort-Worms-Installer-0.01.pkg** with your console's Package Installer. Launch **EutherPort · Worms Installer** from the home screen. The intro plays and the TV shows the address to open. If a verified game package already exists, the installer takes you straight to the ready screen in step 4.

### 2. Drop your disc image in the browser

On your computer, open **`http://eutherport.local`**. Use the address exactly as shown on the TV, including `:8080` if it appears. If the name doesn't resolve, use the numeric LAN address shown in the scrolling text.

Drag the **BIN** into **Drop game files here**, or click **Browse** and select it. You can drop the BIN and its matching CUE together. The installer reads the game data from the BIN.

![Firefox showing the Worms Installer drop area, Browse button and waiting status](../../docs/images/browser-upload.png)

### 3. Follow the build on the TV

Keep the installer open. After the upload reaches 100%, the PS4 still has work to do. It checks the disc's SHA-256, extracts the boot program and menu music, and writes the game package. In this shadPS4 capture, the disc has passed verification and the package build is at 81%.

![shadPS4 showing the verified disc and the package build at 81 percent](../../docs/images/console-progress.png)

### 4. Install the finished game

Wait for **Worms Armageddon is ready**. Open Package Installer again and select **`EutherPort-Worms-SLES02332.pkg`** from `/data/pkg/`. Launch **Worms Armageddon** from the PS4 home screen. The installer and game use the same worm icon and have separate titles.

![shadPS4 ready screen showing the exact game package to install](../../docs/images/package-ready.png)

## Change weapons during a turn

When the arrow is over your worm, **press the large touchpad until it clicks**. The weapon panel opens on the right. Move the highlight with the D-pad and press **Circle** to equip the weapon. In game version 0.13, clicking the right stick (**R3**) also opens the panel.

![An active turn in shadPS4 with the weapon panel open and the bazooka highlighted](../../docs/images/weapon-panel.png)

| DualShock 4 input | Action |
| --- | --- |
| Touchpad click or R3 | PS1 Select. Open or close the weapon panel during your turn. |
| D-pad | Move the highlight between weapons or menu items. |
| Circle (○) | Equip the highlighted weapon and close the panel. |
| Cross (×) | Confirm choices in the main menu and start a quick match. |
| Options | PS1 Start. |

## Build the port on Linux

The port uses psx-recomp to translate identified R3000A functions into C, then compiles the generated code for both Linux and PS4. The build reads the boot executable named in the disc's `SYSTEM.CNF`. The Worms profile also recompiles `FRONT.BIN` and activates its functions when that overlay is loaded. `GAMESW.BIN` runs through the MIPS interpreter. [Pinned psx-recomp source](https://github.com/nicoSWD/psx-recomp/tree/56ba6bf5794e360ae83022a36e329960f0707213)

Install Git, Python 3, patch, CMake, Ninja, host SDL3, Clang, LLD and the OpenOrbis SDK with its SDL2 sample. The default SDK path is `/opt/openorbis/OpenOrbis/PS4Toolchain`. Set `OO_PS4_TOOLCHAIN` to override it. The first build fetches the pinned dependency.

```sh
python3 build.py --smoke

# Set this to your CUE file. Keep its matching BIN alongside it.
disc='/path/to/Worms Armageddon (Europe) (Fr,Nl,Sv,No,Da).cue'
python3 build.py --disc "$disc"
out=build/disc-96f0bad58b1d18a9-v013
python3 package.py "$out"
```

This builds the **full game PKG** locally in `$out/`. Its `app0/` directory contains the staged PS4 files. The separate EutherPort installer uses this build as its reference. The CUE must describe a single MODE2/2352 data track with INDEX 01 at sector zero.

Run the host build interactively with `"$out/host/ps1-host" --cue "$disc"`. Enter maps to Start and Z to Cross. To reproduce the Swedish quick-match test and capture screenshots under `build/`, run this from the same shell:

```sh
"$out/host/ps1-host" --cue "$disc" --headless --turbo --frames 5500 \
    --press DOWN@2920+6,RIGHT@2960+6,CROSS@3080+6,START@3440+6,CROSS@3650+6,CROSS@3920+8,CROSS@4500+8,RIGHT@5130+30,CROSS@5250+12 \
    --screenshot 3000,3550,5100,5165,5500 build/swedish-match
```

## Verification and diagnostics

The installer flow worked on a physical PS4. In a separate Firefox and shadPS4 test, the resulting 578,486,272-byte game PKG matched the 0.13 reference byte for byte. The README's console screenshots come from shadPS4.

The PS4 port presents a centered 4:3 picture and sends stereo audio to AudioOut at 48 kHz. Menu music follows the audio clock so its tempo stays steady when the menu slows down. Memory cards, rumble and full-game compatibility still need validation or implementation.

Version 0.13 writes timing, display, audio and memory counters to `/data/worms-recomp-013.log` and preserves the previous run as `/data/worms-recomp-013.previous.log`. The development notes include the test history and measurements. [Experiment log (Swedish)](../../EXPERIMENT.md)
