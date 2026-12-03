/**
 * Saves and loads songs
 * 
 *
 * @author Sunny Chung PUID: 00345 90482 Github: @SunnyChung291
 */

#ifndef FILES_H
#define FILES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FILES_SONG_DIR        "songs"   // folder at the card root
#define FILES_SONG_EXT        ".sng"
#define FILES_NAME_MAX        13        // 8.3 name + NUL, e.g. "TWINKLE.SNG"
#define FILES_MAX_LISTED      32        // songs the GUI menu can show
#define FILES_SONG_MAX_BYTES  144000      // largest song string read or written

typedef enum {
    FILES_OK = 0,
    FILES_ERR_NO_CARD,     // init/mount failed: no card, bad wiring, not FAT32
    FILES_ERR_NOT_READY,   // files_init() has not succeeded yet
    FILES_ERR_NOT_FOUND,   // song or /songs folder missing
    FILES_ERR_IO,          // open/read/write failed
    FILES_ERR_TOO_BIG,     // song larger than FILES_SONG_MAX_BYTES or the buffer
    FILES_ERR_ARG
} files_status_t;

// One song name, for the GUI song-selection menu.
typedef struct {
    char name[FILES_NAME_MAX];   // e.g. "TWINKLE.SNG"
} files_entry_t;

// Mount the card and create /songs if missing. Call once at startup.
files_status_t files_init(void);
bool           files_ready(void);
files_status_t files_deinit(void);

// List the .sng files in /songs. *count_out is the number filled (<= max_entries).
files_status_t files_list_songs(files_entry_t *entries, size_t max_entries,
                                size_t *count_out);

// Save the string from audio_save_song() as /songs/<name>. Overwrites.
files_status_t files_write_song(const char *name, const char *song_text);

// Read /songs/<name> into buf (NUL-terminated), ready for audio_load_song().
files_status_t files_read_song(const char *name, char *buf, size_t buf_len);

// Binary-safe versions (no NUL-termination assumed). Use these for raw song data.
files_status_t files_write_song_bytes(const char *name, const void *data, size_t len);
files_status_t files_read_song_bytes(const char *name, void *buf, size_t buf_len,
                                     size_t *len_out);

const char *files_status_str(files_status_t status);   // for debug prints

// Boot-time demo: mount, list songs, boot counter, binary round trip (prints to serial).
void files_demo(void);

#endif
