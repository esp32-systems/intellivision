include ../../environment/system.make
APPNAME = intv
#
#		The ROMs, from intv4/roms. CART is the cartridge, e.g. make run CART="brickout!.int"
#
ROMS = $(realpath $(ROOTDIR)../roms)
CART = brickout!.int
RUNARGS = -exec "$(ROMS)/executive rom, the.int" -grom "$(ROMS)/grom, the.int" -cart "$(ROMS)/$(CART)"
include $(BUILDENVDIR)board.make
