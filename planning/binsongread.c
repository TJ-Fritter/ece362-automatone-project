
#include <stdint.h>
#include <stdio.h>
#include <string.h>

const char BINSONGFILE[] = "/media/<linuxuser>/<sdcardlabel>/SONGS/DEMOSONG.ATS";
const char TEXTSONGFILE[] = "song.txt";


int main() {

    size_t buf_size = 0;
    uint8_t buf[144000];
    
    FILE *file = fopen(BINSONGFILE, "r");
    if(!file) return 1;

    uint8_t b;
    while(fread(buf+(buf_size++), 1, 1, file));

    fclose(file);

    file = fopen(TEXTSONGFILE, "w");
    printf("   Time       Tone      Volume\n");
    fprintf(file, "   Time       Tone      Volume\n");
    float tone, vol;
    size_t i;
    for(i = 0; i < buf_size; i += 12) {
        memcpy(&tone, buf+i+4, 4);
        memcpy(&vol, buf+i+8, 4);
        printf("%10u %10.5f %10.8f\n", *((uint32_t*) (buf+i)), tone, vol);
        fprintf(file, "%10u %10.5f %10.8f\n", *((uint32_t*) (buf+i)), tone, vol);
    }
    fclose(file);

    printf("# B read : %lu\n", buf_size);
    printf("# entries: %lu\n", i);

    return 0;
}
