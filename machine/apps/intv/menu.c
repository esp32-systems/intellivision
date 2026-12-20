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
//      It is a small box in the middle of the screen, as studio4's : 16 x 16 characters (the
//      8 x 8 system font, twice the size). The box is made when anything changes, in the
//      screen not shown, and the two swapped ; the overlay (VIDSetOverlay, which the board
//      calls from the display task) only draws the one shown, never one half made.
//
// *******************************************************************************************

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>

#include "intv.h"
#include "machine.h"

#define COLS        (30)                                                            // Characters across the box,
#define ROWS        (24)                                                            // lines in it at most,
#define LIST_ROWS   (10)                                                            // files shown at once.
#define CHAR_SIZE   (16)
#define BORDER      (8)
#define MAX_ENTRIES (256)

#define C_TEXT      (7)                                                             // STIC colours : white,
#define C_TITLE     (6)                                                             // yellow,
#define C_HELP      (9)                                                             // cyan,
#define C_ERROR     (2)                                                             // red,
#define C_DIR       (5)                                                             // green (directories),
#define C_BAR       (1)                                                             // blue (the cursor),
#define C_BOX       (0)                                                             // black.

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

typedef struct {
    char text[ROWS][COLS+1];                                                        // What the box shows,
    uint8_t colour[ROWS];                                                           // each line's colour,
    int rows;                                                                       // how many lines,
    int cursor;                                                                     // the line with the cursor bar.
} SCREEN;

static SCREEN screens[2];                                                           // The one shown, and the one made.
static volatile int shown = 0;
static SCREEN *build = &screens[1];

// *******************************************************************************************
//
//                                          Drawing
//
// *******************************************************************************************

/**
 * @brief      The overlay : line y of the box, over the picture.
 */
static void Overlay(int y,uint8_t *pixels) {
    const SCREEN *s = &screens[shown];
    int height = s->rows * CHAR_SIZE + BORDER * 2,width = COLS * CHAR_SIZE + BORDER * 2;
    int top = (VID_HEIGHT - height) / 2,left = (VID_WIDTH - width) / 2;
    if (y < top || y >= top + height) return;
    uint8_t *p = pixels + left;
    if (y < top + 2 || y >= top + height - 2) {                                     // The frame, top and bottom.
        memset(p,C_TEXT,width);return;
    }
    memset(p,C_BOX,width);
    p[0] = p[1] = p[width-1] = p[width-2] = C_TEXT;                                 // The frame, sides.
    int line = y - top - BORDER;
    if (line < 0 || line >= s->rows * CHAR_SIZE) return;
    int row = line / CHAR_SIZE;
    uint8_t ink = s->colour[row],paper = C_BOX;
    if (row == s->cursor) {
        paper = C_BAR;
        memset(p + BORDER - 4,C_BAR,COLS * CHAR_SIZE + 8);
    }
    const uint8_t *font = DSPGetSystemFont() + ((line % CHAR_SIZE) / 2);            // Each font line twice.
    p += BORDER;
    for (int c = 0;c < COLS && s->text[row][c] != '\0';c++) {
        uint8_t bits = font[(uint8_t)s->text[row][c] * 8];
        for (int b = 0;b < 8;b++) {
            p[0] = p[1] = (bits & 0x80) ? ink : paper;
            p += 2;bits <<= 1;
        }
    }
}

/**
 * @brief      Add a line to the box being made.
 */
static void Line(uint8_t ink,const char *format,...) __attribute__((format(printf,2,3)));
static void Line(uint8_t ink,const char *format,...) {
    if (build->rows >= ROWS) return;
    va_list args;
    va_start(args,format);
    vsnprintf(build->text[build->rows],COLS+1,format,args);
    va_end(args);
    build->colour[build->rows++] = ink;
}

/**
 * @brief      Make the box, from the directory and the choice, and show it.
 */
static void Redraw(void) {
    memset(build,0,sizeof(SCREEN));build->cursor = -1;
    Line(C_TITLE," Load a cartridge");
    Line(C_TEXT," From : %.22s",directory[0] == '\0' ? "/" : directory);
    Line(C_TEXT,"%s","");
    if (selected < first) first = selected;
    if (selected >= first + LIST_ROWS) first = selected - LIST_ROWS + 1;
    if (entryCount == 0) Line(C_ERROR,"  No cartridges here.");
    for (int i = first;i < entryCount && i < first + LIST_ROWS;i++) {
        if (i == selected) build->cursor = build->rows;
        ENTRY *e = &entries[i];
        if (e->isDirectory) Line(C_DIR,"  %.26s/",e->name);
        else {
            const char *dot = strrchr(e->name,'.');                                 // (Not its .int)
            int n = (dot != NULL) ? (int)(dot - e->name) : (int)strlen(e->name);
            Line(C_TEXT,"  %.*s",n < COLS - 2 ? n : COLS - 2,e->name);
        }
    }
    Line(C_TEXT,"%s","");
    Line(C_HELP," Enter : open or load.");
    Line(C_HELP," Bksp up, Esc back. %d/%d",entryCount == 0 ? 0 : selected + 1,entryCount);
    int made = (shown == 0) ? 1 : 0;                                                // Show the one made,
    shown = made;
    build = &screens[1 - made];                                                     // make the next in the other.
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
    if (!MACLoadCartridge(path)) {                                                 // It didn't load : choose again.
        LOG("Can't load %s",path);
        MENUOpen();
    }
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
        if (f7) MENUOpen();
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
 * @brief      Open the menu (F7, or at the start with no cartridge).
 */
void MENUOpen(void) {
    if (open) return;
    open = true;
    if (directory[0] == '\0') {                                                     // The first time : /carts, if it is
        int32_t h = FSOpenDirectory("/carts");                                      // there.
        if (h >= 0) { FSCloseDirectory(h);ReadDirectory("/carts"); } else ReadDirectory("");
    }
    Redraw();
    VIDSetOverlay(Overlay);
}

/**
 * @return     true if the menu is open.
 */
bool MENUIsOpen(void) {
    return open;
}
