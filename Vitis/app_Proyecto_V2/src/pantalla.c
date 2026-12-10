#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "oled96.h"
#include "app.h"

#define MUESTRAS 60
#define Y_MIN    34
#define Y_MAX    61

typedef struct {
    int arriba, abajo;
} Tramo;

static Tramo columnas[2][MUESTRAS];
static int siguiente;
static int y_anterior[2];
static char lineas[8][17];

// Configura la OLED de 128 por 64 píxeles y la deja en blanco.
void pantalla_inicio(void)
{
    oledInit(IIC_SLAVE_ADDR, OLED_128x64, 0, 0);
    pantalla_limpiar();
}

// Borra la OLED y el texto guardado de las ocho filas.
void pantalla_limpiar(void)
{
    oledFill(0);
    // La próxima actualización debe enviar el texto aunque sea igual.
    for (int fila = 0; fila < 8; fila++)
        lineas[fila][0] = '\0';
}

// Escribe texto con formato en una fila de la OLED si ha cambiado.
void pantalla_linea(int fila, const char *formato, ...)
{ // Los ... permiten pasar cero o más argumentos después de formato, igual que printf. Por ejemplo, pantalla_linea(1, "RPM: %u", rpm) usa rpm para rellenar el %u.
    // Las letras tienen 8 píxeles de ancho: caben 16 por fila.
    char linea[17] = "";
    va_list valores;
    // va_start da acceso a los argumentos extra y vsnprintf los inserta en el texto.
    va_start(valores, formato);
    vsnprintf(linea, sizeof linea, formato, valores);
    va_end(valores);

    // Rellenamos con espacios para borrar el final del texto anterior.
    size_t largo = strlen(linea);
    memset(linea + largo, ' ', 16 - largo);
    linea[16] = '\0';

    // Actualizamos la fila solo si hay algo distinto que enviar por I2C.
    if (strcmp(lineas[fila], linea) != 0) {
        oledWriteString(0, fila, linea, FONT_NORMAL);
        strcpy(lineas[fila], linea);
    }
}

// Prepara los dos paneles y dibuja sus ejes.
void graficas_inicio(void)
{
    // La primera muestra irá pegada al eje vertical.
    siguiente = 0;
    y_anterior[0] = y_anterior[1] = Y_MAX;
    for (int panel = 0; panel < 2; panel++) {
        for (int y = Y_MIN; y <= Y_MAX + 1; y++)
            oledSetPixel(panel * 64 + 1, y, 1);
        // La línea inferior queda fija mientras la gráfica se actualiza.
        for (int x = 0; x < MUESTRAS; x++) {
            // Los extremos invertidos representan una columna vacía.
            columnas[panel][x] = (Tramo){Y_MAX, Y_MIN};
            oledSetPixel(panel * 64 + x + 2, Y_MAX + 1, 1);
        }
    }
}

// Añade una muestra de RPM y otra de duty a las gráficas.
void graficas_paso(unsigned rpm, unsigned duty)
{
    // Panel izquierdo para RPM, derecho para duty en tanto por ciento.
    unsigned valores[] = {rpm, duty};
    const unsigned maximos[] = {LIMITE_RPM, 100};
    for (int panel = 0; panel < 2; panel++) {
        unsigned valor = valores[panel];
        unsigned maximo = maximos[panel];
        if (valor > maximo)
            valor = maximo;

        // Convertimos la lectura en altura y la unimos con la muestra anterior.
        int y = Y_MAX - (int)(valor * (Y_MAX - Y_MIN) / maximo);
        int previa = y;
        if (siguiente != 0)
            previa = y_anterior[panel];

        // Ordenamos los dos extremos del tramo de arriba a abajo.
        Tramo nuevo;
        if (previa < y)
            nuevo = (Tramo){previa, y};
        else
            nuevo = (Tramo){y, previa};
        Tramo anterior = columnas[panel][siguiente];

        // Solo enviamos los píxeles que hay que encender o borrar.
        for (int fila = Y_MIN; fila <= Y_MAX; fila++) {
            int estaba = fila >= anterior.arriba && fila <= anterior.abajo;
            int queda = fila >= nuevo.arriba && fila <= nuevo.abajo;
            if (estaba != queda)
                oledSetPixel(panel * 64 + siguiente + 2, fila, queda);
        }

        // Al dar la vuelta recordaremos qué había pintado en esta columna.
        columnas[panel][siguiente] = nuevo;
        y_anterior[panel] = y;
    }
    siguiente = (siguiente + 1) % MUESTRAS;
}

