#!/usr/bin/env python3
#
#       badwrites.py : stage 12. Each cartridge is run on the PC for 30 seconds of emulated
#       time, flat out, past the title (-skip), with the controls pressed (-autoplay), and
#       its writes to nothing or to ROM listed (-badwrites).
#
#       badwrites.py run <folder>...    run the cartridges of those card folders (sdcard.py's
#                                       groups : a-b, c-d ...), or "all" ; prints each name
#       badwrites.py report             documents/badwrites.md, from the results so far
#
import os,re,subprocess,sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0,os.path.join(ROOT,"tools"))
import sdcard

WORK = os.path.join(ROOT,"tools","work","badwrites")
EMULATOR = os.path.join(ROOT,"build","intv")
FRAMES = 1800                                                                   # 30 seconds

def Folders():
    carts = [os.path.basename(src) for dest,src in sdcard.Layout() if dest.startswith("carts/")]
    return sdcard.Groups(carts)

def Run(folders):
    os.makedirs(WORK,exist_ok = True)
    for folder,carts in Folders():
        if "all" not in folders and folder not in folders:
            continue
        for cart in carts:
            out = os.path.join(WORK,cart + ".txt")
            p = subprocess.run([EMULATOR,"-headless","-fast","-skip","-autoplay","-frames",str(FRAMES),
                                "-cart",os.path.join(ROMS,cart),"-badwrites",out],
                               cwd = WORK,capture_output = True,text = True,timeout = 300)
            log = (p.stdout + p.stderr).strip().splitlines()
            ended = [l for l in log if "jumped" in l or "exiting" in l]
            with open(out + ".log","w") as f:
                f.write("\n".join(log) + "\n")
            m = [l for l in log if "Cartridge CRC" in l]
            note = m[0].split(" : ",1)[1].strip() if m else "own (Intellicart .rom)"
            open(out + ".map","w").write(note + "\n")
            if not os.path.exists(out):
                open(out,"w").close()
            n = sum(1 for _ in open(out))
            print("{0:<10} {1:<60} {2}".format(folder,cart,"{0} addresses".format(n) if n else "clean"),flush = True)

ROMS = os.path.join(ROOT,"roms")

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
                entries.append((int(w[0],16),w[1],int(w[2],16),int(w[3],16),int(w[4],16)))
            log = open(out + ".log").read() if os.path.exists(out + ".log") else ""
            note = open(out + ".map").read().strip() if os.path.exists(out + ".map") else "?"
            results.append((cart,entries,note))
    bad = [r for r in results if r[1]]
    kinds = {"none":"nothing there","rom":"cartridge ROM","exec":"Exec ROM","grom":"GROM"}
    md = ["# Bad writes","",
          "Stage 12. Each cartridge was run on the PC for {0} frames (30 seconds of emulated time), "
          "flat out, past the title screen (`-skip`), with the controls pressed in a fixed pattern "
          "(`-autoplay` : keypad 1 and Enter for the first 20 seconds, then the disc, the buttons and keys). "
          "Every write to an address with nothing there, or to ROM (the Exec, the GROM or the cartridge), "
          "was recorded (`-badwrites`). Writes to the GRAM aliases ($7800, $B800, $F800 ...) are not counted : "
          "they are real GRAM writes.".format(FRAMES),"",
          "The Intellivoice was fitted (its ROM built in), and the ECS hardware (the default : its second PSG "
          "at $00F0-$00FF, UART at $00E0-$00E3, 2K RAM at $4000-$47FF, page switching ; not its ROM).","",
          "The .bin / .int files have no addresses in them : the emulator finds each one's layout by the CRC "
          "of the file (cartmaps.c) ; one it does not know goes at $5000-$6FFF, $D000-$DFFF, $F000-$FFFF. "
          "A cartridge run with the wrong layout shows writes everywhere, so a few results below may be "
          "the layout and not the cartridge.","",
          "This is not a test of whether they work : that is stage 15.","",
          "**{0} cartridges run, {1} clean, {2} with bad writes.**".format(len(results),len(results) - len(bad),len(bad)),"",
          "## Summary","",
          "| Cartridge | Addresses | Writes | Where | Layout used |","|---|---|---|---|---|"]
    for cart,entries,note in bad:
        areas = sorted(set(Area(e[0]) for e in entries))
        md.append("| {0} | {1} | {2} | {3} | {4} |".format(cart.replace("|","/"),len(entries),sum(e[2] for e in entries),", ".join(areas),note))
    md += ["","## Notes","",
           "- **Clearing $0040-$00FF.** The Super Pro games (Body Slam, Chip Shot, Deep Pockets, Pole Position, "
           "Spiker!, Stadium Mud Buggies, Super Pro Decathlon) and Tetris write 0 once to each address from $0040 "
           "to $00EF, missing out the Intellivoice ($0080-$0081) and the ECS's UART ($00E0-$00E3) : 170 writes "
           "to addresses with nothing there. Harmless.",
           "- **$0360-$0FFF** : a handful of writes just past the 16 bit RAM, in many games (Dracula, Dragonfire, "
           "Fathom, Ice Trek, Safecracker, Swords and Serpents, Tropical Trouble, White Water!, Venture, River Raid ...) : "
           "most likely a table or clear loop overrunning the RAM by a little. Harmless on the console.",
           "- **Probably the layout, not the cartridge** : the Intellicart .bin demos (their .rom copies, which carry "
           "their own layout, are clean), Minotaur v1.1.bin and IntyOS are not in the layout table, so ran with the "
           "default layout. They write to cartridge space that is RAM, or ROM at another address, on the cartridge "
           "they were made for.",
           "- **World Series Major League Baseball** needs the ECS's ROM, which is not used, so it does not get "
           "going (a black screen) : its result means little.",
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
    md += ["## Clean",""," , ".join(r[0] for r in results if not r[1]),""]
    open(os.path.join(ROOT,"documents","badwrites.md"),"w").write("\n".join(md))
    print("documents/badwrites.md : {0} run, {1} with bad writes".format(len(results),len(bad)))

if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "run":
        Run(sys.argv[2:])
    elif len(sys.argv) >= 2 and sys.argv[1] == "report":
        Report()
    else:
        print("badwrites.py run <folder>... | all ; badwrites.py report")
