#include <stdlib.h>
#include "app.h"
#include "xparameters.h"
#include "sleep.h"
#include "xiic_l.h"
#include "MY_IP_RGB.h"
#include "MY_IP_DS18B20.h"

#define TEMP_BASE              XPAR_MY_IP_DS18B20_0_BASEADDR
#define TEMP_ENTERA            MY_IP_DS18B20_S00_AXI_SLV_REG1_OFFSET
#define TEMP_DECIMAL           MY_IP_DS18B20_S00_AXI_SLV_REG2_OFFSET

#define DIR_RGB                XPAR_MY_IP_RGB_0_BASEADDR
#define RESET_RGB              MY_IP_RGB_S00_AXI_SLV_REG0_OFFSET
#define FREQ_RGB               MY_IP_RGB_S00_AXI_SLV_REG1_OFFSET
#define DUTY_ROJO              MY_IP_RGB_S00_AXI_SLV_REG2_OFFSET
#define DUTY_VERDE             MY_IP_RGB_S00_AXI_SLV_REG3_OFFSET
#define DUTY_AZUL              MY_IP_RGB_S00_AXI_SLV_REG4_OFFSET

#define ADDRESS_IIC            XPAR_AXI_IIC_1_BASEADDR
#define ADDRESS_INA219         0x40

#define INA219_REG_CONFIG      (0x00)
#define INA219_REG_BUSVOLTAGE  (0x02)
#define INA219_REG_CURRENT     (0x04)
#define INA219_REG_CALIBRATION (0x05)

#define FRECUENCIA_RGB         2000

#define TEMP_AVISO_C           30
#define TEMP_ALARMA_C          40
#define CORRIENTE_AVISO_MA     250
#define CORRIENTE_ALARMA_MA    350


static int color_actual[3] = {-1, -1, -1};
static int ina_activo;

// Cambia los tres canales del LED con los porcentajes de PWM pedidos.
static void rgb_escribir(int rojo, int verde, int azul)
{
    // Si el color coincide, se sigue sacando el mismo PWM.
    if (color_actual[0] == rojo && color_actual[1] == verde && color_actual[2] == azul)
        return;

    MY_IP_RGB_mWriteReg(DIR_RGB, DUTY_ROJO, rojo);
    MY_IP_RGB_mWriteReg(DIR_RGB, DUTY_VERDE, verde);
    MY_IP_RGB_mWriteReg(DIR_RGB, DUTY_AZUL, azul);
    // Guardamos el nuevo color para la siguiente lectura.
    color_actual[0] = rojo;
    color_actual[1] = verde;
    color_actual[2] = azul;
}

// Envía un valor de 16 bits a un registro del INA219.
static int ina_escribir(u8 reg, int dato)
{
    // El sensor recibe primero el registro y luego el byte más alto.
    u8 bytes[] = {reg, (u8)(dato >> 8), (u8)dato};
    return XIic_Send(ADDRESS_IIC, ADDRESS_INA219, bytes, 3, XIIC_STOP) == 3;
}

// Lee dos bytes de un registro del INA219 y comprueba la transferencia.
static int ina_leer(u8 reg, int *dato)
{
    u8 bytes[2];
    // Elegimos el registro y pedimos sus dos bytes.
    if (XIic_Send(ADDRESS_IIC, ADDRESS_INA219, &reg, 1, XIIC_STOP) != 1 ||
        XIic_Recv(ADDRESS_IIC, ADDRESS_INA219, bytes, 2, XIIC_STOP) != 2)
        return 0;

    // El primer byte recibido es el más significativo.
    *dato = (bytes[0] << 8) | bytes[1];
    return 1;
}

// Reinicia y calibra el INA219 para las lecturas de corriente y tensión.
static int ina_configurar(void)
{
    // Reset del INA219 y 1 unidad de corriente por cada 50 µA.
    if (!ina_escribir(INA219_REG_CONFIG, 0x8000))
        return 0;
    usleep(1000);
    return ina_escribir(INA219_REG_CALIBRATION, 0x2000) && ina_escribir(INA219_REG_CONFIG, 0x07FF);
}

