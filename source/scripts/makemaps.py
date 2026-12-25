#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      makemaps.py
#       Purpose :   Makes intv_maps.c, the layouts of cartridges.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       It is the layouts of raw cartridges (.bin / .int,
#       which have no addresses in them) by the CRC-32 of the whole file. Only cartridges that
#       do not use the default layout ($5000-$6FFF, $D000-$DFFF, $F000-$FFFF) are listed.
#
#       The facts come from MAME's hash file intv.hsi (CC0 licensed data : the CRC and a byte
#       per ROM segment, the address's top nibble ($4 meaning $4800) and the size in 2K words,
#       and one for RAM), and from its software lists for the few it does not cover (EXTRA).
#
#       A layout is a list of items, the file's words used in order :
#           5000+2000       ROM : 0x2000 words at $5000
#           F000+1000p1     ROM : page 1 of the segment at $F000 (ECS style page switching)
#           r8800+0800      8 bit RAM : 0x800 words at $8800 (uses none of the file)
#           noecs           the ECS hardware is not fitted for it : it needs the ECS's ROM,
#                           which is never used (MAME's ECS titles : its hash file's last
#                           field 1, but not the homebrew Song Players, which only use the
#                           ECS's PSG)
#
import os,re,sys

TARGET = os.path.join(os.path.dirname(os.path.abspath(__file__)),"../components/intellivision/src/intv_maps.c")
HSI = "/usr/lib/mame/hash/intv.hsi"
DEFAULT = "5000+2000 D000+1000 F000+1000"

#
#       From MAME's software lists (intvecs.xml), checked against the cartridges by CRC of each piece.
#
EXTRA = {
    0xc2063c08:("World Series Major League Baseball","5000+2000 D000+2000 F000+1000 F000+1000p1 noecs"),
    0xa12c27e1:("World Series Major League Baseball (2)","5000+2000 D000+2000 F000+1000 F000+1000p1 noecs"),
    0xce8fc699:("Game Factory","5000+2000 9000+2000 r8800+0800 noecs"),
    0xe5d1a8d2:("Number Jumble",DEFAULT + " noecs"),
}

def Segment(code):
    address = (code >> 4) << 12
    return (0x4800 if address == 0x4000 else address),(code & 15) * 0x800

def FromHsi():
    table = {}
    text = open(HSI).read()
    for crc,name,body in re.findall(r'<hash crc32="(\w+)" name="([^"]*)">(.*?)</hash>',text,re.S):
        m = re.search(r"<extrainfo>([^<]*)",body)
        if m is None or len(m.group(1).split()) != 7:
            continue
        v = [int(x) for x in m.group(1).split()]
        items = []
        for code in v[1:5]:
            if code != 0:
                a,n = Segment(code)
                items.append("{0:04X}+{1:04X}".format(a,n))
        if v[5] != 0:
            a,n = Segment(v[5])
            items.append("r{0:04X}+{1:04X}".format(a,n))
        layout = " ".join(items)
        if v[6] == 1 and not name.startswith("Song Player"):                    # Needs the ECS's ROM.
            layout += " noecs"
        if layout != DEFAULT:
            table[int(crc,16)] = (name,layout)
    return table

table = FromHsi()
table.update(EXTRA)
out = ["// *******************************************************************************************",
       "//",
       "//      intv_maps.c : raw cartridge layouts by CRC-32, made by source/scripts/makemaps.py : do not edit.",
       "//      Items : AAAA+NNNN (ROM, NNNN words at AAAA), with pN (page N), rAAAA+NNNN (8 bit RAM),",
       "//      noecs (no ECS hardware : it needs the ECS ROM, which is not used).",
       "//",
       "// *******************************************************************************************",
       "",
       "#include <stdint.h>",
       "#include <stddef.h>",
       "",
       "const struct { uint32_t crc;const char *layout; } cartMaps[] = {"]
for crc in sorted(table):
    name,layout = table[crc]
    out.append('    {{ 0x{0:08X},"{1}" }},{2}// {3}'.format(crc,layout," " * max(1,40 - len(layout)),name))
out += ["    { 0,NULL }","};",""]
open(TARGET,"w").write("\n".join(out))
print("intv_maps.c : {0} layouts".format(len(table)))
