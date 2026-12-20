// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      menu.c
//      Purpose :   The cartridge menu : F7 opens it, over the picture.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It lists a directory of the storage (SD card) : its directories, then the cartridges
//      in it (.int, .bin, .rom), and ".." to go up. It starts in /carts if there is one.
//
//      Up / Down (held, they repeat), Page Up / Page Down, Home / End : choose.
//      Enter (or Right) : go into a directory, or load the cartridge and start it.
//      Backspace (or Left) : up a directory.
//      Esc or F7 : close the menu.
//
//      The text is 40 x 30 characters of 16 x 16 pixels (the 8 x 8 system font, twice the
//      size), made when anything changes ; the overlay (VIDSetOverlay) only draws it.
//
// *******************************************************************************************

#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "intv.h"
#include "machine.h"

#define COLUMNS     (40)
#define ROWS        (30)
#define LIST_TOP    (3)                                                             // Rows of the list
#define LIST_ROWS   (24)
#define MAX_ENTRIES (256)

#define INK         (7)                                                             // White
#define PAPER       (1)                                                             // on blue ;
#define TITLE       (6)                                                             // yellow titles.

#define KEY_ENTER   (0x28)                                                          // USB key codes
#define KEY_ESCAPE  (0x29)
#define KEY_BACK    (0x2A)
#define KEY_F7      (0x40)
#define KEY_HOME    (0x4A)
#define KEY_PGUP    (0x4B)
#define KEY_END     (0x4D)
#define KEY_PGDN    (0x4E)
#define KEY_RIGHT   (0x4F)
#define KEY_LEFT    (0x50)
#define KEY_DOWN    (0x51)
#define KEY_UP      (0x52)

typedef struct {
    char name[FS_MAXFILENAMESIZE+1];
    bool isDirectory;
} ENTRY;

PSRAM_DATA static ENTRY entries[MAX_ENTRIES];
static int entryCount = 0,selected = 0,first = 0;                                   // The choice, and the first shown.
static char directory[FS_MAXFILENAMESIZE+1] = "";                                   // "" : not looked at yet.
static bool open = false;

static char screen[ROWS][COLUMNS];                                                  // What the overlay draws,
static uint8_t ink[ROWS],paper[ROWS];                                               // each row's colours.

// *******************************************************************************************
//
//                                          Drawing
//
// *******************************************************************************************

/**
 * @brief      The overlay : a line of the menu, over the picture.
 */
static void Overlay(int y,uint8_t *pixels) {
    static const uint8_t *font = NULL;
    if (font == NULL) font = DSPGetSystemFont();
    int row = y / 16,line = (y % 16) / 2;
    for (int column = 0;column < COLUMNS;column++) {
        uint8_t bits = font[(uint8_t)screen[row][column] * 8 + line];
        uint8_t *p = pixels + column * 16;
        for (int x = 0;x < 8;x++,bits <<= 1)
            p[x*2] = p[x*2+1] = (bits & 0x80) ? ink[row] : paper[row];
    }
}

/**
 * @brief      Put text on a row, from a column, cut to fit.
 */
static void Text(int row,int column,const char *text) {
    while (*text != '\0' && column < COLUMNS - 1) screen[row][column++] = *text++;
}

/**
 * @brief      Make the menu's text, from the directory and the choice.
 */
static void Redraw(void) {
    memset(screen,' ',sizeof(screen));
    memset(ink,INK,sizeof(ink));memset(paper,PAPER,sizeof(paper));
    Text(1,1,"Cartridges");
    ink[1] = TITLE;
    Text(1,12,directory[0] == '\0' ? "/" : directory);
    if (selected < first) first = selected;
    if (selected >= first + LIST_ROWS) first = selected - LIST_ROWS + 1;
    for (int i = 0;i < LIST_ROWS && first + i < entryCount;i++) {
        ENTRY *e = &entries[first + i];
        int row = LIST_TOP + i;
        Text(row,2,e->name);
        if (e->isDirectory) Text(row,2 + strlen(e->name),"/");
        if (first + i == selected) { ink[row] = PAPER;paper[row] = INK; }
    }
    if (entryCount == 0) Text(LIST_TOP,2,"(no cartridges)");
    Text(28,1,"Enter loads    Bksp up    Esc closes");
    ink[28] = TITLE;
}

// *******************************************************************************************
//
//                                          Directories
//
// *******************************************************************************************

static int Compare(const void *a,const void *b) {
    const ENTRY *x = a,*y = b;
    if (strcmp(x->name,"..") == 0) return -1;                                       // ".." first, then directories,
    if (strcmp(y->name,"..") == 0) return 1;                                        // then cartridges, by name.
    if (x->isDirectory != y->isDirectory) return x->isDirectory ? -1 : 1;
    return strcasecmp(x->name,y->name);
}

static bool IsCartridge(const char *name) {
    const char *dot = strrchr(name,'.');
    return dot != NULL && (strcasecmp(dot,".int") == 0 || strcasecmp(dot,".bin") == 0 || strcasecmp(dot,".rom") == 0);
}

