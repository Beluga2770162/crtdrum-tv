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
    double fase = 0, previo = 0, ruido = 0;
    for (int i = 0; i < MUESTRAS; i++) {
        double t = (double)i / HZ, v = 0;
        r = r * 1664525u + 1013904223u;
        double nuevo = (r >> 16) / 32768.0 - 1.0;
        if (tipo == BOMBO) {             /* bombo saturado */
            fase += 6.283185307 * (42 + 160 * exp(-t * 35)) / HZ;
            v = tanh(3.5 * sin(fase)) * exp(-t * 9);
        } else if (tipo == CAJA) {       /* caja con compuerta, estilo 80s */
            fase += 6.283185307 * 180 / HZ;
            double puerta = t < 0.22 ? 1 : exp(-(t - 0.22) * 60);
            v = tanh(2.0 * (0.8 * nuevo * exp(-t * 7) + 0.6 * sin(fase) * exp(-t * 20))) * puerta;
        } else if (tipo == PLATILLO) {   /* metalico y digital */
            if (i % 3 == 0) ruido = nuevo;
            v = 0.45 * (ruido - previo) * (sin(6.283185307 * 7300 * t) > 0 ? 1 : 0.3) * exp(-t * 40);
            previo = ruido;
        } else {                         /* tom laser */
            fase += 6.283185307 * (90 + 700 * exp(-t * 18)) / HZ;
            v = 0.8 * tanh(2.5 * sin(fase)) * exp(-t * 8);
        }
        if (i > MUESTRAS - 480) v *= (MUESTRAS - 1 - i) / 480.0;  /* sin chasquido */
        if (v > 1) v = 1;
        if (v < -1) v = -1;
        buf[i] = (int16_t)(v * 30000);
    }
}

/* Base en bucle: 2 compases a 110 bpm, bajo en La menor y arpegio */
#define PASO 6544                /* una semicorchea */
#define BASE (PASO * 32)

static void generar_base(int16_t *buf)
{
    static const int raiz[8] = { 33, 33, 33, 33, 29, 29, 31, 31 };
    static const int arp[4]  = { 0, 7, 12, 15 };
    double f1 = 0, f2 = 0, fa = 0, lp = 0;
    for (int i = 0; i < BASE; i++) {
        int paso = i / PASO, k = i % PASO;
        double t = (double)k / HZ;
        double borde = k < 96 ? k / 96.0 : k > PASO - 480 ? (PASO - 1 - k) / 480.0 : 1;
        int n = raiz[paso / 4] + (paso % 4 == 2 ? 12 : 0);
        double hz = 440.0 * pow(2.0, (n - 69) / 12.0);
        f1 += hz / HZ;       f1 -= floor(f1);
        f2 += hz * 1.008 / HZ; f2 -= floor(f2);
        fa += 440.0 * pow(2.0, (raiz[paso / 4] + 24 + arp[paso % 4] - 69) / 12.0) / HZ;
        fa -= floor(fa);
        double sierra = f1 + f2 - 1.0;
        lp += (0.04 + 0.25 * exp(-t * 25)) * (sierra - lp);   /* filtro que se cierra */
        double v = (0.75 * tanh(2.0 * lp) + 0.12 * (fa < 0.25 ? 1 : -0.33) * exp(-t * 14)) * borde;
        buf[i] = (int16_t)(v * 26000);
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