// Arranca el LED RGB e intenta configurar el sensor de corriente.
void mediciones_init(void)
{
    MY_IP_RGB_mWriteReg(DIR_RGB, RESET_RGB, 1);
    usleep(10);
    MY_IP_RGB_mWriteReg(DIR_RGB, RESET_RGB, 0);
    usleep(10);
    MY_IP_RGB_mWriteReg(DIR_RGB, FREQ_RGB, FRECUENCIA_RGB);
    // Al arrancar, el azul indica que aún se están preparando las medidas.
    rgb_escribir(0, 0, 50);
    ina_activo = ina_configurar();
}

// Actualiza las medidas y ajusta el LED al nivel de aviso o alarma.
void mediciones_leer(Medidas *m)
{
    // Vivado entrega la parte entera con signo y la fracción aparte.
    int entera = MY_IP_DS18B20_mReadReg(TEMP_BASE, TEMP_ENTERA);
    int decimal = MY_IP_DS18B20_mReadReg(TEMP_BASE, TEMP_DECIMAL);
    if (entera >= 128)
        entera -= 256;

    // Cada unidad de la parte decimal vale 1/16 °C. Al actualizar, vaciamos las otras medidas.
    *m = (Medidas){.temperatura_c = entera + decimal / 16.0};

    int corriente_bruta, bus;
    if (!ina_activo) {
        // Después de un fallo, esta vuelta solo intenta reconectar el INA219.
        ina_activo = ina_configurar();
    } else if (!ina_leer(INA219_REG_CURRENT, &corriente_bruta) || !ina_leer(INA219_REG_BUSVOLTAGE, &bus)) {
        ina_activo = 0;
    } else {
        // Pasamos el registro de corriente de 16 bits a un entero con signo.
        if (corriente_bruta >= 32768)
            corriente_bruta -= 65536;
        m->corriente_ma = corriente_bruta / 20;

        // El bus tiene pasos de 4 mV y el bit 0 marca desbordamiento.
        m->tension_mv = (bus >> 3) * 4;
        if (bus & 1)
            m->ina_valido = -1;
        else
            m->ina_valido = 1;
    }

    // La alarma usa la magnitud de la corriente, en ambos sentidos.
    int corriente = abs(m->corriente_ma);
    // El rojo indica que se ha superado un límite de temperatura o corriente, o que el INA219 ha desbordado.
    if (m->temperatura_c >= TEMP_ALARMA_C || corriente >= CORRIENTE_ALARMA_MA || m->ina_valido < 0) {
        m->nivel = 2;
        rgb_escribir(50, 0, 0);
        return;
    }
    // El morado indica que el INA219 no ha dado una medida.
    if (!m->ina_valido) {
        m->nivel = 2;
        rgb_escribir(30, 0, 30);
        return;
    }

    // El aviso afecta al movimiento de las palas antes de llegar a alarma.
    if (m->temperatura_c >= TEMP_AVISO_C || corriente >= CORRIENTE_AVISO_MA)
        m->nivel = 1;

    // Convertimos ambas medidas en porcentajes. El calor cuenta desde aproximadamente 24 °C.
    int calor = 0;
    if (m->temperatura_c > 24.0f)
        calor = (int)((m->temperatura_c - 24.0f) * 100.0f / (TEMP_ALARMA_C - 24.0f));
    int consumo = corriente * 100 / CORRIENTE_ALARMA_MA;

    // El mayor porcentaje hace pasar el LED de verde a amarillo y rojo.
    int nivel = consumo;
    if (calor > consumo)
        nivel = calor;
    if (nivel < 50)
        rgb_escribir(nivel, 50, 0);
    else
        rgb_escribir(50, 100 - nivel, 0);
}