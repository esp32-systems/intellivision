#!/usr/bin/env python3
#
#       makebuiltin.py : machine/apps/intv/builtin.c, the ROMs built into the emulator (used
#       when the storage has no exec.bin / grom.bin / voice.bin), from roms/. Run it again if they change.
#
import os,zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROMS = [ ("builtinExec","executive rom, the.int",8192,"The Executive ROM"),
         ("builtinGrom","grom, the.int",2048,"The Graphics ROM (GROM)"),
         ("builtinVoice","voice.bin",2048,"The Intellivoice ROM (SP0256-012)") ]

out = ["// *******************************************************************************************",
       "//",
       "//      builtin.c : the built in ROMs, made by tools/makebuiltin.py from roms/ : do not edit.",
       "//",
       "// *******************************************************************************************",
       "",
       "#include <stdint.h>",""]
for name,file,size,text in ROMS:
    data = open(os.path.join(ROOT,"roms",file),"rb").read()
    assert len(data) == size,"{0} is {1} bytes, not {2}".format(file,len(data),size)
    out.append("// {0} : roms/{1}, {2} bytes, CRC32 {3:08x}".format(text,file,size,zlib.crc32(data)))
    out.append("const uint32_t {0}Size = {1};".format(name,size))
    out.append("const uint8_t {0}[{1}] = {{".format(name,size))
    for i in range(0,size,16):
        out.append("    " + ",".join("0x{0:02X}".format(b) for b in data[i:i+16]) + ",")
    out.append("};")
    out.append("")
open(os.path.join(ROOT,"machine","apps","intv","builtin.c"),"w").write("\n".join(out))
print("machine/apps/intv/builtin.c written")