// Escribe la temperatura y la corriente o el estado del INA219.
static void mostrar_sensores(int fila, const Medidas *medidas)
{
    // Mostramos una cifra decimal y sacamos el signo aparte.
    int t = (int)(medidas->temperatura_c * 10.0f);
    int mag = t;
    const char *signo = "";
    if (t < 0) {
        mag = -t;
        signo = "-";
    }
    // La temperatura se sigue mostrando cuando falla el INA219.
    if (medidas->ina_valido == 1) {
        pantalla_linea(fila, "%s%d.%dC %dmA", signo, mag / 10, mag % 10, medidas->corriente_ma);
    } else {
        const char *estado = "INA ---";
        if (medidas->ina_valido < 0) // Desbordamiento de la lectura.
            estado = "INA OVF";
        pantalla_linea(fila, "%s%d.%dC %s", signo, mag / 10, mag % 10, estado);
    }
}

// Muestra la tensión del bus con dos decimales si hay una lectura válida.
static void mostrar_voltaje(int fila, const Medidas *medidas)
{
    if (medidas->ina_valido == 1) {
        pantalla_linea(fila, "Voltaje: %u.%02u V", medidas->tension_mv / 1000, medidas->tension_mv % 1000 / 10);
    } else {
        pantalla_linea(fila, "Voltaje: ---");
    }
}

// Busca el nombre que corresponde al número de modo de Vivado.
static const char *nombre_app(unsigned app)
{
    static const char *const nombres[] = {"STOP", "MANUAL", "AUTO 1", "AUTO 2", "AUTO 3", "AUTO 4"};
    if (app <= APP_A4) {
        return nombres[app];
    }
    return "?";
}

// Dibuja el menú para elegir modo y ajustar duty o RPM.
void pantalla_conf_app(const Selector *s, const Medidas *medidas)
{
    if (s->menu == 1) {
        // La flecha señala el valor que ahora cambian + y −.
        pantalla_linea(0, "CONFIG APP 2/2");
        char marcaDuty = ' ';
        char marcaConsigna = ' ';
        if (s->opcion == 0)
            marcaDuty = '>';
        else if (s->opcion == 1)
            marcaConsigna = '>';

        pantalla_linea(2, "%c Duty: %u%%", marcaDuty, s->duty);
        pantalla_linea(3, "%c SP: %u RPM", marcaConsigna, s->consigna);
        // Indicamos cómo pasar al otro ajuste.
        pantalla_linea(5, "REG cambia valor");
        pantalla_linea(6, "+/- ajustan");
    } else {
        pantalla_linea(0, "CONFIG APP 1/2");
        pantalla_linea(2, "Guardado: %s", nombre_app(s->app));
        pantalla_linea(3, "> Elegir: %s", nombre_app(s->opcion));
        // REG confirma el modo que aparece en Elegir.
        pantalla_linea(5, "+/- eligen modo");
        pantalla_linea(6, "REG guarda");
    }
    mostrar_sensores(7, medidas);
}

