# The Adventure of Little Ralph

This profile targets the Japanese PlayStation disc **SLPS-01853**. The local test package uses title ID **RALP01853** and version **0.01**. Use your own single-track MODE2/2352 BIN and its matching CUE.

## Build and test

From the repository root with the [Linux and OpenOrbis prerequisites](../worms/README.md#build-the-port-on-linux) installed:

```sh
disc='/path/to/The Adventure of Little Ralph (Japan).cue'
python3 build.py --disc "$disc"
out=build/disc-0b06145219479726
python3 package.py "$out"
```

The full test package is `$out/IV0000-RALP01853_00-PS1RECOMPTEST001.pkg`. It contains the local disc data. This first hardware candidate uses the SDK sample icon. Console diagnostics go to `/data/little-ralph-001.log`.

To replay the stage 1-1 test locally, the following inputs advance through startup, move right, and jump. Compare with the same command omitting the final RIGHT and CROSS presses.

```sh
"$out/host/ps1-host" --cue "$disc" --headless --turbo --frames 3001 \
  --press START@600+10,START@760+10,CIRCLE@860+10,START@1000+10,CROSS@1100+10,RIGHT@2750+180,CROSS@2840+10 \
  --screenshot 1200,2820,2855,3000 build/little-ralph
```

The first milestone covers entering stage 1-1 and responding to input. Full-game progression, memory-card saves and performance on a physical PS4 remain unverified.
