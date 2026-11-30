/******************************************************************************
* Copyright (C) 2023 Advanced Micro Devices, Inc. All Rights Reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/
/*
 * helloworld.c: simple test application
 *
 * This application configures UART 16550 to baud rate 9600.
 * PS7 UART (Zynq) is not initialized by this application, since
 * bootrom/bsp configures it to baud rate 115200
 *
 * ------------------------------------------------
 * | UART TYPE   BAUD RATE                        |
 * ------------------------------------------------
 *   uartns550   9600
 *   uartlite    Configurable only in HW design
 *   ps7_uart    115200 (configured by bootrom/bsp)
 */

#include <stdio.h>
#include "platform.h"
#include "xparameters.h"
#include "sleep.h"
#include "MY_IP_FILTRO_V1.h"
#include "modulos.h"

static const int VELOCIDAD_PELOTA = 4; /* De 1 a 8 pixeles por paso. */

#define BASE_POT1 XPAR_AXI_IIC_2_BASEADDR
#define BASE_POT2 XPAR_AXI_IIC_3_BASEADDR
#define DIR_POT1  0x50
#define DIR_POT2  0x51
#define MAX_POT  2177

#define LIMITE_RPM        100
#define PASO_BUCLE_MS      10
#define PASO_CONTROL_MS   120
#define PASO_MANDO_MS      20
#define PASO_SENSORES_MS  500
#define PASO_TEXTO_MS      80
#define PASO_GRAFICA_MS   160
#define ESPERA_JUEGO_MS  5000

#define FILTRO_MAS   XPAR_MY_IP_FILTRO_V1_2_BASEADDR
#define FILTRO_MENOS XPAR_MY_IP_FILTRO_V1_3_BASEADDR
#define SALIDA_FILTRO MY_IP_FILTRO_V1_S00_AXI_SLV_REG2_OFFSET
#define KP_MAX_CENT    500
#define KI_MAX_CENT  10000

typedef struct {
    unsigned kp_cent;
    unsigned ki_cent;
} GananciasPI;

/* Valores de arranque en centesimas: {Kp * 100, Ki * 100}. */
static GananciasPI perfiles_pi[] = {
    {  0,   0}, /* PI1 */
    {  0,   0}, /* PI2 */
    {  0,   0}, /* PI3 */
    {  0,   0}, /* PI4 */
    {210, 882}, /* PI5: Kp = 2.10, Ki = 8.82 */
    {210, 882}, /* PI6: Kp = 2.10, Ki = 8.82 */
};

#define NUM_PERFILES_PI (sizeof perfiles_pi / sizeof perfiles_pi[0])

static Medidas medidas;
static int mando_listo[2];
static int consigna_rpm;
static int angulo_servo;

static int leer_mando(int i, int escala)
{
    int base;
    unsigned char dir;
    int max = MAX_POT;
    if (i == 0) {
        base = BASE_POT1;
        dir = DIR_POT1;
    } else {
        base = BASE_POT2;
        dir = DIR_POT2;
    }

    if (!mando_listo[i])
        mando_listo[i] = potenciometro_init(base, dir);
    if (!mando_listo[i])
        return -1;

    int lectura = potenciometro_leer(base, dir);
    if (lectura < 0)
        mando_listo[i] = 0;
    return potenciometro_escalar(lectura, 0, max, escala);
}

static unsigned limitar_ganancia(int valor, int maximo)
{
    if (valor < 0)
        return 0;
    return valor > maximo ? maximo : valor;
}

