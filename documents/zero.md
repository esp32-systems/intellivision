# Addresses $0000-$00FF not written

Each of the 233 cartridges was run on the PC as in stage 12 (1800 frames, `-fast -skip -autoplay`, the ECS fitted unless the cartridge needs its ROM) with `-writemap`, which lists every address in $0000-$00FF written. `tools/zeromap.py` makes this from the results.

## Not written by any cartridge

0 of 256 addresses.

None.

## Not written, apart from clearing loops

8 cartridges clear $0000-$00FF once at the start, a single loop writing 0 to almost every address : body slam - super pro wrestling ($501B), chip shot - super pro golf ($501E), deep pockets-super pro pool and billiards ($5015), pole position ($5018), spiker! - super pro volleyball ($501B), stadium mud buggies ($5803), super pro decathlon ($5019), tetris ($59DD). Leaving those writes out (one write, from that loop's PC), these 168 addresses are not written by anything.

| Addresses | What is there |
|---|---|
| $0033-$003A | STIC : unused registers |
| $003C-$003F | STIC : unused registers |
| $0040-$0044 | nothing |
| $0047-$0049 | nothing |
| $0051-$0054 | nothing |
| $0056-$0058 | nothing |
| $005C-$0062 | nothing |
| $0064-$007F | nothing |
| $0082-$00BA | nothing |
| $00BC | nothing |
| $00BE-$00C0 | nothing |
| $00C2 | nothing |
| $00C4-$00DF | nothing |
| $00E0-$00E3 | ECS UART |
| $00E4-$00EF | nothing |

## Who writes where nothing is used

Writes (clearing loops left out) to addresses with nothing there or an unused STIC register : the cartridges, and the first PC (after the write) in each.

| Address | What is there | Cartridges |
|---|---|---|
| $0022 | STIC : unused registers | dig dug ($6E7F), pong ($5218), sdk-1600 movable object demo ($50ED), venture ($5218) |
| $0023 | STIC : unused registers | dig dug ($6E7F), pong ($5218), venture ($5218) |
| $0024 | STIC : unused registers | dig dug ($6E7F), pong ($5218), venture ($5218) |
| $0025 | STIC : unused registers | dig dug ($6E7F), pong ($5218), venture ($5218) |
| $0026 | STIC : unused registers | dig dug ($6E7F), pong ($5218), venture ($5218) |
| $0027 | STIC : unused registers | dig dug ($6E7F), pong ($5218), venture ($5218) |
| $002D | STIC : unused registers | 4-tris 2 ($5BD7), 4-tris ($5A72), dig dug ($6E7F), pong ($5218), sdk-1600 movable object demo ($5310), venture ($5218) |
| $002E | STIC : unused registers | 4-tris 2 ($5BD7), 4-tris ($5A72), dig dug ($6E7F), pong ($5218), sdk-1600 movable object demo ($5310), venture ($5218) |
| $002F | STIC : unused registers | 4-tris 2 ($5BD7), 4-tris ($5A72), dig dug ($6E7F), pong ($5218), sdk-1600 movable object demo ($5310), venture ($5218) |
| $003B | STIC : unused registers | slap shot - super pro hockey ($6215) |
| $0045 | nothing | nhl hockey ($5BAA) |
| $0046 | nothing | sdk-1600 intellicart bankswitching demo ($5106) |
| $004A | nothing | king of the mountain ($173C), sdk-1600 intellicart bankswitched memory test ($574E) |
| $004B | nothing | king of the mountain ($173C), sdk-1600 intellicart bankswitched memory test ($574E) |
| $004C | nothing | armor battle ($5E1C), king of the mountain ($173C) |
| $004D | nothing | armor battle ($5E1C), king of the mountain ($173C), nhl hockey ($5BAA) |
| $004E | nothing | armor battle ($5E1C), king of the mountain ($173C) |
| $004F | nothing | king of the mountain ($173C) |
| $0050 | nothing | king of the mountain ($173C) |
| $0055 | nothing | sdk-1600 intellicart bankswitched spinning world ($50E2) |
| $0059 | nothing | popeye ($6679) |
| $005A | nothing | sdk-1600 intellicart bankswitched memory test ($574E) |
| $005B | nothing | sdk-1600 intellicart bankswitched memory test ($574E) |
| $0063 | nothing | mission x ($6080) |
| $00BB | nothing | carnival ($5540) |
| $00BD | nothing | carnival ($5540) |
| $00C1 | nothing | carnival ($5540) |
| $00C3 | nothing | carnival ($5540) |

## Notes

- The two Intellicart bank switching demos (.rom) stop at once (they need the Intellicart's bank switching, which is not emulated) and write nothing.
- A write counted here may be by one cartridge only : this says nothing writes the others, not how many write these.
