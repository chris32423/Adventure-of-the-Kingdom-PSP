#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("Adventure of the Kingdom", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define W 480
#define H 272
#define BUF_W 512
#define LIST_SIZE (256 * 1024)

static unsigned int __attribute__((aligned(16))) list[LIST_SIZE / 4];
static unsigned int __attribute__((aligned(16))) fb0[BUF_W * H];
static unsigned int __attribute__((aligned(16))) fb1[BUF_W * H];
static unsigned int __attribute__((aligned(16))) zbuf[BUF_W * H];

typedef struct { unsigned int color; float x, y, z; } Vertex;

static float px = 42.0f, py = 180.0f, vx = 0.0f, vy = 0.0f;
static float enemyX[4] = {220, 340, 570, 760};
static float enemyY[4] = {210, 210, 210, 210};
static int enemyAlive[4] = {1,1,1,1};
static int coins[6] = {1,1,1,1,1,1};
static int score = 0, hp = 5, facing = 1, attackTimer = 0;
static int won = 0, lost = 0;
static float cameraX = 0.0f;
static int previousButtons = 0;

static void rect(float x, float y, float w, float h, unsigned int color) {
    Vertex *v = (Vertex *)sceGuGetMemory(4 * sizeof(Vertex));
    v[0] = (Vertex){color, x,     y,     0};
    v[1] = (Vertex){color, x + w, y,     0};
    v[2] = (Vertex){color, x,     y + h, 0};
    v[3] = (Vertex){color, x + w, y + h, 0};
    sceGuDrawArray(GU_TRIANGLE_STRIP,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        4, 0, v);
}

