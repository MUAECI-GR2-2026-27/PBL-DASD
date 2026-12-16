# REG_PI_10000_FR · Regulador PI

La instancia `REG_PI_10000_FR_0` tiene base AXI `0x43C40000`. Recibe la velocidad instantánea en `Sensor[31:0]` desde Hall. El puerto `Salida[31:0]` lleva el duty al selector de modos. El PI tiene un periodo de muestreo de 10 ms a 100 MHz.

| Offset | Acceso | Campo |
|---|---|---|
| `0x000` | Escritura | Bit 0. Escribe 1 para reiniciar el núcleo |
| `0x004` | Escritura | Bit 0. Habilitación del núcleo |
| `0x008` | R | Identificador temporal de la IP |
| `0x100` | Escritura | Consigna en RPM, Q16.16 |
| `0x104` | Escritura | Ganancia Kp, Q16.16 |
| `0x108` | Escritura | Ganancia Ki, Q16.16 |

Para operar en automático, el firmware carga las ganancias y la consigna, y habilita el núcleo y la salida PWM. Los seis perfiles del menú se guardan en centésimas y se convierten en `motor.c` con `centésimas × 65536 / 100`. En el arranque del código entregado, PI1 a PI4 están en cero y PI5 y PI6 parten de Kp = 2,10 y Ki = 8,82. La memoria describe además los ensayos físicos con Ki = 8.

El diseño del regulador incorpora compensación de zona muerta del 25 % y limitación del duty al 0–100 %. El anti-windup se estudió en simulación. La memoria recoge el modelado, la sintonización y los ensayos.

[Memoria del regulador](Memoria%20Regulador%20PI%20motor%20DC.docx) · [Catálogo](../IPS/README.md)
