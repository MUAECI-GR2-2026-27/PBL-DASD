#include "xparameters.h"
#include "xiic_l.h"
#include "sleep.h"
#include "MY_IP_SERVO.h"

#define MAX_POT 2177

// Cada mando tiene su propio bus I2C, y la dirección es diferente, ya que el primero obliga al segundo a cambiarla.
static const unsigned buses[] = {XPAR_AXI_IIC_2_BASEADDR, XPAR_AXI_IIC_3_BASEADDR};
static const u8 direcciones[] = {0x50, 0x51};
static int listo[2];

// Lee un potenciómetro y lo escala al rango pedido. Devuelve -1 si falla I2C.
int potenciometro_leer(unsigned mando, int escala)
{
    // Localizamos la pareja de bus y dirección del mando.
    unsigned base = buses[mando];
    u8 direccion = direcciones[mando];
    u8 datos[2];

    // Seleccionamos el registro de lectura al arrancar o tras un fallo.
    if (!listo[mando]) {
        u8 registro = 0;
        if (XIic_Send(base, direccion, &registro, 1, XIIC_STOP) != 1)
            return -1;
        listo[mando] = 1;
    }

    // Si faltan bytes, volveremos a seleccionar el registro en la próxima lectura.
    if (XIic_Recv(base, direccion, datos, 2, XIIC_STOP) != 2) {
        listo[mando] = 0;
        return -1;
    }

    // El valor tiene 12 bits. MAX_POT es el máximo medido.
    int lectura = ((datos[0] & 0x0F) << 8) | datos[1];
    if (lectura > MAX_POT)
        lectura = MAX_POT;
    return lectura * escala / MAX_POT;
}

// Salida del servo. Frecuencia de 50 Hz, y tipo 2 porque es el FUTABA.
#define SERVO_BASE XPAR_MY_IP_SERVO_0_BASEADDR
#define RESET      MY_IP_SERVO_S00_AXI_SLV_REG0_OFFSET
#define POSICION   MY_IP_SERVO_S00_AXI_SLV_REG1_OFFSET
#define FRECUENCIA MY_IP_SERVO_S00_AXI_SLV_REG2_OFFSET
#define TIPO       MY_IP_SERVO_S00_AXI_SLV_REG3_OFFSET

static int ultimo_angulo = -1;

// Envía al servo un ángulo entre 0 y 180 grados.
void servo_posicion(int grados)
{
    // Al perder el mando llega -1 y volvemos a 0 grados.
    if (grados < 0)
        grados = 0;
    if (grados > 180)
        grados = 180;

    // El generador PWM mantiene la posición entre escrituras para no mandar la misma posición dos veces.
    if (grados != ultimo_angulo) {
        MY_IP_SERVO_mWriteReg(SERVO_BASE, POSICION, grados);
        ultimo_angulo = grados;
    }
}

// Configura el PWM del servo y lo lleva a su posición inicial.
void servo_init(void)
{
    // El valor 2 selecciona el tipo de servo de este montaje.
    MY_IP_SERVO_mWriteReg(SERVO_BASE, RESET, 1);
    MY_IP_SERVO_mWriteReg(SERVO_BASE, FRECUENCIA, 50);
    MY_IP_SERVO_mWriteReg(SERVO_BASE, TIPO, 2);
    // Damos tiempo para aplicar la configuración.
    usleep(10);
    MY_IP_SERVO_mWriteReg(SERVO_BASE, RESET, 0);
    usleep(10);
    ultimo_angulo = -1;
    servo_posicion(0);
}