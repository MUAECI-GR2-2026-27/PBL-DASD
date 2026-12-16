# PBL DASD · Grupo 2 · Regulación de un motor DC con PYNQ-Z2

El proyecto utiliza una PYNQ-Z2 para regular la velocidad de un motor DC y mostrar su estado en una pantalla OLED. El encoder Hall mide las revoluciones por minuto (RPM). En los modos automáticos, el regulador PI compara las RPM medidas con la consigna y ajusta el PWM que llega al driver DRV8833. En modo manual, el usuario fija el ciclo de trabajo del PWM.

La lógica de la FPGA filtra las señales Hall y los mandos, selecciona el modo y genera el PWM del motor, el servomotor y el LED RGB. La aplicación de Vitis se ejecuta en el Cortex-A9 del Zynq y se comunica con las IP por AXI. Lee la temperatura del DS18B20 y la corriente y tensión de alimentación del driver mediante el INA219. La OLED presenta menús, medidas y gráficas de RPM y ciclo de trabajo. El RGB indica el estado a partir de la temperatura y la corriente.

El diseño integra **19 periféricos AXI** y **4 bloques de infraestructura**. Los periféricos incluyen ocho instancias del filtro y cuatro controladores I²C. Hay **7 núcleos Divider Generator** en la lógica de RGB, el motor, Hall y el servo. [Catálogo de IP](Documentacion/IPS/README.md)

## Cómo se usa

1. Pon los interruptores `SW1 SW0` en `00` para configurar la aplicación. En la primera pantalla, usa `+` y `−` para elegir el modo y `REG` para guardarlo. Pulsa `VIS` para acceder al ajuste de ciclo de trabajo o consigna y usa `REG` para cambiar de parámetro.
2. Pon `SW1 SW0` en `10` para configurar el PI. `VIS` alterna entre el selector de perfil y la pantalla de ajuste de `Kp` y `Ki`. La aplicación escribe las ganancias ajustadas en los registros del regulador.
3. Pon `SW1 SW0` en `11` para ejecutar el modo guardado. `VIS` recorre las pantallas de configuración, valores, PI, gráficas y otros datos en los modos de motor.
4. Pon `SW1 SW0` en `01` para entrar en modo libre. El motor queda parado y la OLED muestra un retrato monocromo de 64 × 64 píxeles.

| Modo | Comportamiento implementado |
| --- | --- |
| STOP | Detiene el motor y deshabilita el PI. |
| MANUAL | Usa el ciclo de trabajo configurado. La OLED sigue mostrando las RPM medidas por el Hall. |
| AUTO 1 | Regula a la consigna de RPM introducida con los botones, con un límite de 100 RPM. |
| AUTO 2 | Convierte la temperatura en una consigna lineal de 0 a 100 RPM entre 24 y 34 °C. |
| AUTO 3 | El primer potenciómetro fija la consigna de 0 a 100 RPM y el segundo mueve el servo de 0 a 180°. |
| AUTO 4 | Juego de dos palas en la OLED, con un potenciómetro por jugador. El servo sigue la posición horizontal de la pelota y la diferencia de goles determina la consigna y el sentido del motor. El estado de los sensores afecta a la rapidez de las palas. |

El HC-SR04 está disponible en el catálogo, con cero instancias en el diseño final. [Diagrama de bloques](dise%C3%B1o.pdf) · [Puertos y pines](Documentacion/README_puertos_y_pines.md)

## Archivos del PBL

| Ruta | Contenido |
| --- | --- |
| [`IPS/`](IPS/) | Copia completa del catálogo de IP y de la biblioteca OLED. |
| [`Vitis/app_Proyecto_V2/`](Vitis/app_Proyecto_V2/) | Aplicación. `src/helloworld.c` contiene el bucle principal. `motor.c`, `selector.c`, `mediciones.c`, `mandos.c`, `pantalla.c` y `juego.c` implementan los módulos. |
| [`Vitis/plat_Proyecto/`](Vitis/plat_Proyecto/) | Plataforma Vitis con el dominio `standalone_ps7_cortexa9_0` y la exportación de hardware [`hw/XSA_Proyecto.xsa`](Vitis/plat_Proyecto/hw/XSA_Proyecto.xsa). |
| [Catálogo de IP](Documentacion/IPS/README.md) | Fichas de función, puertos, registros y uso. |
| [Guía del proyecto](Documentacion/README_Proyecto.md) y [guía de Vitis](Documentacion/README_Vitis.md) | Uso desde la placa y descripción de los módulos del firmware. |
| [Regulador PI](Documentacion/REGULADOR/README.md) | Interfaz AXI, ajustes y memoria de modelado y ensayos. |
| [Enunciado](enunciado.pdf) y [diagrama de bloques](dise%C3%B1o.pdf) | Referencias de la práctica y del diseño en Vivado. |

El XSA se exportó con Vivado 2025.2. Abre o importa `plat_Proyecto` y `app_Proyecto_V2` en Vitis. Si la plataforma solicita el hardware, selecciona el XSA de la raíz. Compila primero la plataforma y después la aplicación para el dominio `standalone_ps7_cortexa9_0`. Ejecuta la aplicación en la PYNQ-Z2 mediante JTAG. [Exportación de hardware](XSA_Proyecto.xsa)
