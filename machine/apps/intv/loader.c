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
//      -map <n>        Where a .bin / .int with no .cfg goes (below) ; default 0.
//
//      Cartridges :
//
//      .rom            The Intellicart format : $A8, the number of segments, its complement ;
//                      each segment is the first and last 256 word page, the words (big
//                      endian) and a CRC ; then tables that are not used here.
//      .bin / .int     Words, big endian, with no addresses. If <name>.cfg is there, its
//                      [mapping] section ("$0000 - $1FFF = $5000" : words in the file, then
//                      the address) says where they go, and [memattr] ("$D000 - $D7FF = RAM 8")
//                      where RAM is. Otherwise -map gives the layout.
//
// *******************************************************************************************

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <strings.h>
#include <stdio.h>

#include "intv.h"
#include "machine.h"

#define MAX_FILE_WORDS  (0x10000)

PSRAM_DATA static uint8_t fileData[MAX_FILE_WORDS * 2];                                        // A file read in.

//
//      Layouts for .bin / .int with no .cfg : pieces of the file, in order, and where each
//      goes ; 0 size ends it.
//
typedef struct { uint16_t address,size; } PIECE;

static const PIECE layouts[][5] = {
    { { 0x5000,0x2000 },{ 0xD000,0x1000 },{ 0xF000,0x1000 },{ 0,0 } },             // 0
    { { 0x5000,0x2000 },{ 0xD000,0x3000 },{ 0,0 } },                                // 1
    { { 0x5000,0x2000 },{ 0x9000,0x3000 },{ 0xD000,0x1000 },{ 0,0 } },              // 2
    { { 0x5000,0x2000 },{ 0x9000,0x2000 },{ 0xD000,0x1000 },{ 0xF000,0x1000 },{ 0,0 } }, // 3
    { { 0x5000,0x3000 },{ 0x9000,0x3000 },{ 0,0 } },                                // 4
    { { 0x6000,0x2000 },{ 0,0 } },                                                  // 5
    { { 0x4800,0x2000 },{ 0,0 } },                                                  // 6
};
#define LAYOUTS ((int)(sizeof(layouts) / sizeof(layouts[0])))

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

/**
 * @brief      Read a hex number, $ first.
 */
static bool Hex(char **text,uint32_t *value) {
    while (isspace((unsigned char)**text)) (*text)++;
    if (**text == '$') (*text)++;
    if (!isxdigit((unsigned char)**text)) return false;
    *value = strtoul(*text,text,16);
    return true;
}

/**
 * @brief      Read the "$a - $b" at the start of a line, then the '='.
 */
static bool Range(char **text,uint32_t *from,uint32_t *to) {
    if (!Hex(text,from)) return false;
    while (isspace((unsigned char)**text)) (*text)++;
    if (*(*text)++ != '-') return false;
    if (!Hex(text,to)) return false;
    while (isspace((unsigned char)**text)) (*text)++;
    return *(*text)++ == '=';
}

//
//      Paged ROM (a .cfg's "= $F000 PAGE 1") : kept here, shown by ecs.c when its page is selected.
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

/**
 * @brief      A .cfg file : the [mapping] and [memattr] sections, for the .bin in fileData.
 *
 * @param[in]  cfgName  The .cfg file
 * @param[in]  words    Words in the .bin
 *
 * @return     false if there is no .cfg.
 */
static bool LoadCfg(const char *cfgName,int32_t words) {
    PSRAM_DATA static char text[8192];
    char name[FS_MAXFILENAMESIZE+1];
    snprintf(name,sizeof(name),"%s",cfgName);
    int32_t handle = FSOpen(name);
    if (handle < 0) return false;
    int32_t size = FSRead(handle,text,sizeof(text)-1);
    FSClose(handle);
    text[size < 0 ? 0 : size] = '\0';
    char section[32] = "";
    char *line = text;
    while (line != NULL && *line != '\0') {
        char *next = strpbrk(line,"\r\n");
        if (next != NULL) *next++ = '\0';
        char *semicolon = strchr(line,';');
        if (semicolon != NULL) *semicolon = '\0';
        while (isspace((unsigned char)*line)) line++;
        uint32_t from,to,address;
        if (*line == '[') {
            snprintf(section,sizeof(section),"%s",line);
        } else if (strncmp(section,"[mapping]",9) == 0 && Range(&line,&from,&to) && Hex(&line,&address)) {
            while (isspace((unsigned char)*line)) line++;
            if (strncasecmp(line,"PAGE",4) == 0) {                                  // "= $F000 PAGE 1" : a ROM page.
                StorePage(from,to,words,address,atoi(line + 4));
            } else {
                for (uint32_t i = from;i <= to && (int32_t)i < words;i++) {
                    MEMStoreWord(address + i - from,Word(i));
                    MEMSetType(address + i - from,address + i - from,MEM_ROM);
                }
            }
        } else if (strncmp(section,"[memattr]",9) == 0 && Range(&line,&from,&to)) {
            while (isspace((unsigned char)*line)) line++;
            if (strncmp(line,"RAM",3) == 0) {
                int width = atoi(line + 3);
                MEMSetType(from,to,width == 16 ? MEM_RAM16 : MEM_RAM8);
            }
        }
        line = next;
    }
    LOG("Cartridge layout from %s",cfgName);
    return true;
}

/**
 * @brief      A .bin or .int file in fileData : by its .cfg, or a layout.
 */
static bool LoadBin(const char *fileName,int32_t size,int layout) {
    int32_t words = size / 2;
    char cfg[FS_MAXFILENAMESIZE+1];
    snprintf(cfg,sizeof(cfg),"%s",fileName);
    char *dot = strrchr(cfg,'.');
    if (dot != NULL && strlen(cfg) - (dot - cfg) == 4) strcpy(dot,".cfg");
    if (LoadCfg(cfg,words)) return true;
    if (layout < 0 || layout >= LAYOUTS) layout = 0;
    int32_t p = 0;
    for (int i = 0;i < 5 && layouts[layout][i].size != 0 && p < words;i++) {
        int32_t n = layouts[layout][i].size;
        if (n > words - p) n = words - p;
        StoreROM(p,layouts[layout][i].address,n);
        p += n;
    }
    if (p < words) LOG("%d words do not fit layout %d : try another -map",(int)(words - p),layout);
    return true;
}

/**
 * @brief      Load the cartridge.
 */
static bool hasCartridge = false;

static bool LoadCartridge(int argc,char *argv[]) {
    hasCartridge = false;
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
    else ok = LoadBin(cart,size,atoi(Option(argc,argv,"-map","0")));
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
