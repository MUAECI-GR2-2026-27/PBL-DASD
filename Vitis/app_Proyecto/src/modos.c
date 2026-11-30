#include "xparameters.h"
#include "sleep.h"
#include "MY_IP_FILTRO_V1.h"
#include "MY_IP_MOD_SELECT_2.h"
#include "modulos.h"

#define ADDRESS_MS  XPAR_MY_IP_MOD_SELECT_2_0_BASEADDR
#define RESET_MS    MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG0_OFFSET
#define ESTADO_MS   MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG1_OFFSET
#define OPCION_MS   MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG2_OFFSET
#define APP_MS      MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG3_OFFSET
#define PI_MS       MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG4_OFFSET
#define MENU_MS     MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG5_OFFSET
#define CONSIGNA_MS MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG6_OFFSET
#define DUTY_MS     MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG7_OFFSET
#define KP_MS       MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG8_OFFSET
#define KI_MS       MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG9_OFFSET

#define RESET_FILTRO   MY_IP_FILTRO_V1_S00_AXI_SLV_REG0_OFFSET
#define VENTANA_FILTRO MY_IP_FILTRO_V1_S00_AXI_SLV_REG1_OFFSET

/* Valor de registro. Ajustar al reloj y a las unidades de FILTRO_V1. */
#define VENTANA_CONTROLES 20000

static const unsigned filtros[] = {
    XPAR_MY_IP_FILTRO_V1_2_BASEADDR, /* VIS */
    XPAR_MY_IP_FILTRO_V1_3_BASEADDR, /* menos */
    XPAR_MY_IP_FILTRO_V1_4_BASEADDR, /* mas */
    XPAR_MY_IP_FILTRO_V1_5_BASEADDR, /* SW1 */
    XPAR_MY_IP_FILTRO_V1_6_BASEADDR, /* SW0 */
    XPAR_MY_IP_FILTRO_V1_7_BASEADDR  /* REG */
};

void modos_init(void)
{
    unsigned cantidad = sizeof filtros / sizeof filtros[0];

    for (unsigned i = 0; i < cantidad; i++) {
        MY_IP_FILTRO_V1_mWriteReg(filtros[i], RESET_FILTRO, 1);
        MY_IP_FILTRO_V1_mWriteReg(filtros[i], VENTANA_FILTRO, VENTANA_CONTROLES);
    }
    usleep(10);
    for (unsigned i = 0; i < cantidad; i++)
        MY_IP_FILTRO_V1_mWriteReg(filtros[i], RESET_FILTRO, 0);

    /* Deja que las entradas filtradas se estabilicen antes de arrancar. */
    usleep(20000);
    MY_IP_MOD_SELECT_2_mWriteReg(ADDRESS_MS, RESET_MS, 1);
    usleep(10);
    MY_IP_MOD_SELECT_2_mWriteReg(ADDRESS_MS, RESET_MS, 0);
}

void modos_leer(Selector *s)
{
    s->estado = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, ESTADO_MS);
    s->opcion = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, OPCION_MS);
    s->app = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, APP_MS);
    s->pi = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, PI_MS);
    s->menu = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, MENU_MS);
    s->consigna = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, CONSIGNA_MS);
    s->duty = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, DUTY_MS);
    s->kp10 = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, KP_MS);
    s->ki = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, KI_MS);
}

int modos_funcion(const Selector *s)
{
    if (s->estado == EST_EJECUCION && s->app <= APP_A4)
        return (int)s->app;
    return APP_STOP;
}