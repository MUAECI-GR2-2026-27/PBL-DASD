/******************************************************************************
* Copyright (C) 2023 Advanced Micro Devices, Inc. All Rights Reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/
#include "modulos.h"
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

static int direccion;
static int pi_activo;
static int motor_en_reset;
static int referencia;
static int muestras_parado;
static unsigned kp = 210, ki = 882;

static void configurar_driver(void)
{
    MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, DIRECCION_DC, direccion);
    MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, FREQ_PWM_DC, 500);
}

static void salida_habilitar(int habilitar)
{
    int reset = !habilitar;
    if (reset != motor_en_reset) {
        MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, RESET_DC, reset);
        motor_en_reset = reset;
        if (habilitar) {
            usleep(10);
            configurar_driver();
            usleep(10);
        }
    }
}

static void motor_referencia(int rpm)
{
    if (rpm != referencia) {
        Xil_Out32(ADDRESS_PI + CONSIGNA_PI, (unsigned)rpm * 65536);
        referencia = rpm;
    }
}

static void pi_habilitar(int habilitar)
{
    if (habilitar != pi_activo) {
        if (habilitar) {
            Xil_Out32(ADDRESS_PI + RESET_PI, 1);
            usleep(10);
            Xil_Out32(ADDRESS_PI + RESET_PI, 0);
            motor_ajustar_pi(kp, ki);
            Xil_Out32(ADDRESS_PI + CONSIGNA_PI, (unsigned)referencia * 65536);
        }
        Xil_Out32(ADDRESS_PI + ENABLE_PI, habilitar);
        pi_activo = habilitar;
    }
}

static void filtro_init(unsigned base)
{
    MY_IP_FILTRO_V1_mWriteReg(base, VENTANA_FILTRO, 100);
    usleep(10);
    MY_IP_FILTRO_V1_mWriteReg(base, RESET_FILTRO, 1);
    usleep(10);
    MY_IP_FILTRO_V1_mWriteReg(base, RESET_FILTRO, 0);
    usleep(10);
}

void motor_init(void)
{
    motor_en_reset = -1;
    referencia = -1;
    pi_activo = -1;
    muestras_parado = 0;
    salida_habilitar(0);
    pi_habilitar(0);
    motor_referencia(0);
    direccion = 1;
    configurar_driver();
    filtro_init(ADDRESS_FILTRO_0);
    filtro_init(ADDRESS_FILTRO_1);
    MY_IP_HALL_T2_mWriteReg(ADDRESS_HALL, RESET_HALL, 1);
    usleep(10);
    MY_IP_HALL_T2_mWriteReg(ADDRESS_HALL, RESET_HALL, 0);
    usleep(10);
}

void motor_parar(void)
{
    salida_habilitar(0);
    motor_referencia(0);
    pi_habilitar(0);
    muestras_parado = 0;
}

void motor_manual(void)
{
    /* El Hall queda activo para visualizar la velocidad en la OLED. */
    pi_habilitar(0);
    motor_referencia(0);
    muestras_parado = 0;
    salida_habilitar(1);
}

void motor_ajustar_pi(unsigned kp_cent, unsigned ki_cent)
{
    kp = kp_cent;
    ki = ki_cent;
    Xil_Out32(ADDRESS_PI + KP_PI, kp_cent * 65536 / 100);
    Xil_Out32(ADDRESS_PI + KI_PI, ki_cent * 65536 / 100);
}

static unsigned hall_q16(void)
{
    int raw = MY_IP_HALL_T2_mReadReg(ADDRESS_HALL, RPM_INSTANT_HALL);
    return raw;
}

unsigned motor_rpm(void)
{
    return (hall_q16() + 32768) >> 16;
}

unsigned motor_duty(void)
{
    if (motor_en_reset)
        return 0;
    return MY_IP_DC_MOTOR_mReadReg(ADDRESS_DC, DUTY_CYCLE_DC);
}

int motor_en_marcha(void)
{
    return !motor_en_reset && pi_activo;
}

/* Llamar cada 120 ms en FREE. La magnitud se entrega al PI y el signo al driver. */
void motor_pedir_rpm(int rpm)
{
    if (rpm == 0) {
        motor_parar();
        return;
    }

    if (rpm > 100)
        rpm = 100;
    if (rpm < -100)
        rpm = -100;
    
    int sentido;
    if (rpm > 0) {
        sentido = 1;
    } else {
        sentido = 0;
    }
    if (sentido != direccion) {
        salida_habilitar(0);
        motor_referencia(0);
        pi_habilitar(0);
        if (hall_q16() >= 65536) {
            muestras_parado = 0;
            return;
        }

        muestras_parado++;
        if (muestras_parado < 5)
            return;

        MY_IP_DC_MOTOR_mWriteReg(ADDRESS_DC, DIRECCION_DC, sentido);
        direccion = sentido;
        muestras_parado = 0;
        return;
    }

    muestras_parado = 0;
    if (rpm < 0) {
        rpm = -rpm;
    }
    motor_referencia(rpm);
    salida_habilitar(1);
    pi_habilitar(1);
}