static GananciasPI leer_perfil_pi(const Selector *s)
{
    static int mas_anterior, menos_anterior;
    int mas = MY_IP_FILTRO_V1_mReadReg(FILTRO_MAS, SALIDA_FILTRO) & 1;
    int menos = MY_IP_FILTRO_V1_mReadReg(FILTRO_MENOS, SALIDA_FILTRO) & 1;
    int paso = mas_anterior && !mas ? 1 : menos_anterior && !menos ? -1 : 0;
    mas_anterior = mas;
    menos_anterior = menos;

    if (s->pi >= NUM_PERFILES_PI)
        return (GananciasPI){0, 0};

    /* El VHDL cambia de perfil con REG y de parametro con VIS/REG.
       Kp/Ki del AXI son contadores compartidos y saturan independientemente
       del perfil. Usar los flancos de los botones permite subir y bajar
       desde cualquier valor predefinido, incluso con el contador a cero. */
    GananciasPI *perfil = &perfiles_pi[s->pi];
    if (paso && s->estado == EST_CONF_PI && s->menu == 1) {
        if (s->opcion == 0)
            perfil->kp_cent = limitar_ganancia((int)perfil->kp_cent + paso * 10, KP_MAX_CENT);
        else if (s->opcion == 1)
            perfil->ki_cent = limitar_ganancia((int)perfil->ki_cent + paso * 100, KI_MAX_CENT);
    }
    return *perfil;
}

static void actualizar_pi(GananciasPI perfil)
{
    static GananciasPI anterior = {KP_MAX_CENT + 1, KI_MAX_CENT + 1};
    if (perfil.kp_cent != anterior.kp_cent || perfil.ki_cent != anterior.ki_cent) {
        motor_ajustar_pi(perfil.kp_cent, perfil.ki_cent);
        anterior = perfil;
    }
}

static void modo_manual(const Selector *s)
{
    if (s->duty > 0 && s->duty <= 100)
        motor_manual();
    else
        motor_parar();
}

static void modo_auto_1(const Selector *s)
{
    consigna_rpm = (int)(s->consigna > LIMITE_RPM ? LIMITE_RPM : s->consigna);
    motor_pedir_rpm(consigna_rpm);
}

static void modo_auto_2(void)
{
    int temp = medidas.temp16;
    if (temp < 24 * 16)
        temp = 24 * 16;
    if (temp > 34 * 16)
        temp = 34 * 16;
    consigna_rpm = (temp - 24 * 16) * (int)LIMITE_RPM / (10 * 16);
    motor_pedir_rpm(consigna_rpm);
}

static void modo_auto_3(void)
{
    consigna_rpm = leer_mando(0, LIMITE_RPM);
    angulo_servo = leer_mando(1, 180);

    if (consigna_rpm < 0) {
        motor_pedir_rpm(0);
    } else {
        motor_pedir_rpm(consigna_rpm);
    }
    if (angulo_servo < 0) {
        servo_posicion(0);
    } else {
        servo_posicion(angulo_servo);
    }
}

static void modo_auto_4(unsigned tiempo)
{
    if (tiempo < ESPERA_JUEGO_MS) {
        char texto[] = "JUEGO SAQUE 5s";
        texto[12] = '0' + (int)((ESPERA_JUEGO_MS - tiempo + 999) / 1000);
        pantalla_linea(0, texto);
        servo_posicion(juego_servo());
        return;
    }

    int pala1 = leer_mando(0, 100);
    int pala2 = leer_mando(1, 100);

    if (pala1 >= 0 && pala2 >= 0)
        juego_paso(pala1, pala2, medidas.nivel, VELOCIDAD_PELOTA);

    servo_posicion(juego_servo());
    motor_pedir_rpm(juego_consigna());
    juego_dibujar();
    if (pala1 < 0 || pala2 < 0)
        pantalla_linea(0, "FALLO MANDO");
}

static void mostrar_sensores(int fila)
{
    char texto[32];
    int t = medidas.temp16 * 10 / 16;
    int mag;
    if (t < 0) {
        mag = -t;
    } else {
        mag = t;
    }
    if (medidas.ina_valido == 1)
        snprintf(texto, sizeof texto, "%s%d.%dC %dmA", t < 0 ? "-" : "", mag / 10, mag % 10, medidas.corriente_ma);
    else
        snprintf(texto, sizeof texto, "%s%d.%dC %s", t < 0 ? "-" : "", mag / 10, mag % 10, medidas.ina_valido < 0 ? "INA OVF" : "INA ---");
    pantalla_linea(fila, texto);
}

