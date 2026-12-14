
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspkernel.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("Mario Remastered", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define W 480
#define H 272

static unsigned int __attribute__((aligned(16))) list[262144];

typedef struct {
    float x, y, vx, vy;
    int grounded;
} Mario;

Mario mario = {40, 180, 0, 0, 0};

int running = 1;

void drawRect(int x, int y, int w, int h, unsigned int color) {
    sceGuColor(color);
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT,
                   2, 0, (void[]){
        color, x, y, 0,
        color, x+w, y+h, 0
    });
}

void drawScene() {
    sceGuClearColor(0xFF78C8FF);
    sceGuClear(GU_COLOR_BUFFER_BIT);

    // Suelo
    drawRect(0, 230, 480, 42, 0xFF38B838);

    // Bloques
    for(int i=0; i<8; i++)
        drawRect(120+i*32, 150, 30, 30, 0xFF2080E8);

    // Tubería
    drawRect(350, 190, 50, 40, 0xFF20B820);

    // Mario
    drawRect((int)mario.x, (int)mario.y, 18, 26, 0xFF2020E8);
}

void initGraphics() {
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)0, 512);
    sceGuDispBuffer(W, H, (void*)0x88000, 512);
    sceGuDepthBuffer((void*)0x110000, 512);
    sceGuOffset(2048 - W/2, 2048 - H/2);
    sceGuViewport(2048, 2048, W, H);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, W, H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

int main() {
    initGraphics();

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    while(running) {
        SceCtrlData pad;
        sceCtrlReadBufferPositive(&pad, 1);

        mario.vx = 0;

        if(pad.Buttons & PSP_CTRL_LEFT) mario.vx = -2;
        if(pad.Buttons & PSP_CTRL_RIGHT) mario.vx = 2;

        if((pad.Buttons & PSP_CTRL_CROSS) && mario.grounded) {
            mario.vy = -8;
            mario.grounded = 0;
        }

        mario.vy += 0.35f;
        mario.x += mario.vx;
        mario.y += mario.vy;

        if(mario.y > 204) {
            mario.y = 204;
            mario.vy = 0;
            mario.grounded = 1;
        }

        if(mario.x < 0) mario.x = 0;
        if(mario.x > 462) mario.x = 462;

        sceGuStart(GU_DIRECT, list);
        drawScene();
        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
