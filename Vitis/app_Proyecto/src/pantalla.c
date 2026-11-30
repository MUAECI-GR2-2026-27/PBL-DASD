#include <stdint.h>
#include "oled96.h"
#include "modulos.h"

#define MUESTRAS 60
#define Y_MIN    34
#define Y_MAX    61

static int dibujo[2][MUESTRAS];
static int siguiente;
static int y_anterior[2];
static char lineas[8][17];

void pantalla_inicio(void)
{
    oledInit(IIC_SLAVE_ADDR, OLED_128x64, 0, 0);
    pantalla_limpiar();
}

void pantalla_limpiar(void)
{
    oledFill(0);
    for (int fila = 0; fila < 8; fila++)
        lineas[fila][0] = '\0';
}

void pantalla_linea(int fila, char *texto)
{
    char linea[17];
    int i = 0, cambio = 0;

    while (i < 16 && texto[i] != '\0') {
        linea[i] = texto[i];
        i++;
    }
    for (; i < 16; i++)
        linea[i] = ' ';
    linea[16] = '\0';

    for (i = 0; i < 16; i++) {
        if (lineas[fila][i] != linea[i])
            cambio = 1;
        lineas[fila][i] = linea[i];
    }
    if (cambio)
        oledWriteString(0, fila, linea, FONT_NORMAL);
}

void graficas_inicio(void)
{
    siguiente = 0;
    y_anterior[0] = y_anterior[1] = Y_MAX;
    for (int panel = 0; panel < 2; panel++) {
        for (int y = Y_MIN; y <= Y_MAX + 1; y++)
            oledSetPixel(panel * 64 + 1, y, 1);
        for (int x = 0; x < MUESTRAS; x++) {
            dibujo[panel][x] = 0;
            oledSetPixel(panel * 64 + x + 2, Y_MAX + 1, 1);
        }
    }
}

static void graficar(int panel, unsigned valor, unsigned maximo)
{
    if (valor > maximo)
        valor = maximo;
    int y = Y_MAX - (int)(valor * (Y_MAX - Y_MIN) / maximo);
    int previa = siguiente == 0 ? y : y_anterior[panel];
    int primero = previa < y ? previa : y;
    int ultimo = previa > y ? previa : y;
    int puntos = 0;
    for (int fila = primero; fila <= ultimo; fila++)
        puntos |= (int)1 << (fila - Y_MIN);

    int cambios = dibujo[panel][siguiente] ^ puntos;
    for (int bit = 0; cambios != 0; bit++, cambios >>= 1) {
        if (cambios & 1)
            oledSetPixel(panel * 64 + siguiente + 2, Y_MIN + bit,
                         (puntos >> bit) & 1);
    }
    dibujo[panel][siguiente] = puntos;
    y_anterior[panel] = y;
}

void graficas_paso(unsigned valor1, unsigned max1, unsigned valor2, unsigned max2)
{
    graficar(0, valor1, max1);
    graficar(1, valor2, max2);
    siguiente = (siguiente + 1) % MUESTRAS;
}