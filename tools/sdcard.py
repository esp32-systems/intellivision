#!/usr/bin/env python3
#
#       sdcard.py : the storage (SD card) layout, from roms/ :
#
#           /exec.bin, /grom.bin    the Exec and GROM (the loader's defaults)
#           /system/                the other system ROMs (Intellivoice BIOS, ECS, Sears)
#           /carts/<A-Bo>/...       the cartridges, in alphabetical groups of about 20
#
#       sdcard.py show              print the layout
#       sdcard.py local <dir>       make it in a directory (the runtime's -storage)
#       sdcard.py board [--port p]  upload it with control.py (the board ; -r : the runtime)
#
import os,shutil,sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROMS = os.path.join(ROOT,"roms")
TARGET = 15                                                                     # Cartridges in a folder,
LIMIT = 26                                                                      # at most.

SYSTEM = {                                                                      # name in roms/ : where it goes
    "Executive ROM, The (1978) (Mattel).int":"exec.bin",
    "GROM, The (1978) (General Instruments) [!].int":"grom.bin",
    "IntelliVoice BIOS (1981) (Mattel).int":"system/IntelliVoice BIOS (1981) (Mattel).int",
    "Entertainment Computer System EXEC-BASIC (1978) (Mattel) [!].int":"system/Entertainment Computer System EXEC-BASIC (1978) (Mattel) [!].int",
    "Sears Super Video Arcade BIOS (1978) (Sears) [!].int":"system/Sears Super Video Arcade BIOS (1978) (Sears) [!].int",
}

def Key(name):
    return name.upper()

def Prefix(name,n):
    p = "".join(c for c in name if c.isalnum())[:n]
    return p[:1].upper() + p[1:].lower()

def Groups(names):
    """The cartridges in alphabetical groups of TARGET to LIMIT : each split where the
    names on either side differ soonest (a change of first letter if there is one)."""
    def Split(a,b):                                                             # Letters that tell a and b apart
        n = 1
        while n < 8 and Prefix(a,n) == Prefix(b,n):
            n += 1
        return n
    names = sorted(names,key = Key)
    best = {len(names):(0,None)}                                                # From k to the end : the least cost,
    for k in range(len(names) - 1,-1,-1):                                       # and where its first group ends.
        options = []
        for end in range(k + TARGET,k + LIMIT + 1):
            if end > len(names) or end not in best:
                continue
            cost = 0 if end == len(names) else Split(names[end-1],names[end]) ** 2
            options.append((cost + best[end][0],end))
        if len(names) - k <= LIMIT and len(names) - k < TARGET:                 # (The last, if it is small.)
            options.append((0,len(names)))
        if options:
            best[k] = min(options)
    groups,start = [],0
    while start < len(names):
        end = best[start][1]
        groups.append(names[start:end])
        start = end
    out = []
    for i,g in enumerate(groups):                                               # Named by the first and the last,
        left = Split(groups[i-1][-1],g[0]) if i > 0 else 1                     # with as many letters as tell them
        right = Split(g[-1],groups[i+1][0]) if i + 1 < len(groups) else 1      # from the folders either side.
        a,b = Prefix(g[0],left),Prefix(g[-1],right)
        out.append((a if a == b else a + "-" + b,g))
    return out

def Layout():
    """[(path on the storage, file in roms/)]"""
    files = sorted(f for f in os.listdir(ROMS) if os.path.splitext(f)[1].lower() in (".int",".bin",".rom",".cfg"))
    out = [(dest,src) for src,dest in SYSTEM.items()]
    carts = [f for f in files if f not in SYSTEM and not f.lower().endswith(".cfg")]
    for folder,group in Groups(carts):
        for f in group:
            out.append(("carts/{0}/{1}".format(folder,f),f))
            cfg = os.path.splitext(f)[0] + ".cfg"
            if cfg in files:
                out.append(("carts/{0}/{1}".format(folder,cfg),cfg))
    return out

def Main():
    if len(sys.argv) < 2 or sys.argv[1] not in ("show","local","board"):
        print(__doc__ or "sdcard.py show | local <dir> | board [--port p | -r]")
        return
    layout = Layout()
    if sys.argv[1] == "show":
        folders = {}
        for dest,_ in layout:
            folders.setdefault(os.path.dirname(dest),0)
            folders[os.path.dirname(dest)] += 1
        for f in sorted(folders):
            print("{0:4} {1}".format(folders[f],f or "/"))
        print("{0} files".format(len(layout)))
    elif sys.argv[1] == "local":
        target = sys.argv[2]
        for dest,src in layout:
            path = os.path.join(target,dest)
            os.makedirs(os.path.dirname(path),exist_ok = True)
            shutil.copyfile(os.path.join(ROMS,src),path)
        print("{0} files in {1}".format(len(layout),target))
    else:
        sys.path.insert(0,os.path.join(ROOT,"machine","scripts"))
        import control
        port = control.DEFAULT_PORT
        if "-r" in sys.argv:
            port = control.RUNTIME_PORT
        if "--port" in sys.argv:
            port = sys.argv[sys.argv.index("--port") + 1]
        link = control.Link(port)
        storage = control.Storage(link)
        try:
            made = set()
            for dest,src in layout:
                parts = dest.split("/")[:-1]
                for i in range(1,len(parts) + 1):                               # Its directories.
                    d = "/".join(parts[:i])
                    if d not in made:
                        try:
                            storage.MakeDirectory(d)
                        except control.ControlError:
                            pass                                                # (There already.)
                        made.add(d)
                storage.WriteAll(dest,open(os.path.join(ROMS,src),"rb").read())
                print(dest)
        finally:
            link.Close()

if __name__ == "__main__":
    Main()
