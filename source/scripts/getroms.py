#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getroms.py
#       Purpose :   Finds the Intellivision's ROMs in your files.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getroms.py <directory or .zip> [...]
#
#       The Exec, the GROM and the Intellivoice's ROM are looked for in what you have, and in zip files, by
#       their SHA-256, whatever they are called. They are put in build/roms/intv with their right names, where
#       the PC's emulator looks as well as in /roms/intv on its storage. "control.py roms" sends them from there
#       to the SD card. Nothing is downloaded : they are Mattel's. See documents/roms.md.
#
import hashlib,os,sys,zipfile

TARGET = os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../build/roms/intv")
ROMS = {                                                                        # Bytes, and SHA-256
    "exec.bin":(8192,"1aeb614856beba95463166daf09304b414d5617d3f37d221724b3337fc4b2722"),
    "grom.bin":(2048,"a80b6841182547d08635ad30a6af71441c4c9eed9391b3dd22feb30d8e50cc85"),
    "voice.bin":(2048,"dabade432af1523f43029057071ca8c1ed3604498c784603e8733023382ad7a5"),
}

def Files(source):                                                              # (where, size, a function to read it) of each
    if os.path.isfile(source): paths = [source]
    else: paths = [os.path.join(base,name) for base,_,names in os.walk(source) for name in sorted(names)]
    for path in paths:
        if path.lower().endswith(".zip") and zipfile.is_zipfile(path):
            with zipfile.ZipFile(path) as z:
                for info in z.infolist(): yield path + " : " + info.filename,info.file_size,lambda: z.read(info)
        else: yield path,os.path.getsize(path),lambda: open(path,"rb").read()

def Main(sources):
    wanted = { (size,sha):name for name,(size,sha) in ROMS.items() }
    sizes = { size for size,_ in ROMS.values() }
    found = set()
    def Keep(data,where):
        name = wanted.get((len(data),hashlib.sha256(data).hexdigest()))
        if name is None or name in found: return
        os.makedirs(TARGET,exist_ok = True)
        with open(os.path.join(TARGET,name),"wb") as f: f.write(data)
        found.add(name);print("{0} : {1}".format(name,where))
    for source in sources + ([TARGET] if os.path.isdir(TARGET) else []):
        for where,size,read in Files(source):
            if size in sizes: Keep(read(),where)
    missing = [name for name in ROMS if name not in found]
    if missing: print("Not found : " + ", ".join(missing))
    if "exec.bin" not in found or "grom.bin" not in found: sys.exit("The Intellivision needs exec.bin and grom.bin")
    print("{0} ROMs, in {1}".format(len(found),os.path.normpath(TARGET)))

if __name__ == "__main__": Main(sys.argv[1:])
