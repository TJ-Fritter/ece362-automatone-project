/**
 * Data storage interface for songs on the SD card using FatFs
 * Call everything here from the Primary thread only, FatFs is not thread-safe
 * @author Sunny Chung (PUID:0034590482) @SunnyChung291
 */
#include "files.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "ff.h"
#include "sdcard.h"

// added static so the ~0.5 KB FatFs objects stay off the small default stack.
static FATFS   s_fs;
static FIL     s_file;
static DIR     s_dir;
static FILINFO s_info;
static bool    s_ready = false;

#define SONG_DIR_PATH "/" FILES_SONG_DIR

static files_status_t map_fr(FRESULT fr) {
    switch (fr) {
        case FR_OK:                return FILES_OK;
        case FR_NO_FILE:
        case FR_NO_PATH:           return FILES_ERR_NOT_FOUND;
        case FR_INVALID_NAME:
        case FR_INVALID_PARAMETER: return FILES_ERR_ARG;
        case FR_NOT_READY:
        case FR_NO_FILESYSTEM:     return FILES_ERR_NO_CARD;
        default:                   return FILES_ERR_IO;
    }
}

static bool name_ok(const char *name) {
    if (!name || !name[0] || strlen(name) >= FILES_NAME_MAX) return false;
    for (const char *p = name; *p; p++)
        if (*p == '/' || *p == '\\' || *p == ':') return false;
    return strcmp(name, ".") != 0 && strcmp(name, "..") != 0;
}

static bool song_path(const char *name, char *out, size_t out_len) {
    if (!name_ok(name)) return false;
    int n = snprintf(out, out_len, "%s/%s", SONG_DIR_PATH, name);
    return n > 0 && (size_t)n < out_len;
}

static bool has_song_ext(const char *fname) {
    size_t n = strlen(fname), e = strlen(FILES_SONG_EXT);
    if (n <= e) return false;
    for (size_t i = 0; i < e; i++)
        if (tolower((unsigned char)fname[n - e + i]) != FILES_SONG_EXT[i]) return false;
    return true;
}

files_status_t files_init(void) {
    s_ready = false;
    init_sdcard_io();
    if (f_mount(&s_fs, "", 1) != FR_OK) return FILES_ERR_NO_CARD;
    FRESULT fr = f_mkdir(SONG_DIR_PATH);
    if (fr != FR_OK && fr != FR_EXIST) return FILES_ERR_IO;
    s_ready = true;
    return FILES_OK;
}

bool files_ready(void) { return s_ready; }

files_status_t files_deinit(void) {
    f_mount(NULL, "", 0);
    s_ready = false;
    return FILES_OK;
}

files_status_t files_list_songs(files_entry_t *entries, size_t max_entries,
                                size_t *count_out) {
    if (!s_ready) return FILES_ERR_NOT_READY;
    if (!entries || !count_out) return FILES_ERR_ARG;
    *count_out = 0;

    FRESULT fr = f_opendir(&s_dir, SONG_DIR_PATH);
    if (fr != FR_OK) return map_fr(fr);

    size_t n = 0;
    while (n < max_entries) {
        fr = f_readdir(&s_dir, &s_info);
        if (fr != FR_OK || s_info.fname[0] == 0) break;
        if (s_info.fattrib & AM_DIR) continue;
        if (!has_song_ext(s_info.fname)) continue;
        strncpy(entries[n].name, s_info.fname, FILES_NAME_MAX - 1);
        entries[n].name[FILES_NAME_MAX - 1] = '\0';
        n++;
    }
    f_closedir(&s_dir);
    *count_out = n;
    return (fr == FR_OK) ? FILES_OK : FILES_ERR_IO;
}

files_status_t files_write_song_bytes(const char *name, const void *data, size_t len) {
    if (!s_ready) return FILES_ERR_NOT_READY;
    char path[32];
    if (!song_path(name, path, sizeof path) || (!data && len)) return FILES_ERR_ARG;
    if (len > FILES_SONG_MAX_BYTES) return FILES_ERR_TOO_BIG;

    FRESULT fr = f_open(&s_file, path, FA_WRITE | FA_CREATE_ALWAYS);
    if (fr != FR_OK) return map_fr(fr);

    UINT bw = 0;
    fr = f_write(&s_file, data, (UINT)len, &bw);
    FRESULT fc = f_close(&s_file);          // close flushes to the card
    if (fr != FR_OK || fc != FR_OK || bw != len) return FILES_ERR_IO;
    return FILES_OK;
}