static void mostrar_voltaje(int fila)
{
    char texto[24];
    if (medidas.ina_valido == 1) {
        snprintf(texto, sizeof texto, "Bus: %u.%02u V", medidas.tension_mv / 1000, medidas.tension_mv % 1000 / 10);
        pantalla_linea(fila, texto);
    } else {
        pantalla_linea(fila, "Bus: ---");
    }
}

static const char *nombre_app(unsigned app)
{
    static const char *const nombres[] = {"STOP", "MANUAL", "AUTO 1", "AUTO 2", "AUTO 3", "AUTO 4"};
    if (app <= APP_A4) {
        return nombres[app];
    }
    return "?";
}

static unsigned numero_pi(unsigned pi)
{
    if (pi < NUM_PERFILES_PI) {
        return pi + 1;
    }
    return 0;
}

static void mostrar_conf_app(const Selector *s)
{
    char texto[32];
    if (s->menu == 1) {
        pantalla_linea(0, "CONFIG APP 2/2");
        snprintf(texto, sizeof texto, "%c Duty: %u%%", s->opcion == 0 ? '>' : ' ', s->duty);
        pantalla_linea(2, texto);
        snprintf(texto, sizeof texto, "%c SP: %u RPM", s->opcion == 1 ? '>' : ' ', s->consigna);
        pantalla_linea(3, texto);
        pantalla_linea(5, "REG cambia valor");
        pantalla_linea(6, "+/- ajustan");
    } else {
        pantalla_linea(0, "CONFIG APP 1/2");
        snprintf(texto, sizeof texto, "Guardado: %s", nombre_app(s->app));
        pantalla_linea(2, texto);
        snprintf(texto, sizeof texto, "> Elegir: %s", nombre_app(s->opcion));
        pantalla_linea(3, texto);
        pantalla_linea(5, "+/- eligen modo");
        pantalla_linea(6, "REG guarda");
    }
    mostrar_sensores(7);
}

static void mostrar_conf_pi(const Selector *s, GananciasPI perfil)
{
    char texto[32];
    if (s->menu == 1) {
        pantalla_linea(0, "CONFIG PI 2/2");
        snprintf(texto, sizeof texto, "Perfil: PI%u", numero_pi(s->pi));
        pantalla_linea(1, texto);
        snprintf(texto, sizeof texto, "%c Kp: %u.%02u", s->opcion == 0 ? '>' : ' ', perfil.kp_cent / 100, perfil.kp_cent % 100);
        pantalla_linea(2, texto);
        snprintf(texto, sizeof texto, "%c Ki: %u.%02u", s->opcion == 1 ? '>' : ' ', perfil.ki_cent / 100, perfil.ki_cent % 100);
        pantalla_linea(3, texto);
        pantalla_linea(5, "REG cambia Kp/Ki");
        pantalla_linea(6, "+/- ajustan");
    } else {
        pantalla_linea(0, "CONFIG PI 1/2");
        snprintf(texto, sizeof texto, "Guardado: PI%u", numero_pi(s->pi));
        pantalla_linea(2, texto);
        snprintf(texto, sizeof texto, "> Elegir: PI%u", numero_pi(s->opcion));
        pantalla_linea(3, texto);
        if (s->opcion < NUM_PERFILES_PI) {
            GananciasPI opcion = perfiles_pi[s->opcion];
            snprintf(texto, sizeof texto, "Kp%u.%02u Ki%u.%02u",
                     opcion.kp_cent / 100, opcion.kp_cent % 100,
                     opcion.ki_cent / 100, opcion.ki_cent % 100);
            pantalla_linea(4, texto);
        }
        pantalla_linea(5, "+/- eligen PI");
        pantalla_linea(6, "REG guarda");
    }
    mostrar_sensores(7);
}

static void mostrar_estado_motor(const Selector *s, int app, int fila)
{
    char texto[32];
    if (app == APP_MANUAL) {
        snprintf(texto, sizeof texto, "Duty cfg:%u%%", s->duty);
    } else if (app == APP_STOP) {
        snprintf(texto, sizeof texto, "Salida parada");
    } else if (consigna_rpm < 0) {
        snprintf(texto, sizeof texto, "POT1 sin dato");
    } else {
        snprintf(texto, sizeof texto, "SP:%3d D:%3u%%", consigna_rpm, motor_duty());
    }
    pantalla_linea(fila, texto);
}

