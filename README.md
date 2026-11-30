# PBL · Regulación de un motor DC con PYNQ-Z2

El proyecto utiliza una PYNQ-Z2 para regular la velocidad de un motor DC y mostrar su estado en una pantalla OLED. El encoder Hall mide las revoluciones por minuto (RPM). En los modos automáticos, el regulador PI compara las RPM medidas con la consigna y ajusta el PWM que llega al driver DRV8833. En modo manual, el usuario fija el ciclo de trabajo del PWM.

La lógica de la FPGA filtra las señales Hall y los mandos, selecciona el modo y genera el PWM del motor, el servomotor y el LED RGB. La aplicación de Vitis se ejecuta en el Cortex-A9 del Zynq y se comunica con las IP por AXI. Lee la temperatura del DS18B20 y la corriente y tensión de alimentación del driver mediante el INA219. La OLED presenta menús, medidas y gráficas de RPM y ciclo de trabajo. El RGB indica el estado a partir de la temperatura y la corriente.

## Cómo se usa

1. Pon los interruptores `SW1 SW0` en `00` para configurar la aplicación. En la primera pantalla, usa `+` y `−` para elegir el modo y `REG` para guardarlo. Pulsa `VIS` para acceder al ajuste de ciclo de trabajo o consigna y usa `REG` para cambiar de parámetro.
2. Pon `SW1 SW0` en `10` para configurar el PI. `VIS` alterna entre el selector de perfil y la pantalla de ajuste de `Kp` y `Ki`. La aplicación escribe las ganancias ajustadas en los registros del regulador.
3. Pon `SW1 SW0` en `11` para ejecutar el modo guardado. `VIS` recorre las pantallas de configuración, valores, PI, gráficas y otros datos en los modos de motor. La combinación `01` corresponde al estado libre y la aplicación mantiene el motor parado. El enunciado propone `01` para ejecución. El selector de esta versión usa `11`.

| Modo | Comportamiento implementado |
| --- | --- |
| STOP | Detiene el motor y deshabilita el PI. |
| MANUAL | Usa el ciclo de trabajo configurado. La OLED sigue mostrando las RPM medidas por el Hall. |
| AUTO 1 | Regula a la consigna de RPM introducida con los botones, con un límite de 100 RPM. |
| AUTO 2 | Convierte la temperatura en una consigna lineal de 0 a 100 RPM entre 24 y 34 °C. |
| AUTO 3 | El primer potenciómetro fija la consigna de 0 a 100 RPM y el segundo mueve el servo de 0 a 180°. El enunciado propone la distancia como entrada para A3. |
| AUTO 4 | Juego de dos palas en la OLED, con un potenciómetro por jugador. El servo sigue la posición horizontal de la pelota y la diferencia de goles determina la consigna y el sentido del motor. El estado de los sensores afecta a la rapidez de las palas. |

El HC-SR04 está disponible en `IPS/`. El diseño actual utiliza sus pines para el segundo potenciómetro. [Diagrama de bloques](dise%C3%B1o.pdf) · [Puertos y pines](Documentacion/README_puertos_y_pines.md)

## Archivos del PBL

| Ruta | Contenido |
| --- | --- |
| [`IPS/`](IPS/) | Copia completa del catálogo de IP y de la biblioteca OLED. |
| [`Vitis/app_Proyecto/`](Vitis/app_Proyecto/) | Aplicación. `src/helloworld.c` contiene el bucle principal y los modos. `src/motor.c`, `modos.c`, `sensores_rgb.c`, `potenciometros.c`, `servo.c`, `pantalla.c` y `juego.c` implementan los módulos. |
| [`Vitis/plat_Proyecto/`](Vitis/plat_Proyecto/) | Plataforma Vitis con el dominio `standalone_ps7_cortexa9_0` y la exportación de hardware [`hw/XSA_Proyecto.xsa`](Vitis/plat_Proyecto/hw/XSA_Proyecto.xsa). |
| [`Documentacion/IPS/`](Documentacion/IPS/) | Carpetas vacías para añadir una ficha por IP o biblioteca. El enunciado pide describir su función, sus puertos y registros y cómo se utiliza. |
| [Enunciado](enunciado.pdf) y [diagrama de bloques](dise%C3%B1o.pdf) | Referencias de la práctica y del diseño en Vivado. |

El XSA se exportó desde el proyecto con Vivado 2025.2. Algunos archivos generados por Vitis conservan rutas absolutas del workspace de origen. Si Vitis solicita la descripción de hardware al importar la plataforma desde `Vitis/`, selecciona el XSA de la raíz y recompila la plataforma antes de compilar la aplicación. [Exportación de hardware](XSA_Proyecto.xsa)