files_status_t files_read_song_bytes(const char *name, void *buf, size_t buf_len,
                                     size_t *len_out) {
    if (!s_ready) return FILES_ERR_NOT_READY;
    char path[32];
    if (!song_path(name, path, sizeof path) || !buf || !len_out) return FILES_ERR_ARG;
    *len_out = 0;

    FRESULT fr = f_open(&s_file, path, FA_READ);
    if (fr != FR_OK) return map_fr(fr);

    size_t size = (size_t)f_size(&s_file);
    if (size > buf_len || size > FILES_SONG_MAX_BYTES) {
        f_close(&s_file);
        return FILES_ERR_TOO_BIG;
    }

    UINT br = 0;
    fr = f_read(&s_file, buf, (UINT)size, &br);
    f_close(&s_file);
    if (fr != FR_OK || br != size) return FILES_ERR_IO;
    *len_out = br;
    return FILES_OK;
}

// Text versions (for plain-string songs).
files_status_t files_write_song(const char *name, const char *song_text) {
    if (!song_text) return FILES_ERR_ARG;
    return files_write_song_bytes(name, song_text, strlen(song_text));
}

files_status_t files_read_song(const char *name, char *buf, size_t buf_len) {
    if (!buf || buf_len < 1) return FILES_ERR_ARG;
    size_t n = 0;
    files_status_t st = files_read_song_bytes(name, buf, buf_len - 1, &n);
    buf[(st == FILES_OK) ? n : 0] = '\0';
    return st;
}

const char *files_status_str(files_status_t status) {
    switch (status) {
        case FILES_OK:            return "ok";
        case FILES_ERR_NO_CARD:   return "no card / bad wiring / not FAT32";
        case FILES_ERR_NOT_READY: return "files_init not done";
        case FILES_ERR_NOT_FOUND: return "not found";
        case FILES_ERR_IO:        return "I/O error";
        case FILES_ERR_TOO_BIG:   return "too big";
        case FILES_ERR_ARG:       return "bad argument";
        default:                  return "unknown";
    }
}


// ---- Demo / self-test (used by main.c for the demonstration) ----
// The test files use the .TST extension on purpose, so they never show up in the
// song menu (only .SNG files are listed).
void files_demo(void) {
    static uint8_t buf[FILES_SONG_MAX_BYTES];
    printf("\n--- SD card demo ---\n");

    files_status_t st = files_init();
    printf("1. mount:          %s\n", files_status_str(st));
    if (st != FILES_OK) return;

    // 2. Songs already on the card (from an earlier run, or copied from a computer).
    files_entry_t list[FILES_MAX_LISTED];
    size_t count = 0;
    st = files_list_songs(list, FILES_MAX_LISTED, &count);
    printf("2. songs on card:  %s, %u found\n", files_status_str(st), (unsigned)count);
    for (size_t i = 0; i < count; i++) {
        size_t n = 0;
        st = files_read_song_bytes(list[i].name, buf, sizeof buf, &n);
        if (st != FILES_OK) {
            printf("   %-12s %s\n", list[i].name, files_status_str(st));
            continue;
        }
        printf("   %-12s %u bytes: \"", list[i].name, (unsigned)n);
        for (size_t k = 0; k < n && k < 24; k++)
            putchar((buf[k] >= 32 && buf[k] < 127) ? buf[k] : '.');
        printf("%s\"\n", n > 24 ? "..." : "");
    }

    // 3. Boot counter: proves data survives a reset or a power cycle.
    char text[24];
    unsigned boots = 0;
    if (files_read_song("BOOTS.TST", text, sizeof text) == FILES_OK)
        sscanf(text, "boot %u", &boots);
    boots++;
    snprintf(text, sizeof text, "boot %u", boots);
    st = files_write_song("BOOTS.TST", text);
    printf("3. boot counter:   wrote \"%s\": %s\n", text, files_status_str(st));

    // 4. Binary round trip, with zero bytes in the data on purpose.
    static const uint8_t bin[] = {0x01, 0x00, 0xFF, 0x7F, 0x00, 0x80};
    uint8_t back[sizeof bin];
    size_t n = 0;
    st = files_write_song_bytes("BINARY.TST", bin, sizeof bin);
    if (st == FILES_OK) st = files_read_song_bytes("BINARY.TST", back, sizeof back, &n);
    printf("4. binary file:    %s, %u bytes, %s\n", files_status_str(st), (unsigned)n,
           (st == FILES_OK && n == sizeof bin && memcmp(back, bin, n) == 0) ? "MATCH" : "MISMATCH");
    printf("--- end of SD demo ---\n");
}