// Dibuja las páginas para elegir un perfil y cambiar Kp o Ki.
void pantalla_conf_pi(const Selector *s, GananciasPI perfil, const Medidas *medidas)
{
    // Vivado cuenta desde cero y la pantalla muestra PI1 a PI6.
    unsigned numero = 0;
    if (s->pi < NUM_PERFILES_PI)
        numero = s->pi + 1;
    if (s->menu == 1) {
        // Separamos enteros y centésimas para mostrar las ganancias.
        pantalla_linea(0, "CONFIG PI 2/2");
        pantalla_linea(1, "Perfil: PI%u", numero);
        char marcaKp = ' ';
        char marcaKi = ' ';
        if (s->opcion == 0)
            marcaKp = '>';
        else if (s->opcion == 1)
            marcaKi = '>';

        pantalla_linea(2, "%c Kp: %u.%02u", marcaKp, perfil.kp_cent / 100, perfil.kp_cent % 100);
        pantalla_linea(3, "%c Ki: %u.%02u", marcaKi, perfil.ki_cent / 100, perfil.ki_cent % 100);
        // REG alterna entre las dos ganancias.
        pantalla_linea(5, "REG cambia Kp/Ki");
        pantalla_linea(6, "+/- ajustan");
    } else {
        pantalla_linea(0, "CONFIG PI 1/2");
        pantalla_linea(2, "Guardado: PI%u", numero);
        unsigned candidato = 0;
        if (s->opcion < NUM_PERFILES_PI)
            candidato = s->opcion + 1;
        pantalla_linea(3, "> Elegir: PI%u", candidato);
        // Mostramos las ganancias guardadas del perfil que se está eligiendo.
        if (s->opcion < NUM_PERFILES_PI) {
            GananciasPI opcion = selector_perfil_pi(s->opcion);
            pantalla_linea(4, "Kp%u.%02u Ki%u.%02u", opcion.kp_cent / 100, opcion.kp_cent % 100, opcion.ki_cent / 100, opcion.ki_cent % 100);
        }
        pantalla_linea(5, "+/- eligen PI");
        pantalla_linea(6, "REG guarda");
    }
    mostrar_sensores(7, medidas);
}

// Pone en una fila la orden del motor y el duty cuando corresponde.
static void mostrar_estado_motor(const Selector *s, int app, int fila, int consigna_rpm)
{
    if (app == APP_MANUAL)
        pantalla_linea(fila, "Duty cfg:%u%%", s->duty);
    else if (app == APP_STOP)
        pantalla_linea(fila, "Salida parada");
    // AUTO 3 guarda un valor negativo si pierde el mando de velocidad.
    else if (consigna_rpm < 0)
        pantalla_linea(fila, "POT1 sin dato");
    else
        pantalla_linea(fila, "SP:%3d D:%3u%%", consigna_rpm, motor_duty());
}

// Explica en manual y AUTO 1 qué estado tiene el control del motor.
static void mostrar_diagnostico(const Selector *s, GananciasPI perfil, int app, int fila)
{
    if (app == APP_MANUAL) {
        pantalla_linea(fila, "Ajusta duty +/-");
    } else if (app == APP_A1) {
        // Comprobamos la orden, las ganancias y si llegó a salir PWM.
        if (s->consigna == 0)
            pantalla_linea(fila, "Ajusta RPM +/-");
        else if (perfil.kp_cent == 0 && perfil.ki_cent == 0)
            pantalla_linea(fila, "Kp=0 Ki=0");
        // El PI puede seguir esperando a que se pare el motor.
        else if (!motor_en_marcha())
            pantalla_linea(fila, "PI en espera");
        else if (motor_duty() == 0)
            pantalla_linea(fila, "PI activo D:0%%");
        else
            pantalla_linea(fila, "PI activo");
    }
}

