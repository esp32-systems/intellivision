include ../../environment/system.make
APPNAME = intv
#
#		The ROMs, from intv4/roms. CART is the cartridge, e.g. make run CART="Brickout! (1981) (Mattel).int"
#
ROMS = $(realpath $(ROOTDIR)../roms)
CART = Brickout! (1981) (Mattel).int
RUNARGS = -exec "$(ROMS)/Executive ROM, The (1978) (Mattel).int" -grom "$(ROMS)/GROM, The (1978) (General Instruments) [!].int" -cart "$(ROMS)/$(CART)"
include $(BUILDENVDIR)board.make