static void drawScene(void) {
    sceGuStart(GU_DIRECT, list);
    sceGuClearColor(0xFF76BDEB);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    /* Fondo y suelo */
    rect(0, 0, W, H, 0xFF76BDEB);
    rect(0, 224, W, 48, 0xFF388A35);

    /* Plataformas */
    rect(125-cameraX, 184, 82, 12, 0xFF8B5A2B);
    rect(285-cameraX, 158, 92, 12, 0xFF8B5A2B);
    rect(465-cameraX, 184, 100, 12, 0xFF8B5A2B);
    rect(650-cameraX, 164, 100, 12, 0xFF8B5A2B);

    /* Monedas */
    for (int i=0; i<6; i++) {
        float cx = (150.0f + i*112.0f) - cameraX;
        if (coins[i] && cx > -20 && cx < W+20) {
            rect(cx, 142 + (i%2)*18, 12, 12, 0xFF00DFFF);
            rect(cx+3, 145 + (i%2)*18, 6, 6, 0xFFFFFF80);
        }
    }

    /* Enemigos */
    for (int i=0; i<4; i++) {
        float ex = enemyX[i] - cameraX;
        if (enemyAlive[i] && ex > -30 && ex < W+30) {
            rect(ex, enemyY[i], 22, 18, 0xFF3030C8);
            rect(ex+4, enemyY[i]+4, 4, 4, 0xFFFFFFFF);
            rect(ex+14, enemyY[i]+4, 4, 4, 0xFFFFFFFF);
        }
    }

    /* Castillo y bandera al final */
    rect(820-cameraX, 130, 62, 94, 0xFF777777);
    rect(832-cameraX, 150, 14, 74, 0xFF555555);
    rect(856-cameraX, 150, 14, 74, 0xFF555555);
    rect(842-cameraX, 112, 28, 18, 0xFF2222DD);
    rect(846-cameraX, 94, 4, 36, 0xFF444444);

    /* Jugador */
    float sx = px - cameraX;
    rect(sx, py, 18, 26, 0xFF3030D8);
    rect(sx+4, py-8, 11, 10, 0xFFCC9966);
    rect(sx+3, py+20, 5, 6, 0xFF222222);
    rect(sx+12, py+20, 5, 6, 0xFF222222);

    /* Espada durante el ataque */
    if (attackTimer > 0) {
        if (facing > 0) rect(sx+18, py+7, 24, 5, 0xFFE0E0E0);
        else rect(sx-24, py+7, 24, 5, 0xFFE0E0E0);
    }

    /* Indicadores visuales: corazones y monedas */
    for (int i=0; i<hp; i++) rect(10+i*18, 10, 13, 12, 0xFF2222DD);
    for (int i=0; i<score && i<20; i++) rect(10+(i%10)*9, 30+(i/10)*8, 6, 5, 0xFF00DFFF);

    if (won) {
        rect(145, 92, 190, 62, 0xFF207020);
        rect(170, 112, 140, 8, 0xFFFFFFFF);
        rect(205, 130, 70, 8, 0xFFFFFFFF);
    } else if (lost) {
        rect(145, 92, 190, 62, 0xFF2020A0);
        rect(170, 112, 140, 8, 0xFFFFFFFF);
        rect(205, 130, 70, 8, 0xFFFFFFFF);
    }

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

static void resetGame(void) {
    px=42; py=180; vx=0; vy=0; cameraX=0;
    score=0; hp=5; won=0; lost=0; attackTimer=0;
    for (int i=0;i<4;i++) { enemyAlive[i]=1; enemyX[i]=(float[]){220,340,570,760}[i]; }
    for (int i=0;i<6;i++) coins[i]=1;
}

int main(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)0, BUF_W);
    sceGuDispBuffer(W, H, (void*)0x88000, BUF_W);
    sceGuDepthBuffer((void*)0x110000, BUF_W);
    sceGuOffset(2048-(W/2), 2048-(H/2));
    sceGuViewport(2048, 2048, W, H);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, W, H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    while (1) {
        SceCtrlData pad;
        sceCtrlReadBufferPositive(&pad, 1);
        int pressed = pad.Buttons & ~previousButtons;
        previousButtons = pad.Buttons;

        if ((pressed & PSP_CTRL_START) && (won || lost)) resetGame();

        if (!won && !lost) {
            vx = 0;
            if (pad.Buttons & PSP_CTRL_LEFT) { vx=-2.2f; facing=-1; }
            if (pad.Buttons & PSP_CTRL_RIGHT) { vx=2.2f; facing=1; }
            if (pad.Buttons & PSP_CTRL_RTRIGGER) vx *= 1.5f;

            if ((pressed & PSP_CTRL_CROSS) && py >= 197.0f) vy=-7.0f;
            if (pressed & PSP_CTRL_SQUARE) attackTimer=10;
            if (attackTimer>0) attackTimer--;

            px += vx;
            if (px < 0) px=0;
            if (px > 860) px=860;

            vy += 0.32f;
            py += vy;
            if (py > 198) { py=198; vy=0; }

            /* Plataformas */
            if (px+18 > 125 && px < 207 && py+26 >= 184 && py+26 <= 194 && vy>=0) { py=158; vy=0; }
            if (px+18 > 285 && px < 377 && py+26 >= 158 && py+26 <= 168 && vy>=0) { py=132; vy=0; }
            if (px+18 > 465 && px < 565 && py+26 >= 184 && py+26 <= 194 && vy>=0) { py=158; vy=0; }
            if (px+18 > 650 && px < 750 && py+26 >= 164 && py+26 <= 174 && vy>=0) { py=138; vy=0; }

            for (int i=0;i<6;i++) {
                float cx=150.0f+i*112.0f;
                if (coins[i] && px+18>cx-4 && px<cx+16 && py<170 && py+26>130) { coins[i]=0; score++; }
            }

            for (int i=0;i<4;i++) {
                if (!enemyAlive[i]) continue;
                float dx=px-enemyX[i];
                if (dx > -100 && dx < 100) enemyX[i] += (dx>0 ? 0.55f : -0.55f);
                if (attackTimer>0 && ((facing>0 && enemyX[i]>px && enemyX[i]<px+65) ||
                                      (facing<0 && enemyX[i]<px && enemyX[i]>px-65)) &&
                                      py < enemyY[i]+24 && py+26 > enemyY[i]) {
                    enemyAlive[i]=0; score+=2;
                } else if (px+18>enemyX[i] && px<enemyX[i]+22 && py+26>enemyY[i] && py<enemyY[i]+18) {
                    hp--; px = (px<enemyX[i]) ? px-22 : px+22;
                    if (hp<=0) lost=1;
                }
            }

            if (px > 800) won=1;
            cameraX = px - 180;
            if (cameraX<0) cameraX=0;
            if (cameraX>420) cameraX=420;
        }

        drawScene();
        if (pad.Buttons & PSP_CTRL_SELECT) break;
    }

    sceGuDisplay(GU_FALSE);
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
