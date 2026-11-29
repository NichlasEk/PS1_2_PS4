# The Adventure of Little Ralph

This profile targets the Japanese PlayStation disc **SLPS-01853**. The game package uses title ID **RALP01853** and version **0.03**. Use your own single-track MODE2/2352 BIN and its matching CUE.

## Install with EutherPort

[Download installer 0.01 for game version 0.03](https://github.com/NichlasEk/PS1_2_PS4/releases/tag/little-ralph-0.03). Follow the [illustrated EutherPort workflow](../worms/README.md#install-and-play) with your Japanese Little Ralph BIN (98,454,720 bytes). The resulting game package is `/data/pkg/EutherPort-Little-Ralph-SLPS01853.pkg`.

## Cheat menu on PS4

Click **L3 and R3 together** to pause and open the menu. Use the D-pad to move, **Cross** to select, and **Circle** or **L3 + R3** to resume.

- **No damage** toggles protection against enemy contact, spikes and crushing. It starts off on each launch.
- **More life +1** adds one reserve life per press during a level, up to nine. The menu shows the current count.

The collision checks and lives counter are specific to the Japanese release. The reference codes were contributed by nolberto82, Azagthoth, joker and Brett. [SLPS-01853 cheat reference](https://gamehacking.org/game/93623)

## Build and test

From the repository root with the [Linux and OpenOrbis prerequisites](../worms/README.md#build-the-port-on-linux) installed:

```sh
disc='/path/to/The Adventure of Little Ralph (Japan).cue'
python3 build.py --disc "$disc"
out=build/disc-0b06145219479726-v003
python3 package.py "$out"
```

The full test package is `$out/IV0000-RALP01853_00-PS1RECOMPTEST001.pkg`. It contains the local disc data. Version 0.02 includes custom dashboard art. The shared PS4 audio path plays the SPU mix at a fixed 44.1-to-48 kHz ratio and uses the queued audio to pace the game. Console diagnostics go to `/data/little-ralph-003.log`.

To replay the stage 1-1 test locally, the following inputs advance through startup, move right, and jump. Compare with the same command omitting the final RIGHT and CROSS presses.

```sh
"$out/host/ps1-host" --cue "$disc" --headless --turbo --frames 3001 \
  --press START@600+10,START@760+10,CIRCLE@860+10,START@1000+10,CROSS@1100+10,RIGHT@2750+180,CROSS@2840+10 \
  --screenshot 1200,2820,2855,3000 build/little-ralph
```

The first milestone covers entering stage 1-1 and responding to input. Full-game progression, memory-card saves and performance on a physical PS4 remain unverified.
