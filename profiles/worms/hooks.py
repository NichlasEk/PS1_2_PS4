# The resident loader uses the same RAM for the front end and match overlays.
HOOKS = {}
for pc in (0x800230A0, 0x800231FC):
    HOOKS['insn', pc] = ['extern void worms_overlay_unload(void); worms_overlay_unload();']
for pc in (0x800230D4, 0x80023224):
    HOOKS['insn', pc] = ['extern void worms_overlay_loaded(void); worms_overlay_loaded();']
