enum { EST_CONF_APP, EST_LIBRE, EST_CONF_PI, EST_EJECUCION };
enum { APP_STOP, APP_MANUAL, APP_A1, APP_A2, APP_A3, APP_A4 };

typedef struct {
    unsigned estado, opcion, app, pi, menu;
    unsigned consigna, duty, kp10, ki;
} Selector;

void modos_init(void);
void modos_leer(Selector *s);
int modos_funcion(const Selector *s);

typedef struct {
    int temp16; /* Temperatura en dieciseisavos de grado. */
    int corriente_ma;
    unsigned tension_mv;
    int ina_valido;
    int nivel;  /* 0 normal, 1 aviso, 2 alarma. */
} Medidas;

void motor_init(void);
void motor_parar(void);
void motor_manual(void);
void motor_ajustar_pi(unsigned kp_cent, unsigned ki_cent);
void motor_pedir_rpm(int rpm);
unsigned motor_rpm(void);
unsigned motor_duty(void);
int motor_en_marcha(void);

void servo_init(void);
void servo_posicion(int grados);
void sensores_rgb_init(void);
void sensores_rgb_leer(Medidas *m);

int potenciometro_init(unsigned base, unsigned char direccion);
int potenciometro_leer(unsigned base, unsigned char direccion);
int potenciometro_escalar(int lectura, int minimo, int maximo, int escala);

void juego_inicio(void);
void juego_paso(int pala1, int pala2, int nivel, int velocidad);
void juego_dibujar(void);
int juego_consigna(void);
int juego_servo(void);

void pantalla_inicio(void);
void pantalla_limpiar(void);
void pantalla_linea(int fila, char *texto);
void graficas_inicio(void);
void graficas_paso(unsigned valor1, unsigned max1, unsigned valor2, unsigned max2);
