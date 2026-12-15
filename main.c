#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <string.h>
#include "mario_texture.h"

PSP_MODULE_INFO("Mario Remastered", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512

static unsigned int __attribute__((aligned(16))) displayList[262144];

typedef struct {
    unsigned int color;
    short x, y, z;
} ColorVertex;

typedef struct {
    float u, v;
    short x, y, z;
} TextureVertex;

static float marioX = 40.0f;
static float marioY = 198.0f;
static float velocityY = 0.0f;
static int grounded = 1;
static int facingLeft = 0;
static int animFrame = 0;
static int animTimer = 0;
static int animMode = 0; /* 0 idle, 1 move, 2 jump, 3 crouch */

static void drawRect(int x, int y, int w, int h, unsigned int color) {
    ColorVertex vertices[2] = {
        {color, (short)x, (short)y, 0},
        {color, (short)(x + w), (short)(y + h), 0}
    };

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_SPRITES,
        GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
        2, 0, vertices);
}

static void drawMarioFrame(int sx, int sy, int sw, int sh) {
    TextureVertex vertices[2];
    float u0 = (float)sx;
    float v0 = (float)sy;
    float u1 = (float)(sx + sw);
    float v1 = (float)(sy + sh);
    int drawX = (int)marioX;
    int drawY = (int)marioY;

    vertices[0].u = facingLeft ? u1 : u0;
    vertices[0].v = v0;
    vertices[0].x = (short)drawX;
    vertices[0].y = (short)drawY;
    vertices[0].z = 0;

    vertices[1].u = facingLeft ? u0 : u1;
    vertices[1].v = v1;
    vertices[1].x = (short)(drawX + sw);
    vertices[1].y = (short)(drawY + sh);
    vertices[1].z = 0;

    sceGuEnable(GU_TEXTURE_2D);
    sceGuColor(0xFFFFFFFF);
    sceGuDrawArray(GU_SPRITES,
        GU_TEXTURE_32BITF | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
        2, 0, vertices);
    sceGuDisable(GU_TEXTURE_2D);
}

static void updateAnimation(int moving, int crouching) {
    int oldMode = animMode;

    if (!grounded) animMode = 2;
    else if (crouching) animMode = 3;
    else if (moving) animMode = 1;
    else animMode = 0;

    if (animMode != oldMode) {
        animFrame = 0;
        animTimer = 0;
    }

    if (animMode == 1) {
        if (++animTimer >= 8) {
            animTimer = 0;
            animFrame = (animFrame + 1) % 3;
        }
    } else {
        animFrame = 0;
    }
}

static void drawMario(void) {
    int sx = 0;
    int sy = 0;

    switch (animMode) {
        case 1: /* Move: three frames from the JSON animation */
            if (animFrame == 0) sx = 64;
            else if (animFrame == 1) sx = 128;
            else sx = 96;
            break;
        case 2: /* Jump */
            sx = 192;
            break;
        case 3: /* Crouch */
            sx = 32;
            break;
        default: /* Idle */
            sx = 0;
            break;
    }

    drawMarioFrame(sx, sy, 32, 32);
}

static void initGraphics(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, displayList);

    sceGuDrawBuffer(GU_PSM_8888, (void*)0, BUF_WIDTH);
    sceGuDispBuffer(SCREEN_W, SCREEN_H, (void*)0x88000, BUF_WIDTH);
    sceGuOffset(2048 - (SCREEN_W / 2), 2048 - (SCREEN_H / 2));
    sceGuViewport(2048, 2048, SCREEN_W, SCREEN_H);
    sceGuScissor(0, 0, SCREEN_W, SCREEN_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);

    sceGuTexMode(GU_PSM_8888, 0, 0, GU_FALSE);
    sceGuTexImage(0, MARIO_TEX_WIDTH, MARIO_TEX_HEIGHT,
                  MARIO_TEX_WIDTH, marioTexture);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static void drawScene(void) {
    sceGuClearColor(0xFF78C8FF);
    sceGuClear(GU_COLOR_BUFFER_BIT);

    /* Nubes */
    drawRect(35, 35, 55, 18, 0xFFFFFFFF);
    drawRect(300, 55, 65, 18, 0xFFFFFFFF);

    /* Suelo y bloques provisionales */
    drawRect(0, 230, 480, 42, 0xFF38B838);
    for (int i = 0; i < 6; i++)
        drawRect(130 + i * 32, 150, 30, 30, 0xFF2080E8);

    /* Tuberia */
    drawRect(350, 195, 48, 35, 0xFF20B820);
    drawRect(345, 188, 58, 9, 0xFF30D030);

    drawMario();
}

int main(void) {
    initGraphics();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);

    while (1) {
        SceCtrlData pad;
        int moving = 0;
        int crouching;
        sceCtrlReadBufferPositive(&pad, 1);

        crouching = (pad.Buttons & PSP_CTRL_DOWN) ? 1 : 0;

        if (!crouching && (pad.Buttons & PSP_CTRL_LEFT)) {
            marioX -= 2.5f;
            facingLeft = 1;
            moving = 1;
        }
        if (!crouching && (pad.Buttons & PSP_CTRL_RIGHT)) {
            marioX += 2.5f;
            facingLeft = 0;
            moving = 1;
        }

        if ((pad.Buttons & PSP_CTRL_CROSS) && grounded && !crouching) {
            velocityY = -8.0f;
            grounded = 0;
        }

        velocityY += 0.35f;
        marioY += velocityY;
        if (marioY >= 198.0f) {
            marioY = 198.0f;
            velocityY = 0.0f;
            grounded = 1;
        }

        if (marioX < 0.0f) marioX = 0.0f;
        if (marioX > 448.0f) marioX = 448.0f;

        updateAnimation(moving, crouching);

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
