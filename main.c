
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <string.h>

PSP_MODULE_INFO("Mario Remastered", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272

static unsigned int __attribute__((aligned(16))) displayList[262144];

typedef struct {
    unsigned int color;
    short x, y, z;
} Vertex;

float marioX = 40.0f;
float marioY = 190.0f;
float velocityY = 0.0f;
int grounded = 1;

void drawRect(int x, int y, int w, int h, unsigned int color) {
    Vertex vertices[2] = {
        {color, x, y, 0},
        {color, x + w, y + h, 0}
    };

    sceGuColor(0xFFFFFFFF);
    sceGuDrawArray(
        GU_SPRITES,
        GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
        2, 0, vertices
    );
}

void initGraphics(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, displayList);

    sceGuDrawBuffer(GU_PSM_8888, (void*)0, 512);
    sceGuDispBuffer(480, 272, (void*)0x88000, 512);
    sceGuOffset(2048 - 240, 2048 - 136);
    sceGuViewport(2048, 2048, 480, 272);
    sceGuScissor(0, 0, 480, 272);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);

    sceGuFinish();
    sceGuSync(0, 0);

    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

void drawScene(void) {
    sceGuClearColor(0xFFFFC878);
    sceGuClear(GU_COLOR_BUFFER_BIT);

    // Cielo y nubes
    drawRect(35, 35, 55, 18, 0xFFFFFFFF);
    drawRect(300, 55, 65, 18, 0xFFFFFFFF);

    // Suelo
    drawRect(0, 230, 480, 42, 0xFF38B838);

    // Bloques
    for (int i = 0; i < 6; i++)
        drawRect(130 + i * 32, 150, 30, 30, 0xFF2080E8);

    // Tubería
    drawRect(350, 195, 48, 35, 0xFF20B820);
    drawRect(345, 188, 58, 9, 0xFF30D030);

    // Mario provisional
    drawRect((int)marioX, (int)marioY, 18, 26, 0xFF2020E8);
}

int main(void) {
    initGraphics();

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);

    while (1) {
        SceCtrlData pad;
        sceCtrlReadBufferPositive(&pad, 1);

        if (pad.Buttons & PSP_CTRL_LEFT)
            marioX -= 2.0f;

        if (pad.Buttons & PSP_CTRL_RIGHT)
            marioX += 2.0f;

        if ((pad.Buttons & PSP_CTRL_CROSS) && grounded) {
            velocityY = -8.0f;
            grounded = 0;
        }

        velocityY += 0.35f;
        marioY += velocityY;

        if (marioY >= 204.0f) {
            marioY = 204.0f;
            velocityY = 0.0f;
            grounded = 1;
        }

        if (marioX < 0) marioX = 0;
        if (marioX > 462) marioX = 462;

        sceGuStart(GU_DIRECT, displayList);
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