/**
 * @brief      List a directory ("" is the top).
 */
static void ReadDirectory(const char *name) {
    snprintf(directory,sizeof(directory),"%s",name);
    entryCount = selected = first = 0;
    if (directory[0] != '\0') {                                                     // Not the top : ".." goes up.
        strcpy(entries[0].name,"..");entries[0].isDirectory = true;
        entryCount = 1;
    }
    int32_t h = FSOpenDirectory(directory[0] == '\0' ? "/" : directory);
    if (h >= 0) {
        FSOBJECTINFO info;
        int32_t e;
        while (entryCount < MAX_ENTRIES && ((e = FSReadDirectory(h,&info)) == 0 || e == FSERR_BADNAME)) {
            if (e != 0 || info.name[0] == '.') continue;                            // (Too long a name ; . and ..)
            if (!info.isDirectory && !IsCartridge(info.name)) continue;
            snprintf(entries[entryCount].name,sizeof(entries[entryCount].name),"%s",info.name);
            entries[entryCount++].isDirectory = info.isDirectory;
        }
        FSCloseDirectory(h);
    }
    qsort(entries,entryCount,sizeof(ENTRY),Compare);
}

/**
 * @brief      Up a directory, choosing the one we were in.
 */
static void GoUp(void) {
    if (directory[0] == '\0') return;
    char was[FS_MAXFILENAMESIZE+1];
    char *slash = strrchr(directory,'/');
    snprintf(was,sizeof(was),"%s",slash != NULL ? slash + 1 : directory);
    char parent[FS_MAXFILENAMESIZE+1];
    snprintf(parent,sizeof(parent),"%s",directory);
    slash = strrchr(parent,'/');
    if (slash != NULL) *slash = '\0'; else parent[0] = '\0';
    ReadDirectory(parent);
    for (int i = 0;i < entryCount;i++)
        if (strcmp(entries[i].name,was) == 0) selected = i;
}

/**
 * @brief      Enter : into a directory, or load the cartridge.
 */
static void Choose(void) {
    if (entryCount == 0) return;
    ENTRY *e = &entries[selected];
    if (strcmp(e->name,"..") == 0) { GoUp();return; }
    char path[FS_MAXFILENAMESIZE * 2 + 2];
    if (strlen(directory) + strlen(e->name) + 1 > FS_MAXFILENAMESIZE) return;      // Too long a path.
    snprintf(path,sizeof(path),"%s/%s",directory,e->name);
    if (e->isDirectory) { ReadDirectory(path);return; }
    open = false;
    VIDSetOverlay(NULL);
    if (!MACLoadCartridge(path)) LOG("Can't load %s",path);
}

// *******************************************************************************************
//
//                                          Keys
//
// *******************************************************************************************

/**
 * @return     true when a key is pressed, and again and again while it is held.
 */
static bool Pressed(uint8_t key) {
    static bool down[256];
    static uint32_t repeatAt[256];
    bool now = KBDIsUSBKeyDown(key);
    bool fire = false;
    if (now && !down[key]) { fire = true;repeatAt[key] = COMClock() + 400; }       // Pressed,
    else if (now && COMClock() >= repeatAt[key]) { fire = true;repeatAt[key] = COMClock() + 70; }   // held.
    down[key] = now;
    return fire;
}

/**
 * @brief      F7 opens the menu ; when it is open, the keys work it.
 */
void MENUUpdate(void) {
    bool f7 = Pressed(KEY_F7);
    if (!open) {
        if (!f7) return;
        open = true;
        if (directory[0] == '\0') {                                                 // The first time : /carts, if it is
            int32_t h = FSOpenDirectory("/carts");                                  // there.
            if (h >= 0) { FSCloseDirectory(h);ReadDirectory("/carts"); } else ReadDirectory("");
        }
        Redraw();
        VIDSetOverlay(Overlay);
        return;
    }
    bool changed = true;
    if (f7 || Pressed(KEY_ESCAPE)) { open = false;VIDSetOverlay(NULL);return; }
    else if (Pressed(KEY_UP)) { if (selected > 0) selected--; }
    else if (Pressed(KEY_DOWN)) { if (selected < entryCount - 1) selected++; }
    else if (Pressed(KEY_PGUP)) { selected = (selected > LIST_ROWS) ? selected - LIST_ROWS : 0; }
    else if (Pressed(KEY_PGDN)) { selected = (selected + LIST_ROWS < entryCount) ? selected + LIST_ROWS : entryCount - 1; }
    else if (Pressed(KEY_HOME)) { selected = 0; }
    else if (Pressed(KEY_END)) { selected = entryCount - 1; }
    else if (Pressed(KEY_ENTER) || Pressed(KEY_RIGHT)) { Choose(); }
    else if (Pressed(KEY_BACK) || Pressed(KEY_LEFT)) { GoUp(); }
    else changed = false;
    if (selected < 0) selected = 0;
    if (changed && open) Redraw();
}

/**
 * @return     true if the menu is open.
 */
bool MENUIsOpen(void) {
    return open;
}
