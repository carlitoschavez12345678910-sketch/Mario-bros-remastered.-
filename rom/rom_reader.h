#ifndef ROM_READER_H
#define ROM_READER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NES_HEADER_SIZE 16

typedef struct {
    unsigned char *data;
    unsigned int size;
    unsigned int prg_size;
    unsigned int chr_size;
    unsigned char mapper;
    unsigned char valid;
} NES_ROM;

static NES_ROM mario_rom;

static void nes_close(void) {
    if (mario_rom.data) {
        free(mario_rom.data);
    }

    memset(&mario_rom, 0, sizeof(mario_rom));
}

static int nes_load(const char *filename) {
    FILE *file = fopen(filename, "rb");

    if (!file)
        return 0;

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);

    if (size < NES_HEADER_SIZE) {
        fclose(file);
        return 0;
    }

    unsigned char header[NES_HEADER_SIZE];

    if (fread(header, 1, NES_HEADER_SIZE, file) != NES_HEADER_SIZE) {
        fclose(file);
        return 0;
    }

    if (memcmp(header, "NES\x1A", 4) != 0) {
        fclose(file);
        return 0;
    }

    unsigned int prg = header[4] * 16384;
    unsigned int chr = header[5] * 8192;

    unsigned int offset = NES_HEADER_SIZE;

    if (header[6] & 0x04)
        offset += 512;

    if (prg == 0 || size < (long)(offset + prg + chr)) {
        fclose(file);
        return 0;
    }

    unsigned char *data = malloc(prg + chr);

    if (!data) {
        fclose(file);
        return 0;
    }

    fseek(file, offset, SEEK_SET);

    if (fread(data, 1, prg + chr, file) != prg + chr) {
        free(data);
        fclose(file);
        return 0;
    }

    fclose(file);

    nes_close();

    mario_rom.data = data;
    mario_rom.size = prg + chr;
    mario_rom.prg_size = prg;
    mario_rom.chr_size = chr;
    mario_rom.mapper = (header[6] >> 4) | (header[7] & 0xF0);
    mario_rom.valid = 1;

    return 1;
}

#endif
