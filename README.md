# PlayStation games on PS4

This project statically recompiles selected PS1 executables and builds them for Linux and PS4 with OpenOrbis. Each game profile identifies a specific disc revision, provides its own build settings and records what has been tested.

| Game | Disc | Status |
| --- | --- | --- |
| [Worms Armageddon](profiles/worms/README.md) | Europe, SLES-02332 | Released as 0.13. The EutherPort installer builds the game package on your console from your own BIN. |
| [The Adventure of Little Ralph](profiles/little-ralph/README.md) | Japan, SLPS-01853 | Public test release [0.03](https://github.com/NichlasEk/PS1_2_PS4/releases/tag/little-ralph-0.03), EutherPort installer 0.01. |

## Install and play

For Worms, follow the [illustrated installation guide](profiles/worms/README.md#install-and-play) or [download the installer](https://github.com/NichlasEk/PS1_2_PS4/releases/tag/worms-0.13).

## The Adventure of Little Ralph · 0.03

The [Little Ralph installer](https://github.com/NichlasEk/PS1_2_PS4/releases/download/little-ralph-0.03/EutherPort-Little-Ralph-Installer-0.01.pkg) uses the same EutherPort workflow as Worms. It requires your own **Japanese PS1 disc, SLPS-01853**, as a single-track MODE2/2352 BIN (98,454,720 bytes).

Click **L3 + R3** together to pause and open the cheat menu. **No damage** toggles damage protection. **More life +1** adds one reserve life per press, up to nine. Stage 1-1 and the menu were tested in shadPS4.

![Little Ralph paused in stage 1-1 in shadPS4, with No damage enabled and three reserve lives](docs/images/little-ralph-cheats.png)
