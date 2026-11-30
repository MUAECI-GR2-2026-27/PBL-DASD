/******************************************************************************
* Copyright (C) 2023 Advanced Micro Devices, Inc. All Rights Reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/
#include "xparameters.h"
#include "modulos.h"
#include "sleep.h"
#include "xil_io.h"
#include "MY_IP_SERVO.h"

#define DIR_SERVO      XPAR_MY_IP_SERVO_0_BASEADDR
#define REG_RESET      MY_IP_SERVO_S00_AXI_SLV_REG0_OFFSET
#define REG_POS_GRADOS MY_IP_SERVO_S00_AXI_SLV_REG1_OFFSET
#define REG_FREC_PWM   MY_IP_SERVO_S00_AXI_SLV_REG2_OFFSET
#define REG_TIPO_SERVO MY_IP_SERVO_S00_AXI_SLV_REG3_OFFSET

static int posicion_anterior = -1;

void servo_posicion(int grados)
{
    if (grados < 0)
        grados = 0;
    else if (grados > 180)
        grados = 180;

    if (grados != posicion_anterior) {
        MY_IP_SERVO_mWriteReg(DIR_SERVO, REG_POS_GRADOS, grados);
        posicion_anterior = grados;
    }
}

void servo_init(void)
{
    MY_IP_SERVO_mWriteReg(DIR_SERVO, REG_RESET, 1);
    MY_IP_SERVO_mWriteReg(DIR_SERVO, REG_FREC_PWM, 50);
    MY_IP_SERVO_mWriteReg(DIR_SERVO, REG_TIPO_SERVO, 2);
    usleep(10);
    MY_IP_SERVO_mWriteReg(DIR_SERVO, REG_RESET, 0);
    usleep(10);
    posicion_anterior = -1;
    servo_posicion(0);
}