// Actualiza la página seleccionada durante la ejecución de un modo.
void pantalla_ejecucion(const Selector *s, GananciasPI perfil, int app, const Medidas *medidas, int consigna_rpm, int angulo_servo)
{
    static const char *const titulos[] = {"CONFIG", "VALORES", "PI", "GRAFICAS", "OTROS"};

    // El menú determina tanto el título como el contenido de cada fila.
    unsigned menu = s->menu;
    pantalla_linea(0, "%s %s", nombre_app((unsigned)app), titulos[menu]);
    switch (menu) {
    case 0:
        // Resumen de dónde sale la orden en este modo.
        mostrar_estado_motor(s, app, 2, consigna_rpm);
        if (app == APP_A1)
            pantalla_linea(3, "limite: %d", LIMITE_RPM);
        // Los otros modos automáticos usan temperatura o potenciómetros.
        else if (app == APP_A2)
            pantalla_linea(3, "24-34C 0-100RPM");
        else if (app == APP_A3)
            pantalla_linea(3, "P1:RPM P2:SERVO");
        // Los mensajes de diagnóstico solo aplican a manual y AUTO 1.
        mostrar_diagnostico(s, perfil, app, 5);
        pantalla_linea(6, "VIS: pantalla");
        break;
    case 1:
        // Lecturas actuales, incluida la velocidad que mide el Hall.
        mostrar_estado_motor(s, app, 2, consigna_rpm);
        pantalla_linea(3, "Hall: %u RPM", motor_rpm());
        if (app != APP_A3)
            mostrar_diagnostico(s, perfil, app, 4);
        mostrar_voltaje(5, medidas);
        break;
    case 2: {
        // El índice del selector empieza en cero.
        unsigned numero = 0;
        if (s->pi < NUM_PERFILES_PI)
            numero = s->pi + 1;
        pantalla_linea(2, "Perfil: PI%u", numero);
        pantalla_linea(3, "Kp: %u.%02u", perfil.kp_cent / 100, perfil.kp_cent % 100);
        pantalla_linea(4, "Ki: %u.%02u", perfil.ki_cent / 100, perfil.ki_cent % 100);
        if (app == APP_MANUAL || app == APP_STOP)
            pantalla_linea(5, "PI deshabilitado");
        else
            pantalla_linea(5, "PI con consigna");
        break;
    }
    case 3:
        // Reservamos la mitad inferior para los dos trazados.
        mostrar_estado_motor(s, app, 1, consigna_rpm);
        mostrar_sensores(2, medidas);
        // AUTO 3 incluye el ángulo entre las etiquetas de las gráficas.
        if (app == APP_A3) {
            if (angulo_servo >= 0) {
                pantalla_linea(3, "RPM %3dG   DUTY", angulo_servo);
            } else {
                pantalla_linea(3, "RPM ERR2   DUTY");
            }
        } else {
            if (app == APP_MANUAL)
                pantalla_linea(3, "  RPM     D.CFG");
            else
                pantalla_linea(3, "  RPM     DUTY");
        }
        return;
    case 4:
        mostrar_voltaje(2, medidas);
        pantalla_linea(5, "VIS: pantalla");
        break;
    }
    // En estos dos menús de AUTO 3 hay una fila para el servo.
    if (app == APP_A3 && (menu == 1 || menu == 4)) {
        int fila = 3;
        if (menu == 1)
            fila = 4;
        if (angulo_servo < 0)
            pantalla_linea(fila, "POT2 sin dato");
        else
            pantalla_linea(fila, "Servo %3d grados", angulo_servo);
    }

    // La última fila muestra temperatura y corriente en los menús de texto.
    mostrar_sensores(7, medidas);
}

// Muestra debajo del marcador las RPM pedidas, el duty y los sensores.
void pantalla_juego(const Medidas *medidas)
{
    // ESP indica que hay consigna pero el PI todavía no está activo.
    int pedido = juego_consigna();
    const char *estado = "STOP";
    if (pedido != 0) {
        if (motor_en_marcha())
            estado = "PI";
        else
            estado = "ESP";
    }
    pantalla_linea(1, "R%+3d D%3u%% %s", pedido, motor_duty(), estado);
    mostrar_sensores(2, medidas);
}