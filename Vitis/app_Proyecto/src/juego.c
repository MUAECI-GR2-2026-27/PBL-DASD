#include "oled96.h"
#include "modulos.h"

#define PALA_ALTO 12
#define RADIO 2
#define GOLES 5
#define CAMPO_ARRIBA 24
#define CAMPO_ABAJO 63
#define PALA_IZQUIERDA 8
#define PALA_DERECHA 119
#define PALA_Y_MIN (CAMPO_ARRIBA + 1)
#define PALA_Y_MAX (CAMPO_ABAJO - PALA_ALTO)

static int palas[2], goles[2];
static int x, y, vx, vy;
static int palas_dibujadas[2], x_dibujada, y_dibujada;

static void saque(int sentido)
{
    x = 64;
    y = (CAMPO_ARRIBA + CAMPO_ABAJO) / 2;
    vx = sentido;
    vy = sentido;
}

void juego_inicio(void)
{
    goles[0] = goles[1] = 0;
    palas[0] = palas[1] = (PALA_Y_MIN + PALA_Y_MAX) / 2;
    palas_dibujadas[0] = palas_dibujadas[1] = -1;
    x_dibujada = -1;
    saque(1);
    for (int col = 0; col < 128; col++) {
        oledSetPixel(col, CAMPO_ARRIBA, 1);
        oledSetPixel(col, CAMPO_ABAJO, 1);
    }
    pantalla_linea(0, "JUEGO: ESPERA");
}

static int acercar(int actual, int objetivo, int paso)
{
    if (actual + paso < objetivo)
        return actual + paso;
    if (actual - paso > objetivo)
        return actual - paso;
    return objetivo;
}

static int mover_pelota(void)
{
    int x_anterior = x;
    x += vx;
    y += vy;

    if (y <= CAMPO_ARRIBA + 1 + RADIO || y >= CAMPO_ABAJO - 1 - RADIO)
        vy = -vy;

    int jugador;
    if (vx < 0) {
        jugador = 0;
    } else {
        jugador = 1;
    }
    int linea, toca;
    if (jugador == 0) {
        linea = PALA_IZQUIERDA;
        toca = x_anterior - RADIO > linea && x - RADIO <= linea;
    } else {
        linea = PALA_DERECHA;
        toca = x_anterior + RADIO < linea && x + RADIO >= linea;
    }

    if (toca && y + RADIO >= palas[jugador] && y - RADIO < palas[jugador] + PALA_ALTO) {
        x = jugador == 0 ? linea + RADIO + 1 : linea - RADIO - 1;
        vx = -vx;
    } else if (x + RADIO < 0) {
        goles[1]++;
        saque(-1);
        return 1;
    } else if (x - RADIO >= 128) {
        goles[0]++;
        saque(1);
        return 1;
    }
    return 0;
}

void juego_paso(int pala1, int pala2, int nivel, int velocidad)
{
    if (goles[0] == GOLES || goles[1] == GOLES)
        return;

    int paso = nivel == 0 ? 8 : (nivel == 1 ? 4 : 2);
    int recorrido = PALA_Y_MAX - PALA_Y_MIN;
    palas[0] = acercar(palas[0], PALA_Y_MIN + pala1 * recorrido / 100, paso);
    palas[1] = acercar(palas[1], PALA_Y_MIN + pala2 * recorrido / 100, paso);

    if (velocidad < 1)
        velocidad = 1;
    else if (velocidad > 8)
        velocidad = 8;

    for (int pixel = 0; pixel < velocidad; pixel++) {
        if (mover_pelota())
            break;
    }
}

int juego_consigna(void)
{
    int diferencia = goles[0] - goles[1];
    if (diferencia > 0)
        return 40 + 8 * diferencia;
    if (diferencia < 0)
        return -40 + 8 * diferencia;
    return 0;
}

int juego_servo(void)
{
    if (x <= 0)
        return 0;
    if (x >= 127)
        return 180;
    return (x * 180 + 63) / 127;
}

static int pixel_pala(int col, int fila)
{
    if (col == PALA_IZQUIERDA)
        return fila >= palas[0] && fila < palas[0] + PALA_ALTO;
    if (col == PALA_DERECHA)
        return fila >= palas[1] && fila < palas[1] + PALA_ALTO;
    return 0;
}

static void pelota(int cx, int cy, int encendida)
{
    for (int fila = cy - RADIO; fila <= cy + RADIO; fila++) {
        for (int col = cx - RADIO; col <= cx + RADIO; col++) {
            if (fila > CAMPO_ARRIBA && fila < CAMPO_ABAJO && col >= 0 && col < 128)
                oledSetPixel(col, fila, encendida || pixel_pala(col, fila));
        }
    }
}

void juego_dibujar(void)
{
    char texto[] = "A4  J1=0 J2=0";
    texto[7] = '0' + goles[0];
    texto[12] = '0' + goles[1];
    if (goles[0] == GOLES)
        pantalla_linea(0, "A4 GANA J1");
    else if (goles[1] == GOLES)
        pantalla_linea(0, "A4 GANA J2");
    else
        pantalla_linea(0, texto);

    if (x_dibujada >= 0 && (x != x_dibujada || y != y_dibujada))
        pelota(x_dibujada, y_dibujada, 0);

    for (int jugador = 0; jugador < 2; jugador++) {
        int col;
        if (jugador == 0) {
            col = PALA_IZQUIERDA;
        } else {
            jugador = PALA_DERECHA;
        }
        int antes = palas_dibujadas[jugador];
        int ahora = palas[jugador];
        for (int i = 0; i < PALA_ALTO; i++) {
            int vieja = antes + i;
            int nueva = ahora + i;
            if (antes >= 0 && (vieja < ahora || vieja >= ahora + PALA_ALTO))
                oledSetPixel(col, vieja, col >= x - RADIO && col <= x + RADIO && vieja >= y - RADIO && vieja <= y + RADIO);
            if (antes < 0 || nueva < antes || nueva >= antes + PALA_ALTO)
                oledSetPixel(col, nueva, 1);
        }
        palas_dibujadas[jugador] = ahora;
    }

    if (x != x_dibujada || y != y_dibujada)
        pelota(x, y, 1);
    x_dibujada = x;
    y_dibujada = y;
}