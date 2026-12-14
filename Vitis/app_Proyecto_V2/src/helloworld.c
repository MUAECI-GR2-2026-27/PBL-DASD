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

#include "sleep.h"
#include "app.h"

#include "oled96.h"
#include "imagen_oled.h"

#define BUCLE_MS        10
#define CONTROL_MS     120
#define MANDOS_MS       20
#define SENSORES_MS    500
#define TEXTO_MS        80
#define GRAFICAS_MS    160
#define SAQUE_MS      5000

// La consigna y el ángulo se guardan para mostrarlos. El valor -1
// indica que falló la lectura del mando correspondiente.
static Medidas medidas;
static int consigna_rpm;
static int angulo_servo;

// Calcula y aplica las órdenes del motor y el servo según el modo activo.
static void controlar(const Selector *s, int app, unsigned tiempo_juego)
{
    switch (app) {
    case APP_MANUAL:
        // En manual, el PWM sale directamente del selector de Vivado.
        if (s->duty > 0 && s->duty <= 100)
            motor_manual();
        else
            motor_parar();
        return;
    case APP_A1:
        // La referencia viene del menú de configuración.
        if (s->consigna > LIMITE_RPM)
            consigna_rpm = LIMITE_RPM;
        else
            consigna_rpm = s->consigna;
        break;
    case APP_A2: {
        // Entre 24 y 34 °C se pasa progresivamente de 0 a 100 RPM.
        float temp = medidas.temperatura_c;
        if (temp < 24.0)
            temp = 24.0;
        if (temp > 34.0)
            temp = 34.0;
        // Solo la consigna del motor se convierte a un número entero.
        consigna_rpm = (int)((temp - 24.0) * LIMITE_RPM / 10.0);
        break;
    }
    case APP_A3:
        // El primer mando da las RPM y el segundo, el ángulo.
        consigna_rpm = potenciometro_leer(0, LIMITE_RPM);
        angulo_servo = potenciometro_leer(1, 180);
        servo_posicion(angulo_servo);
        if (consigna_rpm < 0)
            motor_pedir_rpm(0);
        else
            motor_pedir_rpm(consigna_rpm);
        return;
    case APP_A4: {
        if (tiempo_juego < SAQUE_MS) {
            // Redondeamos hacia arriba para mostrar de 5 a 1 segundos.
            unsigned segundos = (SAQUE_MS - tiempo_juego + 999) / 1000;
            pantalla_linea(0, "JUEGO SAQUE %us", segundos);
            servo_posicion(juego_servo());
            return;
        }

        // Cada mando mueve una pala. Si falla alguno, pausamos la pelota.
        int izquierda = potenciometro_leer(0, 100);
        int derecha = potenciometro_leer(1, 100);
        if (izquierda >= 0 && derecha >= 0)
            juego_paso(izquierda, derecha, medidas.nivel);

        // El servo sigue a la pelota y el motor refleja el marcador.
        servo_posicion(juego_servo());
        motor_pedir_rpm(juego_consigna());
        juego_dibujar();
        if (izquierda < 0 || derecha < 0)
            pantalla_linea(0, "FALLO MANDO");
        return;
    }
    default:
        motor_parar();
        return;
    }
    // AUTO 1 y AUTO 2 solo cambian la referencia del motor.
    motor_pedir_rpm(consigna_rpm);
}

