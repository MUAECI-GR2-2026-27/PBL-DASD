#include "app.h"
#include "xil_io.h"
#include "xparameters.h"
#include "sleep.h"

#include "MY_IP_DC_MOTOR.h"
#include "MY_IP_FILTRO_V1.h"
#include "MY_IP_HALL_T2.h"


#define ADDRESS_DC       XPAR_MY_IP_DC_MOTOR_0_BASEADDR
#define RESET_DC         MY_IP_DC_MOTOR_S00_AXI_SLV_REG0_OFFSET
#define DIRECCION_DC     MY_IP_DC_MOTOR_S00_AXI_SLV_REG1_OFFSET
#define FREQ_PWM_DC      MY_IP_DC_MOTOR_S00_AXI_SLV_REG2_OFFSET
#define DUTY_CYCLE_DC    MY_IP_DC_MOTOR_S00_AXI_SLV_REG4_OFFSET

#define ADDRESS_FILTRO_0 XPAR_MY_IP_FILTRO_V1_0_BASEADDR
#define ADDRESS_FILTRO_1 XPAR_MY_IP_FILTRO_V1_1_BASEADDR
#define RESET_FILTRO     MY_IP_FILTRO_V1_S00_AXI_SLV_REG0_OFFSET
#define VENTANA_FILTRO   MY_IP_FILTRO_V1_S00_AXI_SLV_REG1_OFFSET

#define ADDRESS_HALL     XPAR_MY_IP_HALL_T2_0_BASEADDR
#define RESET_HALL       MY_IP_HALL_T2_S00_AXI_SLV_REG0_OFFSET
#define RPM_INSTANT_HALL MY_IP_HALL_T2_S00_AXI_SLV_REG2_OFFSET

#define ADDRESS_PI       XPAR_REG_PI_10000_FR_0_BASEADDR
#define RESET_PI         0x0
#define ENABLE_PI        0x4
#define CONSIGNA_PI      0x100
#define KP_PI            0x104
#define KI_PI            0x108

#define Q16 65536 // Factor de escala para el PI: 1.0 = 65536 = 2^16
#define MUESTRAS_PARADO 5

static int direccion = 1;
static int salida_activa;
static int pi_activo;
static int referencia;
static int muestras_parado;

// Activa o corta el PWM del driver cuando cambia su estado. Para parar el motor o configurar el sentido, el regulador debe estar deshabilitado y el PWM cortado.
static void salida_habilitar(int habilitar)
{
    if (salida_activa == habilitar)
        return;

    // El reset del driver está activo a nivel alto.
    MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, RESET_DC, !habilitar);
    salida_activa = habilitar;
    if (habilitar) {
        // Restauramos el sentido y la frecuencia del PWM al salir del reset.
        usleep(10);
        MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, DIRECCION_DC, direccion);
        MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, FREQ_PWM_DC, 500);
        usleep(10);
    }
}

// Arranca el driver con la salida cortada y pone a punto la lectura del Hall.
void motor_init(void)
{
    // El reset del driver deja sin PWM el motor. El Hall usa otro reset.
    MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, RESET_DC, 1);
    MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, DIRECCION_DC, direccion);
    MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, FREQ_PWM_DC, 500);
    // El PI empieza deshabilitado y con velocidad objetivo cero.
    Xil_Out32(ADDRESS_PI + ENABLE_PI, 0);
    Xil_Out32(ADDRESS_PI + CONSIGNA_PI, 0);
    // Programamos la misma ventana para los dos canales del Hall.
    const unsigned filtros[] = {ADDRESS_FILTRO_0, ADDRESS_FILTRO_1};
    for (int i = 0; i < 2; i++) {
        unsigned base = filtros[i];
        MY_IP_FILTRO_V1_mWriteReg(base, VENTANA_FILTRO, 100);
        usleep(10);

        // Aplicamos un pulso de reset a cada filtro.
        MY_IP_FILTRO_V1_mWriteReg(base, RESET_FILTRO, 1);
        usleep(10);
        MY_IP_FILTRO_V1_mWriteReg(base, RESET_FILTRO, 0);
        usleep(10);
    }

    // Arrancamos el contador que mide las RPM.
    MY_IP_HALL_T2_mWriteReg(ADDRESS_HALL, RESET_HALL, 1);
    usleep(10);
    MY_IP_HALL_T2_mWriteReg(ADDRESS_HALL, RESET_HALL, 0);
    usleep(10);
}

