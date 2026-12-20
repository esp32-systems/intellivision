// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      loader.c
//      Purpose :   Loading the Exec, the GROM and the cartridge, before the CPU starts.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Files are read from the storage (the SD card on the board, a directory on the PC ;
//      a full path on the PC is used as it is).
//
//      -exec <file>    The Exec : 4096 words, big endian, at $1000. Default exec.bin.
//      -grom <file>    The GROM : 2048 bytes. Default grom.bin.
//      -cart <file>    The cartridge. Default cart.rom, cart.bin or cart.int, the first there is.
//
//      Cartridges :
//
//      .rom            The Intellicart format : $A8, the number of segments, its complement ;
//                      each segment is the first and last 256 word page, the words (big
//                      endian) and a CRC ; then tables that are not used here.
//      .bin / .int     Words, big endian, with no addresses. The CRC-32 of the file finds its
//                      layout in cartMaps (cartmaps.c, made by tools/makemaps.py) ; one not
//                      there goes at $5000-$6FFF, $D000-$DFFF, $F000-$FFFF.
//
// *******************************************************************************************

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

#include "intv.h"
#include "machine.h"

#define MAX_FILE_WORDS  (0x10000)

PSRAM_DATA static uint8_t fileData[MAX_FILE_WORDS * 2];                                        // A file read in.

// *******************************************************************************************
//
//                                          Files
//
// *******************************************************************************************

/**
 * @brief      Read a whole file into fileData.
 *
 * @param[in]  fileName  The file
 *
 * @return     Bytes read, -1 if it can't be opened.
 */
static int32_t ReadFile(const char *fileName) {
    char name[FS_MAXFILENAMESIZE+1];
    snprintf(name,sizeof(name),"%s",fileName);
    int32_t handle = FSOpen(name);
    if (handle < 0) return -1;
    int32_t total = 0,count;
    while (total < (int32_t)sizeof(fileData) &&
           (count = FSRead(handle,fileData + total,sizeof(fileData) - total)) > 0) total += count;
    FSClose(handle);
    return total;
}

/**
 * @return     The n'th big endian word of fileData.
 */
static inline uint16_t Word(int32_t n) {
    return (fileData[n * 2] << 8) | fileData[n * 2 + 1];
}

/**
 * @brief      Put words of fileData into ROM.
 */
static void StoreROM(int32_t firstWord,uint16_t address,int32_t count) {
    for (int32_t i = 0;i < count;i++) {
        MEMStoreWord(address + i,Word(firstWord + i));
        MEMSetType(address + i,address + i,MEM_ROM);
    }
}

/**
 * @return     The value of an option with a value (-x value), or the default.
 */
static const char *Option(int argc,char *argv[],const char *option,const char *defaultValue) {
    for (int i = 1;i < argc - 1;i++)                                                // (None on the board, but control.py's
        if (strcmp(argv[i],option) == 0) return argv[i+1];                          // LOAD gives some.)
    return defaultValue;
}

// *******************************************************************************************
//
//                                      The Exec and GROM
//
// *******************************************************************************************

//
//      The ROMs built in (builtin.c, made by tools/makebuiltin.py) : the Exec, the GROM and
//      the Intellivoice's, used when the storage has no exec.bin / grom.bin / voice.bin.
//
extern const uint8_t builtinExec[],builtinGrom[],builtinVoice[];
extern const uint32_t builtinExecSize,builtinGromSize,builtinVoiceSize;

/**
 * @brief      A built in ROM into fileData, as if it had been read.
 *
 * @return     Its size, -1 if it is not built in.
 */
static int32_t BuiltIn(const uint8_t *data,uint32_t size,const char *what) {
    if (size == 0 || size > sizeof(fileData)) return -1;
    memcpy(fileData,data,size);
    LOG("The %s built in.",what);
    return (int32_t)size;
}

//
//      The Intellivoice resident ROM (SP0256-012, 2048 bytes) : -voice <file>, default
//      voice.bin, else the one built in ; -voice none leaves it out.
//
static uint8_t voiceRom[2048];
static bool hasVoice = false;