// Arranca los periféricos y atiende cada tarea a su propio intervalo.
int main(void)
{
    // Tiempo de bucle, como en la aplicación original. Las restas con unsigned siguen funcionando cuando el contador vuelve a cero.
    unsigned ahora = 0;
    unsigned ultima_medida = 0 - SENSORES_MS;
    unsigned ultimo_control = 0, ultimo_texto = 0, ultima_grafica = 0;
    unsigned entrada_juego = 0;
    // Forzamos un cambio de pantalla en la primera vuelta.
    unsigned estado_anterior = (unsigned)-1, menu_anterior = (unsigned)-1;
    int app_anterior = -1;

    // Primero dejamos los actuadores en sus posiciones de arranque.
    motor_init();
    servo_init();
    mediciones_init();
    pantalla_inicio();
    selector_init();

    while (1) {
        // Leemos los mandos de la placa al inicio de cada vuelta.
        Selector s = selector_leer();
        GananciasPI perfil = selector_editar_pi(&s);
        int app = APP_STOP;
        if (s.estado == EST_EJECUCION && s.app <= APP_A4)
            app = s.app;

        // Fuera de ejecución solo hay dos páginas de configuración.
        unsigned ultimo_menu = 1;
        if (s.estado == EST_EJECUCION)
            ultimo_menu = 4;
        if (s.menu > ultimo_menu)
            s.menu = 0;

        // AUTO 3 actualiza más rápido para seguir los potenciómetros.
        unsigned periodo_control = CONTROL_MS;
        if (app == APP_A3)
            periodo_control = MANDOS_MS;
        int cambio_app = app != app_anterior;
        int graficas = s.estado == EST_EJECUCION && app != APP_A4 && s.menu == 3;

        // Primero paramos las salidas del modo anterior. El nuevo modo calcula su primera orden en esta misma vuelta del bucle.
        if (cambio_app) {
            motor_parar();
            servo_posicion(0);
            // Borramos las referencias que mostraba el modo anterior.
            consigna_rpm = 0;
            angulo_servo = 0;
            ultimo_control = ahora - periodo_control;
        }

        // VIS cambia de pantalla excepto durante el juego. Dibujamos el campo o los ejes solo al entrar en su pantalla.
        if (cambio_app || (app != APP_A4 && (s.estado != estado_anterior || s.menu != menu_anterior))) {
            pantalla_limpiar();

            if (s.estado == EST_LIBRE) {
                const int x_inicio = (128 - IMAGEN_OLED_ANCHO) / 2;
                for (int y = 0; y < IMAGEN_OLED_ALTO; y++) {
                    for (int x = 0; x < IMAGEN_OLED_ANCHO; x++) {
                        unsigned char octeto = imagen_oled_map[y * IMAGEN_OLED_BYTES_FILA + x / 8];
                        if (octeto & (0x80u >> (x % 8)))
                            oledSetPixel(x_inicio + x, y, 1);
                    }
                }
            }
            // El juego arranca con una cuenta atrás de cinco segundos.
            if (app == APP_A4) {
                entrada_juego = ahora;
                juego_inicio();
                juego_dibujar();
            } else if (graficas) {
                // Dibujamos los ejes y arrancamos con una muestra inmediata.
                graficas_inicio();
                ultima_grafica = ahora - GRAFICAS_MS;
            }
            // Adelantamos la primera escritura de texto.
            ultimo_texto = ahora - TEXTO_MS;
        }
        // Estas tres lecturas sirven para detectar el próximo cambio.
        app_anterior = app;
        estado_anterior = s.estado;
        menu_anterior = s.menu;

        // Los sensores se leen antes del control para usar datos recientes.
        if (ahora - ultima_medida >= SENSORES_MS) {
            mediciones_leer(&medidas);
            ultima_medida = ahora;
        }
        // Solo los modos automáticos usan las ganancias del regulador.
        if (ahora - ultimo_control >= periodo_control) {
            if (app >= APP_A1)
                motor_ajustar_pi(perfil.kp_cent, perfil.ki_cent);
            controlar(&s, app, ahora - entrada_juego);
            ultimo_control = ahora;
        }
        if (ahora - ultimo_texto >= TEXTO_MS) {
            // Elegimos el texto de la página según el estado de Vivado.
            switch (s.estado) {
                case EST_CONF_APP:
                    pantalla_conf_app(&s, &medidas);
                    break;
                case EST_CONF_PI:
                    pantalla_conf_pi(&s, perfil, &medidas);
                    break;
                // El juego tiene su propio marcador y datos del motor.
                case EST_EJECUCION:
                    if (app == APP_A4)
                        pantalla_juego(&medidas);
                    else
                        pantalla_ejecucion(&s, perfil, app, &medidas, consigna_rpm, angulo_servo);
                    break;
                // En LIBRE dejamos la pantalla sin texto.
                case EST_LIBRE:
                    break;
                default:
                    pantalla_linea(0, "STOP ESTADO ERR");
                    break;
            }
            ultimo_texto = ahora;
        }
        // En manual, la gráfica muestra el duty ajustado por el usuario.
        if (graficas && ahora - ultima_grafica >= GRAFICAS_MS) {
            unsigned duty;
            if (app == APP_MANUAL)
                duty = s.duty;
            else
                duty = motor_duty();
            graficas_paso(motor_rpm(), duty);
            ultima_grafica = ahora;
        }

        // Avanzamos el reloj de las tareas un paso de bucle.
        usleep(BUCLE_MS * 1000);
        ahora += BUCLE_MS;
    }
}