# Enhancements

## 1. Enabling the enhanced system

The enhanced system is enabled by writing the sequence 'I', '5' to the unused STIC register $003F.

Until it is enabled, the ROM areas ($1000-$FFFF, except the GRAM) are write protected.

## 2. CPU

To be completed.

## 3. RAM

When the enhanced system is enabled, the area $2000-$FFFF becomes RAM : it is writeable, and it is cleared. All of it becomes plain RAM, including the GROM ($3000-$37FF), the GRAM ($3800-$3FFF) and the STIC aliases ($4000, $8000, $C000).

So the actual switch has to be done from the scratchpad RAM ($0100-$01EF), which becomes 16 bit. The switch code is in a cartridge which boots the extended system (described later).

The System RAM is extended, so that it runs from $0200 to $0FFF.