// Deshabilita el regulador y borra la última referencia de velocidad.
static void parar_pi(void)
{
    if (pi_activo) {
        Xil_Out32(ADDRESS_PI + ENABLE_PI, 0);
        pi_activo = 0;
    }
    if (referencia != 0) {
        Xil_Out32(ADDRESS_PI + CONSIGNA_PI, 0);
        referencia = 0;
    }
}

// Corta el PWM y reinicia el control de parada.
void motor_parar(void)
{
    salida_habilitar(0);
    parar_pi();
    muestras_parado = 0;
}

// Habilita el PWM que viene del selector de Vivado.
void motor_manual(void)
{
    // El selector de la FPGA pone el duty en el cable que va al driver.
    parar_pi();
    muestras_parado = 0;
    salida_habilitar(1);
}

static unsigned kp = 210, ki = 882;
static int ganancias_escritas;

// Escribe las ganancias guardadas en el formato que espera el PI.
static void escribir_ganancias(void)
{
    // El PI recibe Q16.16. En el menú guardamos Kp y Ki en centésimas.
    Xil_Out32(ADDRESS_PI + KP_PI, kp * Q16 / 100);
    Xil_Out32(ADDRESS_PI + KI_PI, ki * Q16 / 100);
    ganancias_escritas = 1;
}

// Aplica el perfil de ganancias cuando cambia alguna de ellas.
void motor_ajustar_pi(unsigned kp_cent, unsigned ki_cent)
{
    if (!ganancias_escritas || kp_cent != kp || ki_cent != ki) {
        kp = kp_cent;
        ki = ki_cent;
        escribir_ganancias();
    }
}

// Lee el Hall y redondea la velocidad a RPM enteras.
unsigned motor_rpm(void)
{
    unsigned lectura = MY_IP_HALL_T2_mReadReg(ADDRESS_HALL, RPM_INSTANT_HALL);
    return (lectura + Q16 / 2) >> 16;
}

// Devuelve el duty del driver, o cero si está deshabilitado.
unsigned motor_duty(void)
{
    if (!salida_activa)
        return 0;
    return MY_IP_DC_MOTOR_mReadReg(ADDRESS_DC, DUTY_CYCLE_DC);
}

// Indica si el driver y el regulador están activos a la vez.
int motor_en_marcha(void)
{
    return salida_activa && pi_activo;
}

// Actualiza la velocidad y espera a que el motor se pare antes de invertir.
void motor_pedir_rpm(int rpm)
{
    if (rpm == 0) {
        motor_parar();
        return;
    }
    // Limitamos la magnitud a 100 RPM en ambos sentidos.
    if (rpm > LIMITE_RPM)
        rpm = LIMITE_RPM;
    if (rpm < -LIMITE_RPM)
        rpm = -LIMITE_RPM;

    // Antes de invertir, esperamos cinco lecturas seguidas por debajo de 1 RPM. Volvemos a dar PWM en la siguiente llamada.
    int sentido = rpm > 0;
    if (sentido != direccion) {
        salida_habilitar(0);
        parar_pi();
        // Leemos el valor Q16.16 sin redondear para comprobar el umbral.
        unsigned velocidad = MY_IP_HALL_T2_mReadReg(ADDRESS_HALL, RPM_INSTANT_HALL);
        if (velocidad >= Q16) {
            muestras_parado = 0;
        } else if (++muestras_parado >= MUESTRAS_PARADO) {
            // Cambiamos el sentido con el PWM todavía cortado.
            direccion = sentido;
            // MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, DIRECCION_DC, direccion);
            salida_habilitar(0);
            salida_habilitar(1);
            
            muestras_parado = 0;
        }
        return;
    }

    muestras_parado = 0;
    // La dirección va al driver. El PI recibe una velocidad positiva.
    int magnitud = rpm;
    if (rpm < 0)
        magnitud = -rpm;
    if (!pi_activo) {
        // El reset borra el acumulador del PI. Recuperamos las ganancias y escribimos la consigna antes de habilitar el regulador.
        Xil_Out32(ADDRESS_PI + RESET_PI, 1);
        usleep(10);
        Xil_Out32(ADDRESS_PI + RESET_PI, 0);
        // El PI solo arranca cuando tiene cargadas las ganancias y las RPM.
        escribir_ganancias();
        Xil_Out32(ADDRESS_PI + CONSIGNA_PI, magnitud * Q16);
        salida_habilitar(1);
        Xil_Out32(ADDRESS_PI + ENABLE_PI, 1);
        // A partir de aquí basta con cambiar la referencia.
        pi_activo = 1;
    } else if (magnitud != referencia) {
        Xil_Out32(ADDRESS_PI + CONSIGNA_PI, magnitud * Q16);
    }
    referencia = magnitud;
}