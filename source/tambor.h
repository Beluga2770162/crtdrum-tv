/* Sonidos de tambor sintetizados y deteccion de golpes */
#ifndef TAMBOR_H
#define TAMBOR_H
#include <stdint.h>
#include <math.h>

#define HZ        48000
#define MUESTRAS  19200          /* 0.4 s; multiplo de 16 (32 bytes) */
#define NUM_TAMB  4
enum { BOMBO, CAJA, PLATILLO, TOM };

static void generar(int tipo, int16_t *buf)
{
    uint32_t r = 22222;          /* ruido pseudoaleatorio */
    double fase = 0, previo = 0;
    for (int i = 0; i < MUESTRAS; i++) {
        double t = (double)i / HZ, v = 0;
        r = r * 1664525u + 1013904223u;
        double ruido = (r >> 16) / 32768.0 - 1.0;
        if (tipo == BOMBO) {
            fase += 6.283185307 * (45 + 105 * exp(-t * 30)) / HZ;
            v = sin(fase) * exp(-t * 11);
        } else if (tipo == CAJA) {
            fase += 6.283185307 * 190 / HZ;
            v = 0.7 * ruido * exp(-t * 18) + 0.4 * sin(fase) * exp(-t * 25);
        } else if (tipo == PLATILLO) {
            v = 0.5 * (ruido - previo) * exp(-t * 55);   /* ruido agudo */
            previo = ruido;
        } else {
            fase += 6.283185307 * (110 + 90 * exp(-t * 12)) / HZ;
            v = sin(fase) * exp(-t * 9);
        }
        if (i > MUESTRAS - 480) v *= (MUESTRAS - 1 - i) / 480.0;  /* sin chasquido */
        if (v > 1) v = 1;
        if (v < -1) v = -1;
        buf[i] = (int16_t)(v * 30000);
    }
}

/* Detector: espera a que la aceleracion (en g) pase el umbral y llegue a su pico */
typedef struct { float pico; int armado; } Golpe;

static float detectar(Golpe *d, float g, float umbral)
{
    if (!d->armado) { if (g < 1.4f) d->armado = 1; return 0; }
    if (g > umbral && g >= d->pico) { d->pico = g; return 0; }
    if (d->pico > 0) {
        float p = d->pico;
        d->pico = 0;
        d->armado = 0;
        return p;
    }
    return 0;
}

static int volumen(float pico, float umbral)
{
    int v = 120 + (int)((pico - umbral) * 90);
    return v > 255 ? 255 : v;
}
#endif
