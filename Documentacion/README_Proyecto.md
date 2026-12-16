# PBL DASD · Control de velocidad de un motor DC

El proyecto utiliza una PYNQ-Z2 para controlar un motor DC y observar su funcionamiento desde la placa. Permite fijar el ciclo de trabajo manualmente o regular la velocidad con un PI. La OLED sirve para elegir el modo, editar las ganancias y consultar medidas. El modo de juego usa los mismos mandos, la pantalla, el servo y el motor.

## En qué consta

| Elemento | Función en el montaje |
| --- | --- |
| PYNQ-Z2 | El Cortex-A9 ejecuta la aplicación C. La lógica programable procesa las señales de la placa, ejecuta el regulador y genera las salidas PWM. |
| Motor DC, encoder Hall y DRV8833 | El encoder mide la velocidad del motor. El driver aplica potencia al motor según el PWM y el sentido ordenados. |
| OLED, botones e interruptores | Permiten configurar el modo, ajustar el PI y consultar el estado, las medidas y las gráficas. |
| DS18B20 e INA219 | Miden la temperatura y la corriente y tensión de alimentación del driver. El LED RGB muestra el estado según esas medidas. |
| Dos potenciómetros y servo | En AUTO 3 controlan la velocidad y la posición del servo. En AUTO 4, cada mando mueve una pala y el servo sigue la pelota. |

El firmware lee el modo confirmado y calcula la consigna según el modo. En automático, el PI compara esa consigna con las RPM del Hall y ajusta el duty. En manual se aplica el duty elegido con los botones. El programa actualiza en paralelo lógico las tareas de control, medidas y pantalla mediante un bucle con distintos intervalos.

## Modos de funcionamiento

| Modo | Qué hace |
| --- | --- |
| STOP | Deshabilita la salida del motor y el regulador. |
| MANUAL | Aplica el duty configurado. La OLED sigue mostrando las RPM medidas por el Hall. |
| AUTO 1 | Regula a la consigna de velocidad configurada con los botones, hasta 100 RPM. |
| AUTO 2 | Convierte la temperatura en una consigna. A 24 °C o menos pide 0 RPM, entre 24 y 34 °C aumenta linealmente y a partir de 34 °C pide 100 RPM. |
| AUTO 3 | El primer potenciómetro pide de 0 a 100 RPM y el segundo fija el ángulo del servo de 0 a 180°. |
| AUTO 4 | Juego de dos palas en la OLED. Cada jugador usa un potenciómetro. Gana quien llega a cinco goles. El servo sigue la pelota y la diferencia de goles determina la velocidad y el sentido del motor. Si hay empate, la consigna es cero. El estado de las medidas influye en el movimiento de las palas. |

## Uso desde la placa

1. Pon `SW1 SW0` en `00` para configurar la aplicación. Usa `+` y `−` para resaltar el modo y `REG` para confirmarlo. Pulsa `VIS` para ver el duty y la consigna. En esa página, `REG` alterna entre los dos parámetros y `+` y `−` ajustan el seleccionado.
2. Pon los interruptores en `10` para configurar el PI. Resalta un perfil con `+` o `−`, comprueba sus ganancias en la OLED y confírmalo con `REG`. Pulsa `VIS` para entrar en edición. Allí `REG` alterna entre Kp y Ki, y `+` y `−` cambian el parámetro. PI1 a PI4 arrancan a cero. PI5 y PI6 arrancan con Kp = 2,10 y Ki = 8,82. Los cambios se guardan por perfil hasta reiniciar.
3. Pon los interruptores en `11` para ejecutar el modo confirmado. En los modos de motor, `VIS` recorre las pantallas de configuración, valores, PI, gráficas y otros datos. AUTO 4 muestra su propia pantalla y empieza con cinco segundos de cuenta atrás.
4. La combinación `01` deja la aplicación en estado libre, con el motor parado y un retrato monocromo en la OLED.

## Archivos de referencia

| Archivo o carpeta | Contenido |
| --- | --- |
| [app_Proyecto_V2](../Vitis/app_Proyecto_V2/) | Aplicación C que se compila y ejecuta desde Vitis. |
| [plat_Proyecto](../Vitis/plat_Proyecto/) | Plataforma de Vitis que aporta el dominio para el Cortex-A9 y los archivos de soporte de la aplicación. |
| [XSA_Proyecto.xsa](../XSA_Proyecto.xsa) | Exportación del diseño de hardware para Vitis. |
| [Enunciado](../enunciado.pdf) y [diagrama de bloques](../dise%C3%B1o.pdf) | Requisitos de la práctica y esquema del diseño. |
| [Puertos y pines](README_puertos_y_pines.md) | Conexiones de la PYNQ-Z2, sensores y actuadores. |
| [Aplicación C de Vitis](README_Vitis.md) | Archivos de la aplicación y descripción de cada función. |
| [Catálogo de IP](IPS/README.md) | Inventario, puertos, registros y uso de cada IP. |