static void LoadVoice(int argc,char *argv[]) {
    hasVoice = false;
    const char *voice = Option(argc,argv,"-voice",NULL);
    if (voice != NULL && strcmp(voice,"none") == 0) return;
    int32_t size = ReadFile(voice != NULL ? voice : "voice.bin");
    if (size < 0 && voice == NULL) size = BuiltIn(builtinVoice,builtinVoiceSize,"Intellivoice ROM");
    if (size < 0) {
        if (voice != NULL) LOG("Can't open the Intellivoice ROM %s",voice);
        return;
    }
    if (size != (int32_t)sizeof(voiceRom)) { LOG("The Intellivoice ROM must be 2048 bytes : -voice <file>");return; }
    memcpy(voiceRom,fileData,sizeof(voiceRom));
    hasVoice = true;
}

/**
 * @return     The Intellivoice ROM, NULL if there is no Intellivoice.
 */
const uint8_t *LDRVoiceROM(void) {
    return hasVoice ? voiceRom : NULL;
}

static bool LoadSystem(int argc,char *argv[]) {
    const char *exec = Option(argc,argv,"-exec",NULL);
    int32_t size = ReadFile(exec != NULL ? exec : "exec.bin");
    if (size < 0 && exec == NULL) size = BuiltIn(builtinExec,builtinExecSize,"Exec");   // Not on the storage.
    if (exec == NULL) exec = "exec.bin";
    if (size != 0x2000) { LOG("The Exec (%s) must be 8192 bytes : -exec <file>",exec);return false; }
    StoreROM(0,0x1000,0x1000);
    const char *grom = Option(argc,argv,"-grom",NULL);
    size = ReadFile(grom != NULL ? grom : "grom.bin");
    if (size < 0 && grom == NULL) size = BuiltIn(builtinGrom,builtinGromSize,"GROM"); // Not on the storage.
    if (grom == NULL) grom = "grom.bin";
    if (size != 0x800) { LOG("The GROM (%s) must be 2048 bytes : -grom <file>",grom);return false; }
    for (int i = 0;i < 0x800;i++) MEMStoreGROM(i,fileData[i]);
    LoadVoice(argc,argv);
    return true;
}

// *******************************************************************************************
//
//                                          Cartridges
//
// *******************************************************************************************

/**
 * @brief      An Intellicart .rom file, in fileData.
 */
static bool LoadRom(int32_t size) {
    if (size < 3 || fileData[0] != 0xA8 || (fileData[1] ^ fileData[2]) != 0xFF) {
        LOG("Not an Intellicart .rom file");
        return false;
    }
    int segments = fileData[1];
    int32_t p = 3;
    for (int s = 0;s < segments;s++) {
        if (p + 2 > size) return false;
        int first = fileData[p],last = fileData[p+1];
        int32_t words = (last - first + 1) * 256;
        p += 2;
        if (words <= 0 || p + words * 2 + 2 > size) { LOG("Bad .rom segment");return false; }
        uint16_t address = first << 8;
        for (int32_t i = 0;i < words;i++) {
            MEMStoreWord(address + i,(fileData[p + i*2] << 8) | fileData[p + i*2 + 1]);
            MEMSetType(address + i,address + i,MEM_ROM);
        }
        p += words * 2 + 2;                                                         // The words, the CRC.
    }
    return true;
}

//
//      Paged ROM (a layout's "pN") : kept here, shown by ecs.c when its page is selected.
//
#define MAX_PAGES (8)
PSRAM_DATA static uint16_t pageWords[MAX_PAGES][0x1000];
static int pagesUsed = 0;

/**
 * @brief      Words from-to of fileData as page n of the 4K segment at address.
 */
static void StorePage(uint32_t from,uint32_t to,int32_t words,uint32_t address,int pageNumber) {
    if (pagesUsed >= MAX_PAGES) { LOG("Too many ROM pages");return; }
    uint16_t *page = pageWords[pagesUsed++];
    memset(page,0xFF,sizeof(pageWords[0]));
    for (uint32_t i = from;i <= to && (int32_t)i < words;i++) {
        uint32_t a = address + i - from;
        if ((a >> 12) == (address >> 12)) page[a & 0xFFF] = Word(i);
    }
    ECSAddPage(address & 0xF000,pageNumber,page);
}

//
//      The layouts of raw cartridges that do not use the default, by CRC-32 (cartmaps.c).
//
typedef struct { uint32_t crc;const char *layout; } CARTMAP;
extern const CARTMAP cartMaps[];
static const char *defaultLayout = "5000+2000 D000+1000 F000+1000";