static void mostrar_diagnostico(const Selector *s, GananciasPI perfil, int app, int fila)
{
    if (app == APP_MANUAL) {
        if (s->duty == 0 || s->duty > 100)
            pantalla_linea(fila, "Ajusta duty +/-");
        else
            pantalla_linea(fila, "PWM del selector");
    } else if (app == APP_A1) {
        if (s->consigna == 0)
            pantalla_linea(fila, "Ajusta RPM +/-");
        else if (perfil.kp_cent == 0 && perfil.ki_cent == 0)
            pantalla_linea(fila, "Kp=0 Ki=0");
        else if (!motor_en_marcha())
            pantalla_linea(fila, "PI en espera");
        else if (motor_duty() == 0)
            pantalla_linea(fila, "PI activo D:0%");
        else
            pantalla_linea(fila, "PI activo");
    }
}

static void mostrar_mandos(int fila)
{
    char texto[32];
    if (angulo_servo < 0) {
        pantalla_linea(fila, "POT2 sin dato");
    } else {
        snprintf(texto, sizeof texto, "Servo %3d grados", angulo_servo);
        pantalla_linea(fila, texto);
    }
}

static void mostrar_ejecucion(const Selector *s, GananciasPI perfil, int app, unsigned menu)
{
    char texto[40];
    static const char *const titulos[] = {"CONFIG", "VALORES", "PI", "GRAFICAS", "OTROS"};

    snprintf(texto, sizeof texto, "%s %s", nombre_app((unsigned)app), titulos[menu]);
    pantalla_linea(0, texto);
    switch (menu) {
    case 0:
        mostrar_estado_motor(s, app, 2);
        if (app == APP_MANUAL)
            pantalla_linea(3, "Duty de Vivado");
        else if (app == APP_A1) {
            snprintf(texto, sizeof texto, "Cfg:%u lim:%u", s->consigna, LIMITE_RPM);
            pantalla_linea(3, texto);
        } else if (app == APP_A2)
            pantalla_linea(3, "24-34C 0-100RPM");
        else if (app == APP_A3)
            pantalla_linea(3, "P1:RPM P2:SERVO");
        mostrar_diagnostico(s, perfil, app, 5);
        pantalla_linea(6, "VIS: pantalla");
        break;
    case 1:
        mostrar_estado_motor(s, app, 2);
        snprintf(texto, sizeof texto, "Hall: %u RPM", motor_rpm());
        pantalla_linea(3, texto);
        if (app == APP_A3)
            mostrar_mandos(4);
        else
            mostrar_diagnostico(s, perfil, app, 4);
        mostrar_voltaje(5);
        break;
    case 2:
        snprintf(texto, sizeof texto, "Perfil: PI%u", numero_pi(s->pi));
        pantalla_linea(2, texto);
        snprintf(texto, sizeof texto, "Kp: %u.%02u", perfil.kp_cent / 100, perfil.kp_cent % 100);
        pantalla_linea(3, texto);
        snprintf(texto, sizeof texto, "Ki: %u.%02u", perfil.ki_cent / 100, perfil.ki_cent % 100);
        pantalla_linea(4, texto);
        pantalla_linea(5, app == APP_MANUAL || app == APP_STOP ? "PI deshabilitado" : "PI con consigna");
        break;
    case 3:
        mostrar_estado_motor(s, app, 1);
        mostrar_sensores(2);
        if (app == APP_A3) {
            if (angulo_servo >= 0) {
                snprintf(texto, sizeof texto, "RPM %3dG   DUTY", angulo_servo);
                pantalla_linea(3, texto);
            } else {
                pantalla_linea(3, "RPM ERR2   DUTY");
            }
        } else {
            pantalla_linea(3, app == APP_MANUAL ? "  RPM     D.CFG" : "  RPM     DUTY");
        }
        return;
    case 4:
        mostrar_voltaje(2);
        if (app == APP_A3)
            mostrar_mandos(3);
        pantalla_linea(5, "VIS: pantalla");
        break;
    }
    mostrar_sensores(7);
}

