# The SDK VSync loop decrements a 32768-iteration timeout. Each iteration
# reads the stack twice, writes it once and reads the VBlank counter in RAM.
# Account for memory access time beyond the translator's instruction count.
HOOKS = {('insn', 0x800181C4): ['PSX_TICK(c, 8);']}
