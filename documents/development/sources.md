# Sources

No code was copied from another emulator.

## The framework

| Source | Used for |
| --- | --- |
| commander-x16, `2750120` (the owner's) | common, display, usb, hid, keyboard, sound, storage, roms, network, the build and the runtime |
| aquarius-plus, `9bd64d0` (the owner's) | The components' CMake lists, `linker.lf`, `install.md` and GitHub's build |
| sinclair-ql (the owner's) | The debugger's screen and keys, `ROMLoadOptional`, `getroms.py` |
| cassettevision (the owner's) | The menu, settings, `control`, `control.py` and `intv_run.c` |

## Others' work

| Source | Used for |
| --- | --- |
| Intellivision Wiki, wiki.intellivision.us | The memory map and registers (`hardware.md`) |
| MAME (0226) | Read, for bits the wiki hasn't. Its traces and sound are compared with ours. Not copied |
| MAME's `intv.hsi` and software lists (CC0) | The layouts of cartridges, in `intv_maps.c` |
| jzIntv | The STIC's timing, and speech to compare with. Not copied |

## The licence, and what may be published

- **MIT** (`LICENSE`), with the parts by others in `NOTICE`.
- **These aren't in the repository**, and aren't ours to publish. The owner's copy has them :

| In | What |
| --- | --- |
| `documents/reference/roms` | The Exec, GROM, Intellivoice, ECS and Sears ROMs, and MAME's sets |
| `disks/carts` | 228 cartridges |

**Older commits have the Exec, GROM and Intellivoice's ROM**, in `builtin.c`.
