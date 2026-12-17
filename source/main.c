/* CRT Drum TV: el Wiimote es la baqueta y el sonido sale por la tele */
#include <gccore.h>
#include <wiiuse/wpad.h>
#include <asndlib.h>
#include <math.h>
#include "tambor.h"

#define ANCHO 640
#define ALTO  240

static int16_t sonido[NUM_TAMB][MUESTRAS] __attribute__((aligned(32)));
static float   brillo[NUM_TAMB];
static int16_t base[BASE] __attribute__((aligned(32)));

static void tocar(int t, int vol)
{
    ASND_StopVoice(t + 1);
    ASND_SetVoice(t + 1, VOICE_MONO_16BIT, HZ, 0,
                  sonido[t], sizeof(sonido[t]), vol, vol, NULL);
    brillo[t] = 1.0f;
}

/* Cuatro columnas neon (bombo, caja, platillo, tom) */
static void dibujar(u32 *fb, int cuadro)
{
    static const int periodo[NUM_TAMB] = { 80, 40, 12, 56 };
    /* Y, Cb, Cr: magenta y cian alternados */
    static const int color[2][3] = { { 107, 202, 222 }, { 170, 166, 16 } };
    for (int y = 0; y < ALTO; y++) {
        u32 *linea = fb + y * (ANCHO / 2);
        for (int x = 0; x < ANCHO / 2; x++) {
            int t = x / 80, dentro = x % 80;
            int l = 16, cb = 128, cr = 128;
            if (dentro >= 8 && dentro < 72 &&
                (y + cuadro) % periodo[t] < periodo[t] / 2) {
                float k = 0.3f + 0.7f * brillo[t];
                const int *c = color[t & 1];
                l  = 16  + (int)((c[0] - 16) * k);
                cb = 128 + (int)((c[1] - 128) * k);
                cr = 128 + (int)((c[2] - 128) * k);
            }
            linea[x] = ((u32)l << 24) | ((u32)cb << 16) | ((u32)l << 8) | (u32)cr;
        }
    }
}

static float magnitud(float x, float y, float z)
{
    return sqrtf(x * x + y * y + z * z);
}

int main(void)
{
    u32 *fb[2];
    GXRModeObj *modo = &TVNtsc240Ds;
    Golpe control = {0, 0}, nunchuk = {0, 0};
    float umbral = 2.2f;
    int actual = 0, cuadro = 0, con_base = 0;

    VIDEO_Init();
    WPAD_Init();
    WPAD_SetDataFormat(WPAD_CHAN_0, WPAD_FMT_BTNS_ACC);
    AUDIO_Init(NULL);
    ASND_Init();
    ASND_Pause(0);

    for (int t = 0; t < NUM_TAMB; t++) {
        generar(t, sonido[t]);
        DCFlushRange(sonido[t], sizeof(sonido[t]));
    }
    generar_base(base);
    DCFlushRange(base, sizeof(base));

    for (int i = 0; i < 2; i++)
        fb[i] = (u32 *)MEM_K0_TO_K1(SYS_AllocateFramebuffer(modo));

    dibujar(fb[0], 0);
    VIDEO_Configure(modo);
    VIDEO_SetNextFramebuffer(fb[0]);
    VIDEO_SetBlack(FALSE);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    VIDEO_WaitVSync();

    while (1) {
        WPAD_ScanPads();
        u32 pulsado = WPAD_ButtonsDown(0), sostenido = WPAD_ButtonsHeld(0);
        WPADData *d = WPAD_Data(0);

        if ((pulsado & WPAD_BUTTON_HOME) || SYS_ResetButtonDown()) break;
        if ((pulsado & WPAD_BUTTON_PLUS)  && umbral > 1.6f) umbral -= 0.2f;
        if ((pulsado & WPAD_BUTTON_MINUS) && umbral < 3.4f) umbral += 0.2f;

        if (pulsado & WPAD_BUTTON_1) {
            con_base = !con_base;
            if (con_base)
                ASND_SetInfiniteVoice(0, VOICE_MONO_16BIT, HZ, 0,
                                      base, sizeof(base), 110, 110);
            else
                ASND_StopVoice(0);
        }

        float p = detectar(&control,
                           magnitud(d->gforce.x, d->gforce.y, d->gforce.z), umbral);
        if (p > 0) {
            int a = (sostenido & WPAD_BUTTON_A) != 0;
            int b = (sostenido & WPAD_BUTTON_B) != 0;
            tocar(a && b ? TOM : a ? PLATILLO : b ? BOMBO : CAJA, volumen(p, umbral));
        }

        if (d->exp.type == WPAD_EXP_NUNCHUK) {
            p = detectar(&nunchuk, magnitud(d->exp.nunchuk.gforce.x,
                                            d->exp.nunchuk.gforce.y,
                                            d->exp.nunchuk.gforce.z), umbral);
            if (p > 0)
                tocar((sostenido & WPAD_NUNCHUK_BUTTON_Z) ? TOM : BOMBO,
                      volumen(p, umbral));
        }

        actual ^= 1;
        dibujar(fb[actual], ++cuadro);
        for (int t = 0; t < NUM_TAMB; t++) brillo[t] *= 0.88f;

        VIDEO_SetNextFramebuffer(fb[actual]);
        VIDEO_Flush();
        VIDEO_WaitVSync();
    }

    ASND_End();
    VIDEO_SetBlack(TRUE);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    return 0;
}
