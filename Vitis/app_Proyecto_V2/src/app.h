// Tipos y funciones compartidos por los archivos de la aplicación.
#define LIMITE_RPM 100
#define NUM_PERFILES_PI 6

// Estos números son los que devuelve el selector de Vivado.
enum {EST_CONF_APP, EST_LIBRE, EST_CONF_PI, EST_EJECUCION};
enum {APP_STOP, APP_MANUAL, APP_A1, APP_A2, APP_A3, APP_A4};

typedef struct {
    unsigned estado;
    unsigned opcion;
    unsigned app;
    unsigned pi;
    unsigned menu;
    unsigned consigna;
    unsigned duty;
} Selector;

typedef struct {
    unsigned kp_cent;
    unsigned ki_cent;
} GananciasPI;

typedef struct {
    float temperatura_c; // Temperatura en grados Celsius.
    int corriente_ma;
    unsigned tension_mv;
    int ina_valido;      // 1: lectura válida, 0: sin dato, -1: desbordamiento.
    int nivel;           // 0: normal, 1: aviso, 2: alarma.
} Medidas;

// Selector, botones y perfiles del PI.
void selector_init(void);
Selector selector_leer(void);
GananciasPI selector_perfil_pi(unsigned numero);
GananciasPI selector_editar_pi(const Selector *s);

// Motor DC y control de velocidad.
void motor_init(void);
void motor_parar(void);
void motor_manual(void);
void motor_ajustar_pi(unsigned kp_cent, unsigned ki_cent);
void motor_pedir_rpm(int rpm);
unsigned motor_rpm(void);
unsigned motor_duty(void);
int motor_en_marcha(void);

// Potenciómetros, servo y sensores.
void servo_init(void);
void servo_posicion(int grados);
void mediciones_init(void);
void mediciones_leer(Medidas *m);
int potenciometro_leer(unsigned mando, int escala); // 0 o 1 para elegir mando.

// Partida de dos jugadores.
void juego_inicio(void);
void juego_paso(int pala1, int pala2, int nivel);
void juego_dibujar(void);
int juego_consigna(void);
int juego_servo(void);

// Texto y gráficas en la OLED.
void pantalla_inicio(void);
void pantalla_limpiar(void);
void pantalla_linea(int fila, const char *formato, ...);
void pantalla_conf_app(const Selector *s, const Medidas *medidas);
void pantalla_conf_pi(const Selector *s, GananciasPI perfil, const Medidas *medidas);
void pantalla_ejecucion(const Selector *s, GananciasPI perfil, int app, const Medidas *medidas, int consigna_rpm, int angulo_servo);
void pantalla_juego(const Medidas *medidas);
void graficas_inicio(void);
void graficas_paso(unsigned rpm, unsigned duty);