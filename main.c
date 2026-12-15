
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspge.h>
#include <string.h>

#include "rom/rom_reader.h"

PSP_MODULE_INFO("Mario Remastered", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272

static unsigned int __attribute__((aligned(16))) displayList[262144];

int main(void) {
    pspDebugScreenInit();

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);

    pspDebugScreenSetTextColor(0xFFFFFFFF);

    pspDebugScreenPrintf("MARIO REMASTERED PSP\n");
    pspDebugScreenPrintf("--------------------------\n\n");
    pspDebugScreenPrintf("Buscando SuperMarioBros.nes...\n\n");

    if (nes_load("ms0:/SuperMarioBros.nes")) {
        pspDebugScreenSetTextColor(0xFF00FF00);

        pspDebugScreenPrintf("ROM DETECTADA!\n\n");

        pspDebugScreenSetTextColor(0xFFFFFFFF);
        pspDebugScreenPrintf("PRG: %u bytes\n", mario_rom.prg_size);
        pspDebugScreenPrintf("CHR: %u bytes\n", mario_rom.chr_size);
        pspDebugScreenPrintf("Mapper: %u\n\n", mario_rom.mapper);

        pspDebugScreenPrintf("LECTURA COMPLETADA\n");
        pspDebugScreenPrintf("Motor Remastered en desarrollo.");
    } else {
        pspDebugScreenSetTextColor(0xFF0000FF);
        pspDebugScreenPrintf("NO SE PUDO LEER LA ROM.\n\n");
        pspDebugScreenSetTextColor(0xFFFFFFFF);
        pspDebugScreenPrintf("Coloca SuperMarioBros.nes\n");
        pspDebugScreenPrintf("en la raiz de la Memory Stick.");
    }

    while (1) {
        SceCtrlData pad;
        sceCtrlReadBufferPositive(&pad, 1);

        if (pad.Buttons & PSP_CTRL_START)
            break;

        sceDisplayWaitVblankStart();
    }

    nes_close();
    sceKernelExitGame();
    return 0;
}
