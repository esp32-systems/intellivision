# STIC

`source/components/stic`

The AY-3-8900-1, which makes the picture and keeps the time. `development/hardware.md` has its registers.

## A frame

14,934 cycles of the CPU. It starts with the interrupt.

| Cycles | |
| --- | --- |
| 0 - 2000 | The CPU can use its registers, GROM and GRAM. Writing $0020 asks for the picture |
| 2000 - 3790 | GROM and GRAM only |
| 3790 on | 12 rows of cards, 912 cycles apart. The CPU is stopped for 110 while each is fetched |

If $0020 wasn't written, there is no picture, and everything can be used all the time.

## The picture

It is 176 x 224 : the 160 x 96 picture and an 8 pixel border, with each row as two half lines, as a moving object's rows can be half as high as a card's.

The background is drawn a row at a time, and the moving objects at the end. **A frame that won't be shown isn't drawn** (`STICSetDrawing`), but its collisions are always worked out, as games use them.
