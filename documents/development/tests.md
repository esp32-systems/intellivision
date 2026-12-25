# Tests

| Test | What it is against | Takes |
| --- | --- | --- |
| `python3 source/tests/screen/runtests.py` | 228 cartridges, 1,800 frames each : their memory, registers, cycles and display, as they were on 25th December 2026 | 6 seconds |
| `source/tests/traces/batch.sh <cartridge>` | MAME, instruction by instruction, for 200 frames. MAME must be installed, and its ROMs in `documents/reference/roms/mame` | 10 seconds |
| `python3 source/tests/writes/badwrites.py run all`, then `report` | Nothing : it makes `badwrites.md`. `zeromap.py` then makes `zero.md` | 6 seconds |
| `source/tests/testdisplay` | The eye : the display on its own | |

The cartridges aren't in the repository. `runtests.py` leaves out any that aren't in `disks/carts`. `-u` writes what it expects again, when a change is meant to alter it.

A change to the STIC must give the same results : they have the collisions in them, and the games depend on those.
