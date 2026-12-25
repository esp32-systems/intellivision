// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      intv_cartridge.c
//      Purpose :   Cartridges : reading them, and putting them in the memory map.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      .rom            The Intellicart's format : $A8, the number of segments, its complement ; each segment is
//                      the first and last 256 word page, the words (big endian) and a CRC ; then tables that
//                      are not used here.
//      .bin, .int      Words, big endian, with no addresses. The CRC-32 of the file finds its layout in cartMaps
//                      (intv_maps.c, made by source/scripts/makemaps.py) ; one not there goes at $5000-$6FFF,
//                      $D000-$DFFF, $F000-$FFFF.
//
//      The file is kept, and mapped again at each reset. One that is no good changes nothing.
//

#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "intv_local.h"
#include "storage_module.h"
#ifdef RUNTIME
#include <sys/stat.h>
#endif

#define MAX_FILE        (0x20000 + 1024)                                            // Bytes : 64K words, and a .rom's tables
#define ROM_MAGIC       (0xA8)

static uint8_t *fileData = NULL;                                                    // The cartridge's file, NULL if there is none
static int32_t fileSize = 0;
static bool isRomFormat = false;
static char cartridgeName[FS_MAXFILENAMESIZE + 1] = "";
static bool noECS = false;                                                          // Its layout's "noecs".

const char *INVGetCartridge(void) { return fileData != NULL ? cartridgeName : NULL; }

/**
 * @return     true if the cartridge needs the ECS's ROM : so the ECS's hardware is not fitted for it.
 */
bool INVCartridgeNoECS(void) { return noECS; }

/**
 * @brief      Read a file.
 *
 * @return     Its size (as much as fits), or -1.
 */
int INVReadFile(const char *name,uint8_t *data,int size) {
    #ifdef RUNTIME
    struct stat st;
    if (stat(name,&st) == 0 && S_ISREG(st.st_mode)) {
        FILE *f = fopen(name,"rb");
        if (f == NULL) return -1;
        const int n = fread(data,1,size,f);
        fclose(f);
        return n;
    }
    #endif
    const int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_READ) : -1;
    if (h < 0) return -1;
    const int32_t n = FSRead(h,data,size);
    FSClose(h);
    return n;
}

/**
 * @return     The n'th big endian word of the file.
 */
static inline uint16_t _Word(int32_t n) { return (fileData[n * 2] << 8) | fileData[n * 2 + 1]; }

/**
 * @brief      Put words of the file into ROM.
 */
static void _StoreROM(int32_t firstWord,uint16_t address,int32_t count) {
    for (int32_t i = 0;i < count;i++) {
        const uint16_t a = address + i;
        invMemory[a] = _Word(firstWord + i);
        invMemoryType[a] = MEM_ROM;
    }
}

// *******************************************************************************************
//
//                                   Intellicart's format
//
// *******************************************************************************************

/**
 * @brief      Go through a .rom file's segments.
 *
 * @param[in]  store  Put them in the memory map, rather than only looking
 *
 * @return     false if there is something wrong with it.
 */
static bool _Rom(const uint8_t *data,int32_t size,bool store) {
    if (size < 3 || data[0] != ROM_MAGIC || (data[1] ^ data[2]) != 0xFF) return false;
    int32_t p = 3;
    for (int s = 0;s < data[1];s++) {
        if (p + 2 > size) return false;
        const int first = data[p],last = data[p + 1];
        const int32_t words = (last - first + 1) * 256;
        p += 2;
        if (words <= 0 || p + words * 2 + 2 > size) return false;
        for (int32_t i = 0;store && i < words;i++) {
            invMemory[(first << 8) + i] = (data[p + i * 2] << 8) | data[p + i * 2 + 1];
            invMemoryType[(first << 8) + i] = MEM_ROM;
        }
        p += words * 2 + 2;                                                         // The words, the CRC.
    }
    return true;
}

// *******************************************************************************************
//
//                                  Files with no addresses
//
// *******************************************************************************************

//
//      Paged ROM (a layout's "pN") : kept here, shown by intv_ecs.c when its page is selected.
//
#define MAX_PAGES       (8)
#define PAGE_WORDS      (0x1000)
static uint16_t *pageWords[MAX_PAGES];                                              // (Few cartridges have any.)
static int pagesUsed = 0;

/**
 * @brief      Words from-to of the file as page n of the 4K segment at address.
 */
