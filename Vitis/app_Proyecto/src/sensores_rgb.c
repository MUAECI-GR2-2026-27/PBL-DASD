/******************************************************************************
* Copyright (C) 2023 Advanced Micro Devices, Inc. All Rights Reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/
#include <stdint.h>
#include <stdio.h>
#include "modulos.h"
#include "xparameters.h"
#include "xil_io.h"
#include "sleep.h"
#include "xiic_l.h"
#include "MY_IP_RGB.h"
#include "MY_IP_DS18B20.h"

/* Mismo mapa que el lector anterior: parte entera y nibble fraccionario.
 * Si el wrapper nuevo cambia el mapa, ajustar estos dos offsets.
 */
#define TEMP_BASE                   XPAR_MY_IP_DS18B20_0_BASEADDR
#define TEMP_ENTERA                 MY_IP_DS18B20_S00_AXI_SLV_REG1_OFFSET
#define TEMP_DECIMAL                MY_IP_DS18B20_S00_AXI_SLV_REG2_OFFSET

#define DIR_RGB                     XPAR_MY_IP_RGB_0_BASEADDR
#define RESET_RGB                   MY_IP_RGB_S00_AXI_SLV_REG0_OFFSET
#define FREQ_RGB                    MY_IP_RGB_S00_AXI_SLV_REG1_OFFSET
#define DUTY_ROJO                   MY_IP_RGB_S00_AXI_SLV_REG2_OFFSET
#define DUTY_VERDE                  MY_IP_RGB_S00_AXI_SLV_REG3_OFFSET
#define DUTY_AZUL                   MY_IP_RGB_S00_AXI_SLV_REG4_OFFSET

#define ADDRESS_IIC                 XPAR_AXI_IIC_1_BASEADDR
#define ADDRESS_INA219              0x40

#define INA219_REG_CONFIG           (0x00)
#define INA219_REG_BUSVOLTAGE       (0x02)
#define INA219_REG_CURRENT          (0x04)
#define INA219_REG_CALIBRATION      (0x05)

#define FRECUENCIA_RGB              2000 

#define TEMP_AVISO_C                30
#define TEMP_ALARMA_C               40
#define CORRIENTE_AVISO_MA          250
#define CORRIENTE_ALARMA_MA         350


static int color_actual[3] = {101, 101, 101};
static int ina_activo;

static void rgb_escribir(int rojo, int verde, int azul)
{
    if (color_actual[0] != rojo)
        MY_IP_RGB_mWriteReg(DIR_RGB, DUTY_ROJO, rojo);
    if (color_actual[1] != verde)
        MY_IP_RGB_mWriteReg(DIR_RGB, DUTY_VERDE, verde);
    if (color_actual[2] != azul)
        MY_IP_RGB_mWriteReg(DIR_RGB, DUTY_AZUL, azul);
    color_actual[0] = rojo;
    color_actual[1] = verde;
    color_actual[2] = azul;
}

static int ina_escribir(u8 reg, int dato)
{
    u8 bytes[] = {reg, (u8)(dato >> 8), (u8)dato};
    return XIic_Send(ADDRESS_IIC, ADDRESS_INA219, bytes, 3, XIIC_STOP) == 3;
}

static int ina_leer(u8 reg, int *dato)
{
    u8 bytes[2];
    if (XIic_Send(ADDRESS_IIC, ADDRESS_INA219, &reg, 1, XIIC_STOP) != 1 || XIic_Recv(ADDRESS_IIC, ADDRESS_INA219, bytes, 2, XIIC_STOP) != 2)
        return 0;

    *dato = (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
    return 1;
}

static int ina_configurar(void)
{
    if (!ina_escribir(INA219_REG_CONFIG, 0x8000))
        return 0;
    usleep(1000);
    return ina_escribir(INA219_REG_CALIBRATION, 0x2000) && ina_escribir(INA219_REG_CONFIG, 0x07FF);
}

void sensores_rgb_init(void)
{
    MY_IP_RGB_mWriteReg(DIR_RGB, RESET_RGB, 1);
    usleep(10);
    MY_IP_RGB_mWriteReg(DIR_RGB, RESET_RGB, 0);
    MY_IP_RGB_mWriteReg(DIR_RGB, FREQ_RGB, FRECUENCIA_RGB);
    rgb_escribir(0, 0, 50);
    ina_activo = ina_configurar();
}

static unsigned porcentaje(int dato, int inicio, int fin)
{
    if (dato <= inicio)
        return 0;
    if (dato >= fin)
        return 100;
    return (dato - inicio) * 100 / (fin - inicio);
}

void sensores_rgb_leer(Medidas *m)
{
    int entera = MY_IP_DS18B20_mReadReg(TEMP_BASE, TEMP_ENTERA);
    int decimal = MY_IP_DS18B20_mReadReg(TEMP_BASE, TEMP_DECIMAL);
    m->temp16 = (int)(entera * 16 + decimal);
    m->corriente_ma = 0;
    m->tension_mv = 0;
    m->ina_valido = 0;

    int corriente, bus;
    if (!ina_activo) {
        ina_activo = ina_configurar();
    } else if (ina_leer(INA219_REG_CURRENT, &corriente) && ina_leer(INA219_REG_BUSVOLTAGE, &bus)) {
        int raw = (int)corriente;
        if (raw >= 32768)
            raw -= 65536;
        m->corriente_ma = raw / 20;
        m->tension_mv = (bus >> 3) * 4;
        m->ina_valido = (bus & 1) ? -1 : 1;
    } else {
        ina_activo = 0;
    }

    int ma;
    if (m->corriente_ma < 0) {
        ma = -m->corriente_ma;
    } else {
        ma = m->corriente_ma;
    }
    int temp = porcentaje(m->temp16, 24 * 16, TEMP_ALARMA_C * 16);
    int intensidad = porcentaje(ma, 0, CORRIENTE_ALARMA_MA);
    int nivel_rgb;
    if (temp > intensidad) {
        nivel_rgb = temp;
    } else {
        nivel_rgb = intensidad;
    }
    m->nivel = 0;

    if (m->temp16 >= TEMP_ALARMA_C * 16 || ma >= CORRIENTE_ALARMA_MA ||
        m->ina_valido < 0) {
        m->nivel = 2;
        rgb_escribir(50, 0, 0);
    } else if (!m->ina_valido) {
        m->nivel = 2;
        rgb_escribir(30, 0, 30);
    } else {
        if (m->temp16 >= TEMP_AVISO_C * 16 || ma >= CORRIENTE_AVISO_MA)
            m->nivel = 1;
        int rojo, verde;
        if (nivel_rgb < 50) {
            rojo = nivel_rgb;
            verde = 50;
        } else {
            rojo = 50;
            verde = 100 - nivel_rgb;
        }
        rgb_escribir(rojo, verde, 0);
    }
}