static void mostrar_juego(void)
{
    char texto[32];
    int pedido = juego_consigna();
    snprintf(texto, sizeof texto, "R%+3d D%3u%% %s", pedido, motor_duty(), pedido == 0 ? "STOP" : (motor_en_marcha() ? "PI" : "ESP"));
    pantalla_linea(1, texto);
    mostrar_sensores(2);
}

static unsigned pantalla_menu(const Selector *s)
{
    if (s->estado == EST_CONF_APP || s->estado == EST_CONF_PI) {
        if (s->menu == 1) {
            return 1;
        } else {
            return 0;
        }
    }
    if (s->menu <= 4) {
        return s->menu;
    }
    return 0;
}

int main(void)
{
    int ahora = 0;
    int ultima_medida = 0 - PASO_SENSORES_MS;
    int ultimo_control = 0, ultimo_texto = 0, ultima_grafica = 0;
    int entrada_juego = 0;
    int estado_anterior = 99;
    int menu_anterior = 99;
    int app_anterior = -1;

    init_platform();
    motor_init();
    servo_init();
    sensores_rgb_init();
    pantalla_inicio();
    modos_init();

    while(1) {
        Selector s;
        modos_leer(&s);
        GananciasPI perfil = leer_perfil_pi(&s);
        int app = modos_funcion(&s);
        int menu = pantalla_menu(&s);
        int cambio_app = app != app_anterior;
        int hay_graficas = s.estado == EST_EJECUCION && app != APP_A4 && menu == 3;

        if (cambio_app) {
            motor_parar();
            servo_posicion(0);
            consigna_rpm = 0;
            angulo_servo = 0;
            ultimo_control = ahora - PASO_CONTROL_MS;
        }
        if (cambio_app || (app != APP_A4 && (s.estado != estado_anterior || menu != menu_anterior))) {
            pantalla_limpiar();
            if (app == APP_A4) {
                entrada_juego = ahora;
                juego_inicio();
                juego_dibujar();
            } else if (hay_graficas) {
                graficas_inicio();
                ultima_grafica = ahora - PASO_GRAFICA_MS;
            }
            ultimo_texto = ahora - PASO_TEXTO_MS;
        }
        app_anterior = app;
        estado_anterior = s.estado;
        menu_anterior = menu;

        if (ahora - ultima_medida >= PASO_SENSORES_MS) {
            sensores_rgb_leer(&medidas);
            ultima_medida = ahora;
        }

        unsigned periodo = app == APP_A3 ? PASO_MANDO_MS : PASO_CONTROL_MS;
        if (ahora - ultimo_control >= periodo) {
            if (app >= APP_A1)
                actualizar_pi(perfil);
            switch (app) {
            case APP_MANUAL: modo_manual(&s); break;
            case APP_A1: modo_auto_1(&s); break;
            case APP_A2: modo_auto_2(); break;
            case APP_A3: modo_auto_3(); break;
            case APP_A4: modo_auto_4(ahora - entrada_juego); break;
            default: motor_parar(); break;
            }
            ultimo_control = ahora;
        }

        if (ahora - ultimo_texto >= PASO_TEXTO_MS) {
            if (app == APP_A4)
                mostrar_juego();
            else if (s.estado == EST_CONF_APP)
                mostrar_conf_app(&s);
            else if (s.estado == EST_CONF_PI)
                mostrar_conf_pi(&s, perfil);
            else if (s.estado == EST_EJECUCION)
                mostrar_ejecucion(&s, perfil, app, menu);
            else if (s.estado != EST_LIBRE)
                pantalla_linea(0, "STOP ESTADO ERR");
            ultimo_texto = ahora;
        }

        if (hay_graficas && ahora - ultima_grafica >= PASO_GRAFICA_MS) {
            unsigned duty = app == APP_MANUAL ? s.duty : motor_duty();
            graficas_paso(motor_rpm(), LIMITE_RPM, duty, 100);
            ultima_grafica = ahora;
        }

        usleep(PASO_BUCLE_MS * 1000);
        ahora += PASO_BUCLE_MS;
    }
}
