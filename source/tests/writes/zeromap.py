#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      zeromap.py
#       Purpose :   Finds the addresses $0000-$00FF that nothing writes.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       zeromap.py : documents/development/zero.md, the addresses $0000-$00FF no cartridge writes, from the
#       -writemap results in build/writes/writemap (one file per cartridge : address, count,
#       first PC ; each run for 1800 frames, -speed 0 -skip -autoplay, ECS fitted).
#
#       Some cartridges clear $0000-$00FF at the start, a loop writing every address once :
#       found as one PC writing 200 or more of them. A second list leaves those writes out.
#
import collections,os

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../.."))
WORK = os.path.join(ROOT,"build","writes","writemap")

def Area(a):
    if a <= 0x1F: return "STIC : MOB registers"
    if a <= 0x21: return "STIC : display enable / mode"
    if a <= 0x27: return "STIC : unused registers"
    if a <= 0x2C: return "STIC : colour stack and border"
    if a <= 0x2F: return "STIC : unused registers"
    if a <= 0x32: return "STIC : scroll, border extension"
    if a <= 0x3F: return "STIC : unused registers"
    if a <= 0x7F: return "nothing"
    if a <= 0x81: return "Intellivoice"
    if a <= 0xDF: return "nothing"
    if a <= 0xE3: return "ECS UART"
    if a <= 0xEF: return "nothing"
    return "ECS PSG"

def Ranges(addresses):
    out = []
    for a in sorted(addresses):
        if out and a == out[-1][1] + 1 and Area(a) == Area(out[-1][0]):
            out[-1][1] = a
        else:
            out.append([a,a])
    return out

def Table(addresses):
    lines = ["| Addresses | What is there |","|---|---|"]
    for first,last in Ranges(addresses):
        text = "${0:04X}".format(first) if first == last else "${0:04X}-${1:04X}".format(first,last)
        lines.append("| {0} | {1} |".format(text,Area(first)))
    return lines if len(lines) > 2 else ["None."]

def Users():
    """Who writes the addresses where there is nothing, or an unused STIC register (not clearing loops)."""
    lines = ["## Who writes where nothing is used","",
             "Writes (clearing loops left out) to addresses with nothing there or an unused STIC register : "
             "the cartridges, and the first PC (after the write) in each.","",
             "| Address | What is there | Cartridges |","|---|---|---|"]
    for a in range(256):
        if "nothing" not in Area(a) and "unused" not in Area(a):
            continue
        who = ["{0} (${1:04X})".format(os.path.splitext(c)[0],users[c][a][1]) for c in sorted(users) if a in users[c]]
        if who:
            lines.append("| ${0:04X} | {1} | {2} |".format(a,Area(a),", ".join(who)))
    return lines

data = {}
for f in sorted(os.listdir(WORK)):
    d = {}
    for line in open(os.path.join(WORK,f)):
        a,c,pc = line.split()
        d[int(a,16)] = (int(c,16),int(pc,16))
    data[f[:-4]] = d

written,real,clearers,users = set(),set(),[],{}
for cart,d in data.items():
    pcs = collections.Counter(v[1] for v in d.values())
    clearPC = None
    if pcs and pcs.most_common(1)[0][1] >= 200:
        clearPC = pcs.most_common(1)[0][0]
        clearers.append("{0} (${1:04X})".format(os.path.splitext(cart)[0],clearPC))
    for a,(count,pc) in d.items():
        written.add(a)
        if not (pc == clearPC and count == 1):
            real.add(a)
            users.setdefault(cart,{})[a] = (count,pc)

md = ["# Addresses $0000-$00FF not written","",
      "Each of the {0} cartridges was run on the PC for 30 seconds (1800 frames, `-speed 0 -skip -autoplay`, "
      "the ECS fitted unless the cartridge needs its ROM) with `-writemap`, which lists every address in "
      "$0000-$00FF written. `source/tests/writes/zeromap.py` makes this from the results.".format(len(data)),"",
      "## Not written by any cartridge","",
      "{0} of 256 addresses.".format(256 - len(written)),""] + Table(set(range(256)) - written) + ["",
      "## Not written, apart from clearing loops","",
      "{0} cartridges clear $0000-$00FF once at the start, a single loop writing 0 to almost every address : "
      "{1}. Leaving those writes out (one write, from that loop's PC), these {2} addresses are "
      "not written by anything.".format(len(clearers),", ".join(clearers),256 - len(real)),""] + \
      Table(set(range(256)) - real) + [""] + Users() + ["",
      "## Notes","",
      "- A write counted here may be by one cartridge only : this says nothing writes the others, not how "
      "many write these.",""]
open(os.path.join(ROOT,"documents","development","zero.md"),"w").write("\n".join(md))
print("documents/development/zero.md : {0} never written, {1} not written apart from clearing loops".format(256 - len(written),256 - len(real)))