static void _StorePage(uint32_t from,uint32_t to,int32_t words,uint32_t address,int pageNumber) {
    if (pagesUsed >= MAX_PAGES) { LOG("Too many ROM pages");return; }
    if (pageWords[pagesUsed] == NULL) pageWords[pagesUsed] = malloc(PAGE_WORDS * sizeof(uint16_t));
    uint16_t *page = pageWords[pagesUsed];
    if (page == NULL) return;
    pagesUsed++;
    memset(page,0xFF,PAGE_WORDS * sizeof(uint16_t));
    for (uint32_t i = from;i <= to && (int32_t)i < words;i++) {
        uint32_t a = address + i - from;
        if ((a >> 12) == (address >> 12)) page[a & 0xFFF] = _Word(i);
    }
    ECSAddPage(address & 0xF000,pageNumber,page);
}

//
//      The layouts of raw cartridges that do not use the default, by CRC-32 (intv_maps.c).
//
typedef struct { uint32_t crc;const char *layout; } CARTMAP;
extern const CARTMAP cartMaps[];
static const char *defaultLayout = "5000+2000 D000+1000 F000+1000";

/**
 * @return     The CRC-32 (the usual one, as zip) of a block of bytes.
 */
static uint32_t _CRC32(const uint8_t *data,int32_t size) {
    uint32_t crc = 0xFFFFFFFF;
    for (int32_t i = 0;i < size;i++) {
        crc ^= data[i];
        for (int b = 0;b < 8;b++) crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320 : 0);
    }
    return ~crc;
}

/**
 * @brief      A .bin or .int file by its layout : items "AAAA+NNNN" (NNNN words
 *             of the file at AAAA), with "pN" after (page N of that 4K segment),
 *             "rAAAA+NNNN" (8 bit RAM, using none of the file), or "noecs".
 */
static void _MapBin(void) {
    const int32_t words = fileSize / 2;
    const uint32_t crc = _CRC32(fileData,fileSize);
    const char *layout = defaultLayout;
    for (int i = 0;cartMaps[i].layout != NULL;i++)
        if (cartMaps[i].crc == crc) layout = cartMaps[i].layout;
    LOG("Cartridge CRC %08X : %s%s",(unsigned)crc,layout,layout == defaultLayout ? " (not known : the default)" : "");
    int32_t p = 0;
    const char *t = layout;
    while (*t != '\0') {
        while (*t == ' ') t++;
        if (*t == '\0') break;
        if (strncmp(t,"noecs",5) == 0) {                                            // Needs the ECS's ROM : so no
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
            INVSetType(address,address + count - 1,MEM_RAM8);
        } else if (pageNumber >= 0) {
            _StorePage(p,p + count - 1,words,address,pageNumber);
            p += count;
        } else {
            if ((int32_t)count > words - p) count = (words - p > 0) ? (uint32_t)(words - p) : 0;
            _StoreROM(p,address,count);
            p += count;
        }
    }
    if (p < words) LOG("%d words of the cartridge are not used by its layout",(int)(words - p));
}

// *******************************************************************************************
//
//                                  Putting one in, and out
//
// *******************************************************************************************

/**
 * @brief      Put the cartridge in the memory map, if there is one.
 */
void INVMapCartridge(void) {
    pagesUsed = 0;noECS = false;
    if (fileData == NULL) return;
    if (isRomFormat) _Rom(fileData,fileSize,true); else _MapBin();
}

/**
 * @brief      Put a cartridge in, and reset.
 *
 * @param[in]  name  Its file ; NULL none.
 *
 * @return     true if it is in.
 */
bool INVInsertCartridge(const char *name) {
    uint8_t *data = NULL;
    int size = 0;
    bool rom = false;
    if (name != NULL) {
        data = malloc(MAX_FILE);
        if (data == NULL) { LOG("There is no memory for %s",name);return false; }
        size = INVReadFile(name,data,MAX_FILE);
        const char *dot = strrchr(name,'.');
        rom = dot != NULL && strcasecmp(dot,".rom") == 0;
        if (size < 2 || (rom && !_Rom(data,size,false))) {
            LOG(size < 0 ? "Can't read %s" : "%s isn't a cartridge",name);
            free(data);
            return false;
        }
        uint8_t *fitted = realloc(data,size);                                        // (Few are nearly as big as they can be.)
        if (fitted != NULL) data = fitted;
    }
    free(fileData);
    fileData = data;fileSize = size;isRomFormat = rom;
    snprintf(cartridgeName,sizeof(cartridgeName),"%s",name != NULL ? name : "");
    INVReset();
    INVClearDisplay();
    if (name != NULL) LOG("Cartridge %s : %d bytes",name,size);
    return true;
}
