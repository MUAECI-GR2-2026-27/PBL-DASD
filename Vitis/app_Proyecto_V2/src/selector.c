#include "xparameters.h"
#include "sleep.h"
#include "MY_IP_FILTRO_V1.h"
#include "MY_IP_MOD_SELECT_2.h"
#include "app.h"

#define ADDRESS_MS  XPAR_MY_IP_MOD_SELECT_2_0_BASEADDR
#define RESET_MS    MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG0_OFFSET
#define ESTADO_MS   MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG1_OFFSET
#define OPCION_MS   MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG2_OFFSET
#define APP_MS      MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG3_OFFSET
#define PI_MS       MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG4_OFFSET
#define MENU_MS     MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG5_OFFSET
#define CONSIGNA_MS MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG6_OFFSET
#define DUTY_MS     MY_IP_MOD_SELECT_2_S00_AXI_SLV_REG7_OFFSET

#define RESET_FILTRO   MY_IP_FILTRO_V1_S00_AXI_SLV_REG0_OFFSET
#define VENTANA_FILTRO MY_IP_FILTRO_V1_S00_AXI_SLV_REG1_OFFSET

// Valor de registro. Ajustar al reloj y a las unidades de FILTRO_V1.
#define VENTANA_CONTROLES 20000

#define SALIDA_FILTRO MY_IP_FILTRO_V1_S00_AXI_SLV_REG2_OFFSET
#define FILTRO_MAS XPAR_MY_IP_FILTRO_V1_2_BASEADDR
#define FILTRO_MENOS XPAR_MY_IP_FILTRO_V1_3_BASEADDR

// Orden y conexiones comprobados en el diseño que acompaña al BSP.
static const unsigned filtros[] = {
    FILTRO_MAS,
    FILTRO_MENOS,
    XPAR_MY_IP_FILTRO_V1_4_BASEADDR, // VIS
    XPAR_MY_IP_FILTRO_V1_5_BASEADDR, // REG
    XPAR_MY_IP_FILTRO_V1_6_BASEADDR, // SW0
    XPAR_MY_IP_FILTRO_V1_7_BASEADDR  // SW1
};

// Los valores de cada perfil se conservan mientras la placa esté encendida.
// Se guardan en centésimas: 210 representa 2,10.
static GananciasPI perfiles[NUM_PERFILES_PI] = {
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {210, 882}, {210, 882}
};

// Configura los filtros de los botones y reinicia el selector de Vivado.
void selector_init(void)
{
    unsigned cantidad = sizeof filtros / sizeof filtros[0];

    // Cargamos la ventana de antirrebote con cada filtro en reset.
    for (unsigned i = 0; i < cantidad; i++) {
        MY_IP_FILTRO_V1_mWriteReg(filtros[i], RESET_FILTRO, 1);
        MY_IP_FILTRO_V1_mWriteReg(filtros[i], VENTANA_FILTRO, VENTANA_CONTROLES);
    }
    // Esperamos antes de volver a activar los filtros.
    usleep(10);
    for (unsigned i = 0; i < cantidad; i++)
        MY_IP_FILTRO_V1_mWriteReg(filtros[i], RESET_FILTRO, 0);

    // Deja que las entradas filtradas se estabilicen antes de arrancar.
    usleep(20000);
    MY_IP_MOD_SELECT_2_mWriteReg(ADDRESS_MS, RESET_MS, 1);
    usleep(10);
    MY_IP_MOD_SELECT_2_mWriteReg(ADDRESS_MS, RESET_MS, 0);
}

// Lee los registros del selector y los reúne en una estructura.
Selector selector_leer(void)
{
    Selector s = {
        .estado   = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, ESTADO_MS),
        .opcion   = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, OPCION_MS),
        .app      = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, APP_MS),
        // Perfil guardado y valores que se ajustan desde la placa.
        .pi       = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, PI_MS),
        .menu     = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, MENU_MS),
        .consigna = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, CONSIGNA_MS),
        .duty     = MY_IP_MOD_SELECT_2_mReadReg(ADDRESS_MS, DUTY_MS)
    };
    return s;
}

// Devuelve las ganancias del perfil pedido, o cero si el índice es inválido.
GananciasPI selector_perfil_pi(unsigned numero)
{
    if (numero < NUM_PERFILES_PI)
        return perfiles[numero];
    return (GananciasPI){0, 0};
}

// Aplica los botones + y − al perfil actual y devuelve sus ganancias.
GananciasPI selector_editar_pi(const Selector *s)
{
    static int mas_anterior, menos_anterior;
    int mas = MY_IP_FILTRO_V1_mReadReg(FILTRO_MAS, SALIDA_FILTRO) & 1;
    int menos = MY_IP_FILTRO_V1_mReadReg(FILTRO_MENOS, SALIDA_FILTRO) & 1;
    int paso = 0;

    // Igual que el selector de Vivado, contamos una pulsación al soltar. Leemos los botones en todos los menús para seguir su estado.
    if (mas_anterior && !mas)
        paso = 1;
    else if (menos_anterior && !menos)
        paso = -1;
    // Guardamos ambas lecturas para detectar el próximo flanco.
    mas_anterior = mas;
    menos_anterior = menos;

    // Los contadores AXI de Kp/Ki son comunes a todos los PI. Aplicamos el paso al perfil elegido para que cada uno tenga su propio ajuste.
    if (paso && s->estado == EST_CONF_PI && s->menu == 1 && s->pi < NUM_PERFILES_PI) {
        GananciasPI *perfil = &perfiles[s->pi];
        // Kp cambia de 0,10 en 0,10 hasta 5,00.
        if (s->opcion == 0) {
            int kp = (int)perfil->kp_cent + paso * 10;
            if (kp < 0)
                kp = 0;
            if (kp > 500)
                kp = 500;
            perfil->kp_cent = kp;
        } else if (s->opcion == 1) {
            // Ki cambia de 1,00 en 1,00 hasta 100,00.
            int ki = (int)perfil->ki_cent + paso * 100;
            if (ki < 0)
                ki = 0;
            if (ki > 10000)
                ki = 10000;
            perfil->ki_cent = ki;
        }
    }
    return selector_perfil_pi(s->pi);
}