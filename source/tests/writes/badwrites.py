#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      badwrites.py
#       Purpose :   Finds cartridges that write to nothing, or to ROM.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       badwrites.py : each cartridge is run on the PC for 30 seconds of emulated
#       time, flat out, past the title (-skip), with the controls pressed (-autoplay), and
#       its writes to nothing or to ROM listed (-badwrites).
#
#       badwrites.py run <folder>...    run the cartridges of those card folders (sdcard.py's
#                                       groups : a-b, c-d ...), or "all" ; prints each name
#       badwrites.py report             documents/development/badwrites.md, from the results so far
#
import os,subprocess,sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../.."))
sys.path.insert(0,os.path.join(ROOT,"source","scripts"))
import sdcard

WORK = os.path.join(ROOT,"build","writes","badwrites")
MAPS = os.path.join(ROOT,"build","writes","writemap")                           # For zeromap.py
EMULATOR = os.path.join(ROOT,"build","intv")
FRAMES = 1800                                                                   # 30 seconds

files = {}                                                                      # Name -> where it is

def Folders():
    files.update({ os.path.basename(src):src for dest,src in sdcard.Layout() if dest.startswith("carts/") })
    return sdcard.Groups(sorted(files))

def RunOne(cart):                                                               # -> how many addresses
    out = os.path.join(WORK,cart + ".txt")
    p = subprocess.run([EMULATOR,"-headless","-storage",WORK,"-speed","0","-skip","-autoplay","-frames",str(FRAMES),"-cart",files[cart],
                        "-badwrites",out,"-writemap",os.path.join(MAPS,cart + ".txt")],capture_output = True,text = True,timeout = 300)
    m = [l for l in (p.stdout + p.stderr).splitlines() if "Cartridge CRC" in l]
    with open(out + ".map","w") as f:
        f.write((m[0].split(" : ",1)[1].strip() if m else "own (Intellicart .rom)") + "\n")
    return sum(1 for l in open(out))

def Run(folders):
    os.makedirs(WORK,exist_ok = True);os.makedirs(MAPS,exist_ok = True)
    jobs = [(folder,cart) for folder,carts in Folders() for cart in carts if "all" in folders or folder in folders]
    with ThreadPoolExecutor(8) as pool:
        for (folder,cart),n in zip(jobs,pool.map(lambda j: RunOne(j[1]),jobs)):
            print("{0:<10} {1:<60} {2}".format(folder,cart,"{0} addresses".format(n) if n else "clean"),flush = True)

#
#       What is at an address, for the report.
#
def Area(a):
    if a < 0x0040: return "STIC"
    if a < 0x0080: return "unused ($0040-$007F)"
    if a < 0x0100:
        if a <= 0x0081: return "Intellivoice"
        if 0x00E0 <= a <= 0x00E3: return "ECS UART ($00E0-$00E3)"
        if a >= 0x00F0: return "ECS PSG ($00F0-$00FF)"
        return "unused ($0082-$00FF)"
    if a < 0x0200: return "8 bit RAM / PSG"
    if a < 0x0360: return "16 bit RAM"
    if a < 0x1000: return "unused ($0360-$0FFF)"
    if a < 0x2000: return "Exec ROM"
    if a < 0x3000: return "ECS ROM area ($2000-$2FFF)"
    if a < 0x3800: return "GROM"
    if a < 0x4000: return "GRAM"
    if a < 0x5000: return "$4000-$4FFF (ECS RAM / cartridge)"
    return "cartridge area ${0:X}xxx".format(a >> 12)

def Ranges(entries):
    """Runs of consecutive addresses with the same area : (first, last, kind, count, pc, data)."""
    runs = []
    for a,kind,count,pc,data in entries:
        if runs and a == runs[-1][1] + 1 and Area(a) == Area(runs[-1][0]) and kind == runs[-1][2]:
            r = runs[-1]
            runs[-1] = (r[0],a,kind,r[3] + count,r[4],r[5])
        else:
            runs.append((a,a,kind,count,pc,data))
    return runs

