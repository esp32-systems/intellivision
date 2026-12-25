# Limits

What isn't emulated, or isn't exactly.

- **The ECS's ROM is never used**, by the owner's choice. Titles that need it (World Series Major League Baseball, Melody Blaster, Mind Strike!, The Jetsons, Scooby Doo, Mr. Basic, Number Jumble, Game Factory) are run without the ECS's hardware, and most of them don't work.
- **The ECS's cassette and printer** : its UART is there, but nothing is on the other end.
- **The Intellicart's page switching** isn't emulated. Its `.rom` files are read, for the addresses in them.
- **A cartridge whose layout isn't known** goes at $5000, $D000 and $F000, which may be wrong for it.
- **The picture is NTSC's**, 59.92 frames a second. There is no PAL version.
- **A row of the picture is drawn at once**, when the STIC fetches it, and the moving objects at the end of the picture. A program can't see the difference, as it can't use the STIC then.
- **The processor's timing** is the documented one, checked against jzIntv. MAME's runs about 8% more instructions a frame.
- **The colours** are a published set, not measured.
- **The right controller's keypad** can only be worked by `control.py`, but for Enter, which gamepad 2 has.
- **When it is late**, it doesn't draw every frame.
