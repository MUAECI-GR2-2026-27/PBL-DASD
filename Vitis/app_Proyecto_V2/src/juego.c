#include "oled96.h"
#include "app.h"

#define PALA_ALTO 12
#define RADIO 2
#define GOLES 5
#define VELOCIDAD_PELOTA 4 // Píxeles por actualización del juego.
#define CAMPO_ARRIBA 24
#define CAMPO_ABAJO 63
#define PALA_IZQUIERDA 8
#define PALA_DERECHA 119
#define PALA_Y_MIN (CAMPO_ARRIBA + 1)
#define PALA_Y_MAX (CAMPO_ABAJO - PALA_ALTO)

typedef struct {
    int x, y, ancho, alto;
} Rectangulo;

static const int columnas_pala[] = {PALA_IZQUIERDA, PALA_DERECHA};
static int palas[2], goles[2];
static int x, y, vx, vy;
static Rectangulo dibujo_anterior[3];

// Coloca la pelota en el centro y fija la dirección del saque.
static void saque(int sentido)
{
    x = 64;
    y = (CAMPO_ARRIBA + CAMPO_ABAJO) / 2;
    vx = sentido;
    vy = sentido;
}

// Reinicia el marcador y prepara el campo para una nueva partida.
void juego_inicio(void)
{
    goles[0] = goles[1] = 0;
    palas[0] = palas[1] = (PALA_Y_MIN + PALA_Y_MAX) / 2;
    // La pantalla se ha limpiado antes de entrar al juego.
    for (int i = 0; i < 3; i++)
        dibujo_anterior[i] = (Rectangulo){0};
    saque(1);

    // Dibuja las dos líneas fijas del campo.
    for (int col = 0; col < 128; col++) {
        oledSetPixel(col, CAMPO_ARRIBA, 1);
        oledSetPixel(col, CAMPO_ABAJO, 1);
    }
    pantalla_linea(0, "JUEGO: ESPERA");
}

// Mueve las palas y actualiza la pelota hasta el próximo fotograma.
void juego_paso(int pala1, int pala2, int nivel)
{
    // Al llegar a cinco goles, dejamos visible el marcador final.
    if (goles[0] == GOLES || goles[1] == GOLES)
        return;

    // Con aviso o alarma cuesta más desplazar las palas.
    int paso = 8;
    if (nivel == 1)
        paso = 4;
    else if (nivel == 2)
        paso = 2;

    // Cada mando indica un porcentaje del recorrido de su pala.
    int mandos[] = {pala1, pala2};
    for (int i = 0; i < 2; i++) {
        int objetivo = PALA_Y_MIN + mandos[i] * (PALA_Y_MAX - PALA_Y_MIN) / 100;
        int movimiento = objetivo - palas[i];

        // Limitamos lo que puede moverse en un fotograma.
        if (movimiento > paso)
            movimiento = paso;
        if (movimiento < -paso)
            movimiento = -paso;
        palas[i] += movimiento;
    }

    // Avanzamos de píxel en píxel para comprobar todos los rebotes.
    for (int pixel = 0; pixel < VELOCIDAD_PELOTA; pixel++) {
        int x_anterior = x;
        x += vx;
        y += vy;

        // Las líneas de arriba y abajo invierten la velocidad vertical.
        if (y <= CAMPO_ARRIBA + 1 + RADIO || y >= CAMPO_ABAJO - 1 - RADIO)
            vy = -vy;

        // Comprobamos si el borde cruza la columna de la pala que tiene delante.
        int jugador = vx > 0;
        int linea = columnas_pala[jugador];
        int borde = vx * RADIO;
        int cruza;
        if (jugador == 0)
            cruza = x_anterior + borde > linea && x + borde <= linea;
        else
            cruza = x_anterior + borde < linea && x + borde >= linea;

        // Solo hay rebote si la pelota también coincide con la altura de la pala.
        if (cruza && y + RADIO >= palas[jugador] && y - RADIO < palas[jugador] + PALA_ALTO) {
            if (jugador == 0)
                x = linea + RADIO + 1;
            else
                x = linea - RADIO - 1;
            vx = -vx;
        }

        // Si sale entera por un lado, marca el jugador de enfrente.
        if (x + RADIO < 0 || x - RADIO >= 128) {
            if (x < 0) {
                goles[1]++;
                saque(-1);
            } else {
                goles[0]++;
                saque(1);
            }
            break;
        }
    }
}

// Traduce la ventaja en el marcador a una referencia de RPM con signo.
int juego_consigna(void)
{
    // El signo marca el sentido del motor y el empate lo para.
    int diferencia = goles[0] - goles[1];
    if (diferencia > 0)
        return 40 + 8 * diferencia;
    if (diferencia < 0)
        return -40 + 8 * diferencia;
    return 0;
}

// Convierte la posición horizontal de la pelota en un ángulo de 0 a 180 grados.
int juego_servo(void)
{
    // Mientras la pelota sale del campo, el servo se queda en el extremo.
    if (x <= 0)
        return 0;
    if (x >= 127)
        return 180;
    return (x * 180 + 63) / 127;
}

// Repasamos solo donde había o hay una figura. El píxel queda encendido
// si pertenece a la pelota o a alguna pala, aunque se hayan cruzado.
static void repasar(Rectangulo zona, const Rectangulo figuras[3])
{
    for (int y = zona.y; y < zona.y + zona.alto; y++) {
        for (int x = zona.x; x < zona.x + zona.ancho; x++) {
            // La pelota puede salir por los lados al marcar un gol.
            if (x < 0 || x >= 128 || y <= CAMPO_ARRIBA || y >= CAMPO_ABAJO)
                continue;

            // Basta con que una figura tape el píxel para encenderlo.
            int encendido = 0;
            for (int i = 0; i < 3; i++) {
                Rectangulo r = figuras[i];
                if (x >= r.x && x < r.x + r.ancho && y >= r.y && y < r.y + r.alto) {
                    encendido = 1;
                    break;
                }
            }
            oledSetPixel(x, y, encendido);
        }
    }
}

// Actualiza el marcador y redibuja las figuras que se han movido.
void juego_dibujar(void)
{
    // Cada jugador marca de 0 a 5, así que cada gol ocupa un carácter.
    char texto[] = "A4  J1=0 J2=0";
    texto[7] = '0' + goles[0];
    texto[12] = '0' + goles[1];
    // El aviso de victoria sustituye al marcador al terminar.
    if (goles[0] == GOLES)
        pantalla_linea(0, "A4 GANA J1");
    else if (goles[1] == GOLES)
        pantalla_linea(0, "A4 GANA J2");
    else
        pantalla_linea(0, "%s", texto);

    // Dos palas de un píxel de ancho y una pelota cuadrada.
    Rectangulo figuras[] = {
        {PALA_IZQUIERDA, palas[0], 1, PALA_ALTO},
        {PALA_DERECHA, palas[1], 1, PALA_ALTO},
        {x - RADIO, y - RADIO, 2 * RADIO + 1, 2 * RADIO + 1}
    };

    // Revisamos la zona que queda libre y la que se acaba de ocupar.
    for (int i = 0; i < 3; i++) {
        Rectangulo anterior = dibujo_anterior[i];
        Rectangulo nueva = figuras[i];
        if (anterior.ancho == 0 || anterior.x != nueva.x || anterior.y != nueva.y) {
            repasar(anterior, figuras);
            repasar(nueva, figuras);
        }
        dibujo_anterior[i] = nueva;
    }
}