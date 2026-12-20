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
import os,re,shutil,subprocess,sys,zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0,os.path.join(ROOT,"tools"))
import sdcard

WORK = os.path.join(ROOT,"tools","work","badwrites")
EMULATOR = os.path.join(ROOT,"build","intv")
FRAMES = 1800                                                                   # 30 seconds
HSI = "/usr/lib/mame/hash/intv.hsi"                                             # MAME's, as a test oracle only

#
#       The layouts of raw cartridges, from MAME's hash file (CRC -> extrainfo) : used only here,
#       to write a .cfg beside a copy of the cartridge, so it is not run with the wrong map.
#       Extrainfo : mapper, four ROM segments, RAM, extra. A segment byte is the address's top
#       nibble ($4 is $4800) and the size in 2K words ; the RAM byte is the same.
#
def Layouts():
    table = {}
    if os.path.exists(HSI):
        text = open(HSI).read()
        for crc,body in re.findall(r'<hash crc32="(\w+)"[^>]*>(.*?)</hash>',text,re.S):
            m = re.search(r"<extrainfo>([^<]*)",body)
            if m and len(m.group(1).split()) == 7:
                table[int(crc,16)] = [int(v) for v in m.group(1).split()]
    return table

def Segment(code):
    address = (code >> 4) << 12
    return (0x4800 if address == 0x4000 else address),(code & 15) * 0x800

def Prepare(cart,layouts):
    """A copy of the cartridge in WORK/carts, with a .cfg if MAME's hash file has its layout.
       Returns the copy and a note of the layout used."""
    folder = os.path.join(WORK,"carts")
    os.makedirs(folder,exist_ok = True)
    copy = os.path.join(folder,cart)
    shutil.copyfile(os.path.join(ROMS,cart),copy)
    base,ext = os.path.splitext(copy)
    if os.path.exists(base + ".cfg"):
        os.remove(base + ".cfg")
    if ext not in (".int",".bin"):
        return copy,"own (Intellicart .rom)"
    data = open(copy,"rb").read()
    info = layouts.get(zlib.crc32(data))
    if info is None:
        return copy,"-map 0 (not in MAME's list)"
    lines,p,where = ["[mapping]"],0,[]
    for code in info[1:5]:
        if code == 0:
            continue
        address,size = Segment(code)
        size = min(size,len(data) // 2 - p)
        if size <= 0:
            break
        lines.append("${0:04X} - ${1:04X} = ${2:04X}".format(p,p + size - 1,address))
        where.append("${0:04X}-${1:04X}".format(address,address + size - 1))
        p += size
    if info[5] != 0:
        address,size = Segment(info[5])
        lines += ["[memattr]","${0:04X} - ${1:04X} = RAM 8".format(address,address + size - 1)]
        where.append("RAM ${0:04X}-${1:04X}".format(address,address + size - 1))
    open(base + ".cfg","w").write("\n".join(lines) + "\n")
    note = " ".join(where) + (" (needs the ECS)" if info[0] == 1 else "")
    return copy,note

def Folders():
    carts = [os.path.basename(src) for dest,src in sdcard.Layout() if dest.startswith("carts/")]
    return sdcard.Groups(carts)

def Run(folders):
    os.makedirs(WORK,exist_ok = True)
    layouts = Layouts()
    for folder,carts in Folders():
        if "all" not in folders and folder not in folders:
            continue
        for cart in carts:
            out = os.path.join(WORK,cart + ".txt")
            copy,note = Prepare(cart,layouts)
            open(out + ".map","w").write(note + "\n")
            p = subprocess.run([EMULATOR,"-headless","-fast","-skip","-autoplay","-frames",str(FRAMES),
                                "-cart",copy,"-badwrites",out],
                               cwd = WORK,capture_output = True,text = True,timeout = 300)
            log = (p.stdout + p.stderr).strip().splitlines()
            ended = [l for l in log if "jumped" in l or "exiting" in l]
            with open(out + ".log","w") as f:
                f.write("\n".join(log) + "\n")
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
          "The Intellivoice was fitted (its ROM built in) ; the ECS was not, so ECS addresses count as nothing there.","",
          "The .bin / .int files have no addresses in them. For those in MAME's hash file (`intv.hsi`, used only "
          "by this test, as an oracle) a .cfg with that layout was put beside a copy ; the others were run with "
          "`-map 0` ($5000-$6FFF, $D000-$DFFF, $F000-$FFFF). A cartridge run with the wrong layout shows "
          "writes everywhere, so a few results below may be layout and not the cartridge.","",
          "This is not a test of whether they work : that is stage 15.","",
          "**{0} cartridges run, {1} clean, {2} with bad writes.**".format(len(results),len(results) - len(bad),len(bad)),"",
          "## Summary","",
          "| Cartridge | Addresses | Writes | Where | Layout used |","|---|---|---|---|---|"]
    for cart,entries,note in bad:
        areas = sorted(set(Area(e[0]) for e in entries))
        md.append("| {0} | {1} | {2} | {3} | {4} |".format(cart.replace("|","/"),len(entries),sum(e[2] for e in entries),", ".join(areas),note))
    md += ["","## Notes","",
           "- **ECS probes.** The Super Pro games (Body Slam, Chip Shot, Deep Pockets, Pole Position, Spiker!, "
           "Stadium Mud Buggies, Super Pro Decathlon) and Tetris write once to each of 190 addresses across $0040-$00FF : "
           "the same routine looking for the ECS (its UART at $00E0 and PSG at $00F0). The Song Players, 4-Tris and "
           "the Movable Object demo write to the ECS PSG at $00F0-$00FF. These will be real once the ECS is fitted (stage 13).",
           "- **$4000-$4FFF** : nothing there without the ECS (its RAM is at $4000) ; Scooby Doo, Melody Blaster, "
           "Mr. Basic and the World Series games write there. World Series Major League Baseball needs the ECS.",
           "- **$0360-$0FFF** : a handful of writes just past the 16 bit RAM, in many games (Dracula, Dragonfire, "
           "Fathom, Ice Trek, Safecracker, Swords and Serpents, Tropical Trouble, White Water!, Venture, River Raid ...) : "
           "most likely a table or clear loop overrunning the RAM by a little. Harmless on the console.",
           "- **Probably the layout, not the cartridge** : the Intellicart .bin demos (their .rom copies, which carry "
           "their own layout, are clean), Minotaur v1.1.bin, IntyOS, Game Factory and the ROM checksummer are not in "
           "MAME's list and have no .cfg, so ran with `-map 0`. They write to cartridge space that is RAM, or ROM at "
           "another address, on the cartridge they were made for.",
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