/**
 * @return     The CRC-32 (the usual one, as zip) of a block of bytes.
 */
static uint32_t CRC32(const uint8_t *data,int32_t size) {
    uint32_t crc = 0xFFFFFFFF;
    for (int32_t i = 0;i < size;i++) {
        crc ^= data[i];
        for (int b = 0;b < 8;b++) crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320 : 0);
    }
    return ~crc;
}

/**
 * @brief      A .bin or .int file in fileData, by its layout : items "AAAA+NNNN" (NNNN words
 *             of the file at AAAA), with "pN" after (page N of that 4K segment),
 *             "rAAAA+NNNN" (8 bit RAM, using none of the file), or "noecs".
 */
static bool noECS = false;                                                          // The layout's "noecs".

static bool LoadBin(int32_t size) {
    int32_t words = size / 2;
    uint32_t crc = CRC32(fileData,size);
    const char *layout = defaultLayout;
    for (int i = 0;cartMaps[i].layout != NULL;i++)
        if (cartMaps[i].crc == crc) layout = cartMaps[i].layout;
    LOG("Cartridge CRC %08X : %s%s",(unsigned)crc,layout,layout == defaultLayout ? " (not known : the default)" : "");
    int32_t p = 0;
    const char *t = layout;
    while (*t != '\0') {
        while (*t == ' ') t++;
        if (*t == '\0') break;
        if (strncmp(t,"noecs",5) == 0) {                                           // Needs the ECS's ROM : so no
            noECS = true;t += 5;                                                    // ECS hardware.
            LOG("This cartridge needs the ECS's ROM, which is not used : no ECS hardware.");
            continue;
        }
        bool ram = (*t == 'r');
        if (ram) t++;
        char *end;
        uint32_t address = strtoul(t,&end,16);
        uint32_t count = (*end == '+') ? strtoul(end + 1,&end,16) : 0;
        int pageNumber = -1;
        if (*end == 'p') pageNumber = (int)strtoul(end + 1,&end,10);
        t = end;
        if (ram) {
            MEMSetType(address,address + count - 1,MEM_RAM8);
        } else if (pageNumber >= 0) {
            StorePage(p,p + count - 1,words,address,pageNumber);
            p += count;
        } else {
            if ((int32_t)count > words - p) count = (words - p > 0) ? (uint32_t)(words - p) : 0;
            StoreROM(p,address,count);
            p += count;
        }
    }
    if (p < words) LOG("%d words of the cartridge are not used by its layout",(int)(words - p));
    return true;
}

/**
 * @brief      Load the cartridge.
 */
static bool hasCartridge = false;

static bool LoadCartridge(int argc,char *argv[]) {
    hasCartridge = false;
    noECS = false;
    const char *cart = Option(argc,argv,"-cart",NULL);
    static const char *defaults[] = { "cart.rom","cart.bin","cart.int" };
    int32_t size = -1;
    for (int i = 0;cart == NULL && i < 3;i++) {
        if (ReadFile(defaults[i]) >= 0) cart = defaults[i];
    }
    if (cart == NULL) { LOG("No cartridge : -cart <file>");return true; }
    size = ReadFile(cart);
    if (size < 0) { LOG("Can't open %s",cart);return false; }
    const char *dot = strrchr(cart,'.');
    bool ok;
    if (dot != NULL && (strcmp(dot,".rom") == 0 || strcmp(dot,".ROM") == 0)) ok = LoadRom(size);
    else ok = LoadBin(size);
    if (ok) LOG("Cartridge %s : %d bytes",cart,(int)size);
    hasCartridge = ok;
    return ok;
}

/**
 * @return     true if the last LDRLoad loaded a cartridge (without one the Exec runs off into
 *             nothing : no picture, and noise).
 */
bool LDRHasCartridge(void) {
    return hasCartridge;
}

/**
 * @return     true if the last cartridge loaded needs the ECS's ROM (its layout's "noecs") : so
 *             the ECS hardware is not fitted for it.
 */
bool LDRCartridgeNoECS(void) {
    return noECS;
}

/**
 * @brief      Load the Exec, the GROM and the cartridge.
 *
 * @return     false if the Exec or GROM could not be.
 */
bool LDRLoad(int argc,char *argv[]) {
    pagesUsed = 0;
    if (!LoadSystem(argc,argv)) return false;
    LoadCartridge(argc,argv);
    return true;
}
