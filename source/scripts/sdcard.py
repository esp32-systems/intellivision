#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      sdcard.py
#       Purpose :   Lays out the SD card : the ROMs, and the cartridges in folders by letter.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#           /roms/intv/             the ROMs, from build/roms/intv (getroms.py)
#           /carts/<a-c>/...        the cartridges in disks/carts, in folders of whole first letters (about 20 each)
#
#       sdcard.py show              print the layout
#       sdcard.py local <dir>       make it in a directory (the runtime's -storage)
#       sdcard.py board [--port p]  upload it with control.py (the board ; -r : the runtime)
#
import os,shutil,sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ROMS = os.path.join(ROOT,"build","roms","intv")
CARTS = os.path.join(ROOT,"disks","carts")
TARGET = 20                                                                     # Cartridges in a folder,
LIMIT = 40                                                                      # at most.

def Letter(name):
    """The letter a name is filed under : its first, a for a digit or anything else."""
    c = name[:1].lower()
    return c if "a" <= c <= "z" else "a"

def Groups(names):
    """The cartridges in folders of whole first letters (a-c, d, e-g ...), the sizes as near
    TARGET as they can be : [(folder,[names])]"""
    letters = sorted(set(Letter(n) for n in names))
    count = {c:sum(1 for n in names if Letter(n) == c) for c in letters}
    best = {len(letters):(0,None)}                                              # From letter k on : the least cost,
    for k in range(len(letters) - 1,-1,-1):                                     # and where its first folder ends.
        options,size = [],0
        for end in range(k + 1,len(letters) + 1):
            size += count[letters[end-1]]
            options.append(((size - TARGET) ** 2 + best[end][0],end))
            if size >= LIMIT:
                break
        best[k] = min(options)
    out,start = [],0
    while start < len(letters):
        end = best[start][1]
        a,b = letters[start],letters[end-1]
        group = sorted((n for n in names if a <= Letter(n) <= b),key = str.lower)
        out.append((a if a == b else a + "-" + b,group))
        start = end
    return out

def Layout():
    """[(path on the storage, file)]"""
    out = [("roms/intv/" + f,os.path.join(ROMS,f)) for f in (sorted(os.listdir(ROMS)) if os.path.isdir(ROMS) else [])]
    files = {}
    for base,_,names in os.walk(CARTS):
        files.update({ n:os.path.join(base,n) for n in names if os.path.splitext(n)[1].lower() in (".int",".bin",".rom") })
    for folder,group in Groups(sorted(files)):
        out += [("carts/{0}/{1}".format(folder,f),files[f]) for f in group]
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
            shutil.copyfile(src,path)
        print("{0} files in {1}".format(len(layout),target))
    else:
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
                storage.WriteAll(dest,open(src,"rb").read())
                print(dest)
        finally:
            link.Close()

if __name__ == "__main__":
    Main()