def Report():
    results = []
    for folder,carts in Folders():
        for cart in carts:
            out = os.path.join(WORK,cart + ".txt")
            if not os.path.exists(out):
                continue
            entries = []
            for line in open(out):
                w = line.split()
                if int(w[0],16) >= 0x1000:                                      # Below $1000 : not reported.
                    entries.append((int(w[0],16),w[1],int(w[2],16),int(w[3],16),int(w[4],16)))
            note = open(out + ".map").read().strip() if os.path.exists(out + ".map") else "?"
            results.append((cart,entries,note))
    bad = [r for r in results if r[1]]
    kinds = {"none":"nothing there","rom":"cartridge ROM","exec":"Exec ROM","grom":"GROM"}
    md = ["# Bad writes","",
          "Each cartridge was run on the PC for {0} frames (30 seconds of emulated time), "
          "flat out, past the title screen (`-skip`), with the controls pressed in a fixed pattern "
          "(`-autoplay` : keypad 1 and Enter for the first 20 seconds, then the disc, the buttons and keys). "
          "Every write to an address with nothing there, or to ROM (the Exec, the GROM or the cartridge), "
          "was recorded (`-badwrites`). Writes to the GRAM aliases ($7800, $B800, $F800 ...) are not counted : "
          "they are real GRAM writes. Writes below $1000 are not reported.".format(FRAMES),"",
          "The Intellivoice was fitted and the ECS hardware (the default : its second PSG "
          "at $00F0-$00FF, UART at $00E0-$00E3, 2K RAM at $4000-$47FF, page switching ; not its ROM).","",
          "The .bin / .int files have no addresses in them : the emulator finds each one's layout by the CRC "
          "of the file (intv_maps.c) ; one it does not know goes at $5000-$6FFF, $D000-$DFFF, $F000-$FFFF. "
          "A cartridge run with the wrong layout shows writes everywhere, so a few results below may be "
          "the layout and not the cartridge.","",
          "This is not a test of whether they work.","",
          "**{0} cartridges run, {1} clean, {2} with bad writes.**".format(len(results),len(results) - len(bad),len(bad)),"",
          "## Summary","",
          "| Cartridge | Addresses | Writes | Where | Layout used |","|---|---|---|---|---|"]
    for cart,entries,note in bad:
        areas = sorted(set(Area(e[0]) for e in entries))
        md.append("| {0} | {1} | {2} | {3} | {4} |".format(cart.replace("|","/"),len(entries),sum(e[2] for e in entries),", ".join(areas),note))
    md += ["","## Notes","",
           "- **Probably the layout, not the cartridge** : the Intellicart memory test .bin, Minotaur v1.1.bin and IntyOS are not in the layout table, so ran with the "
           "default layout. They write to cartridge space that is RAM, or ROM at another address, on the cartridge "
           "they were made for.",
           "- **ECS titles** (World Series Major League Baseball, Melody Blaster, Mind Strike!, The Jetsons, "
           "Scooby Doo, Mr. Basic, Number Jumble, Game Factory) need the ECS's ROM, which is not used : the layout "
           "table marks them noecs, so they run on a console with no ECS hardware, and may not get going.",
           "- **B-17 Bomber** writes to the Exec ROM ($1000-$102E, about 1300 writes from $5429 / $543E) : a "
           "real write to ROM, ignored by the console.",
           "","## Details","",
           "Each run of addresses : what is there, how many writes, the first one's PC (the instruction after it) and data.",""]
    for cart,entries,note in bad:
        md.append("### " + cart)
        md.append("")
        md.append("| Addresses | Area | Mapped as | Writes | First PC | First data |")
        md.append("|---|---|---|---|---|---|")
        for first,last,kind,count,pc,data in Ranges(entries):
            addr = "${0:04X}".format(first) if first == last else "${0:04X}-${1:04X}".format(first,last)
            md.append("| {0} | {1} | {2} | {3} | ${4:04X} | ${5:04X} |".format(addr,Area(first),kinds.get(kind,kind),count,pc,data))
        md.append("")
    open(os.path.join(ROOT,"documents","development","badwrites.md"),"w").write("\n".join(md))
    print("documents/development/badwrites.md : {0} run, {1} with bad writes".format(len(results),len(bad)))

if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "run":
        Run(sys.argv[2:])
    elif len(sys.argv) >= 2 and sys.argv[1] == "report":
        Report()
    else:
        print("badwrites.py run <folder>... | all ; badwrites.py report")
