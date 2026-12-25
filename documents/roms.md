# ROMs

The Intellivision needs its own two ROMs. The Intellivoice's is wanted for speech. None is in the repository, or built in.

## Where they go

**`/roms/intv/` on the SD card**, each as a file of its own, with the name it has below. Make the two directories, and put them there.

- If either of the first two is missing, the display says so, and it starts by itself when they are there.
- Or send them from the PC to a board that is running, even one that is waiting for them : `python3 source/scripts/control.py roms`.
- **On the PC** the "SD card" is the `-storage` directory, so it is `roms/intv/` in that. If they aren't there, `build/roms/intv/`, beside the program, is looked in. That is where `getroms.py` puts them.

## What they are

| File | Bytes | What it is | SHA-256 |
| --- | --- | --- | --- |
| `exec.bin` | 8192 | The Executive, the Intellivision's own program. CRC32 `cbce86f7` | `1aeb614856beba95463166daf09304b414d5617d3f37d221724b3337fc4b2722` |
| `grom.bin` | 2048 | The Graphics ROM : its letters and shapes. CRC32 `683a4158` | `a80b6841182547d08635ad30a6af71441c4c9eed9391b3dd22feb30d8e50cc85` |
| `voice.bin` | 2048 | The Intellivoice's (SP0256-012). Without it there is no speech. CRC32 `0de7579d` | `dabade432af1523f43029057071ca8c1ed3604498c784603e8733023382ad7a5` |

`-exec <file>`, on the PC, uses any other Exec.

The ECS has a ROM too. It is never used, so it isn't wanted.

## Getting them

```
python3 source/scripts/getroms.py <directory or .zip>
```

It finds them in what you have, by their SHA-256, whatever they are called, and puts them in `build/roms/intv` with the right names. MAME's `intv` and `intv_voice` sets have them.

## May they be published?

**No.** They are Mattel's, and nothing was found that allows it, so they aren't in the repository, and nor are any cartridges.

**Older commits of this repository have all three**, in `builtin.c`. They were taken out on 25th December 2026.
