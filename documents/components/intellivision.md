# The Intellivision

`source/components/intellivision`

The machine : what is at each address, cartridges, the controllers, the display and the speed.

| File | |
| --- | --- |
| `intv_machine.c` | The memory map, the CPU's bus, resetting, and running a frame |
| `intv_cartridge.c`, `intv_maps.c` | Cartridges, and the layouts of those whose files don't say (made by `source/scripts/makemaps.py`) |
| `intv_ecs.c` | The ECS : page switching, RAM, keyboard and UART |
| `intv_controls.c` | The hand controllers |
| `intv_display.c` | The picture : 880 x 672, only the lines that have changed |
| `intv_run.c`, `intv_profile.c` | The right speed, and where the time goes |
| `intv_testing.c` | Traces, lists of writes and recordings. On the PC only |

## Ideas

- **A table says what is at each word** (`invMemoryType`), so reading is a switch. It and the memory are on the chip, not in PSRAM.
- **Everything is worked out again at a reset** : the map, then the cartridge, then the ECS and the Intellivoice. The cartridge's file is kept in memory for it.
- **The CPU runs to the STIC's next event**, then the STIC does it.
- **Page switching** copies 4K in and out of the memory, as it is rare, and reading isn't.
- **Skipping the title** puts three words over the Exec's wait for a key, and takes them off as soon as the CPU is past.
