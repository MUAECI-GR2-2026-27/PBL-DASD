# Aplicación C de Vitis

El firmware de [app_Proyecto_V2](../Vitis/app_Proyecto_V2/src/) se ejecuta en el Cortex-A9 de la PYNQ-Z2. Lee el estado de la placa y las medidas, calcula las consignas de cada modo, configura el regulador PI y actualiza la OLED.

## app.h

[app.h](../Vitis/app_Proyecto_V2/src/app.h) reúne los tipos, las constantes y las declaraciones que comparten los módulos. Las implementaciones están en los archivos C.

| Elemento | Uso |
| --- | --- |
| `LIMITE_RPM`, `NUM_PERFILES_PI` | Fijan el límite de velocidad en 100 RPM y el número de perfiles en seis. |
| `EST_*`, `APP_*` | Identifican los estados del selector y los modos de aplicación con los mismos códigos que devuelve Vivado. |
| `Selector` | Agrupa el estado, el menú, la opción resaltada, el modo y perfil confirmados, la consigna y el duty configurado. En la edición, `opcion` identifica el parámetro resaltado. |
| `GananciasPI` | Guarda Kp y Ki en centésimas. Por ejemplo, `882` representa `8,82`. |
| `Medidas` | Guarda temperatura en °C, corriente en mA, tensión en mV, estado del INA219 y nivel de aviso o alarma. |

## helloworld.c

[helloworld.c](../Vitis/app_Proyecto_V2/src/helloworld.c) coordina los módulos y ejecuta la lógica de los modos.

| Función | Qué hace |
| --- | --- |
| `main` | Inicializa motor, servo, mediciones, OLED y selector. Lee los mandos en cada vuelta, detecta los cambios de modo, detiene las salidas del modo anterior y prepara la pantalla nueva. En automático aplica el perfil confirmado antes de llamar a `controlar`. |
| `controlar` | En STOP detiene el motor. En MANUAL habilita la salida con un duty válido. En AUTO 1 usa la consigna del selector, en AUTO 2 la obtiene de la temperatura y en AUTO 3 usa los dos potenciómetros para motor y servo. En AUTO 4 gestiona la cuenta atrás de cinco segundos, avanza el juego si ambos mandos responden y aplica al servo y al motor las órdenes derivadas de la partida. |

El bucle duerme 10 ms entre vueltas y avanza un contador en pasos de 10 ms. Con ese contador programa el control cada 120 ms, o cada 20 ms en AUTO 3, las medidas cada 500 ms, el texto cada 80 ms y las gráficas cada 160 ms. Son intervalos nominales del bucle. El tiempo de ejecución de cada tarea se suma a la espera.

El control desde Vitis actualiza la consigna y las órdenes del modo. El regulador PI de Vivado procesa las RPM del Hall cada 10 ms mediante su propia lógica de muestreo. [Interfaz y ajuste del regulador](REGULADOR/README.md)

Al entrar en estado libre (`SW1 SW0 = 01`), el bucle limpia la OLED y dibuja centrado el retrato monocromo de 64 × 64 píxeles. La representación ocupa 512 bytes, con 8 bytes por fila y el bit más significativo a la izquierda de cada byte. [imagen_oled.h](../Vitis/app_Proyecto_V2/src/imagen_oled.h)

## selector.c

[selector.c](../Vitis/app_Proyecto_V2/src/selector.c) traduce el estado del gestor de modos a datos de C y mantiene los perfiles PI en RAM.

| Función | Qué hace |
| --- | --- |
| `selector_init` | Configura el antirrebote de los cuatro botones y los dos interruptores. Espera a que se estabilicen las entradas y reinicia el gestor de modos. |
| `selector_leer` | Lee el estado, la opción resaltada, los modos confirmados de aplicación y PI, la página, la consigna y el duty. Devuelve un `Selector`. |
| `selector_perfil_pi` | Devuelve las ganancias del índice pedido, de 0 para PI1 a 5 para PI6. Devuelve ambas a cero si el índice está fuera del rango. |
| `selector_editar_pi` | Detecta cuándo se sueltan `+` y `−`. En la página de edición modifica únicamente el parámetro resaltado del perfil confirmado y devuelve sus ganancias. Kp cambia en pasos de 0,10 entre 0 y 5. Ki cambia en pasos de 1,00 entre 0 y 100. |

La tabla `perfiles` de `selector.c` define los valores al arrancar. PI1 a PI4 empiezan en cero y PI5 y PI6 en `{210, 882}`, que representa Kp = 2,10 y Ki = 8,82. Los cambios desde la OLED se guardan por perfil en RAM y duran hasta reiniciar la aplicación.

## motor.c

[motor.c](../Vitis/app_Proyecto_V2/src/motor.c) gestiona la salida del motor DC, la lectura del encoder y la configuración del regulador.

| Función | Qué hace |
| --- | --- |
| `salida_habilitar` | Activa o desactiva la salida del motor. Al habilitarla, repone el sentido y la frecuencia PWM. Evita repetir la operación si la salida ya está en el estado pedido. |
| `motor_init` | Arranca con la salida y el PI deshabilitados, configura los filtros del encoder y reinicia la lectura Hall. |
| `parar_pi` | Deshabilita el regulador y escribe una consigna cero cuando procede. |
| `motor_parar` | Desactiva la salida, para el PI y reinicia el recuento de muestras de parada. |
| `motor_manual` | Desactiva el PI y habilita la salida para que el selector aplique el PWM manual. |
| `escribir_ganancias` | Pasa Kp y Ki de centésimas a punto fijo Q16 y las escribe en el regulador. En Q16, 1,0 se representa como 65.536. |
| `motor_ajustar_pi` | Guarda las ganancias solicitadas y las escribe si han cambiado o aún no se han cargado. |
| `motor_rpm` | Lee la velocidad del Hall en Q16 y la redondea a RPM enteras. |
| `motor_duty` | Devuelve el duty leído del motor, o cero con la salida deshabilitada. |
| `motor_en_marcha` | Indica que la salida y el PI están habilitados. La velocidad se consulta con `motor_rpm`. |
| `motor_pedir_rpm` | Limita la petición a ±100 RPM. Una petición cero detiene el motor. Para invertir el sentido, corta la salida y espera cinco lecturas consecutivas por debajo de 1 RPM. Usa el signo para el sentido y la magnitud para la consigna Q16. Cuando arranca el PI, lo reinicia y vuelve a cargar sus ganancias. |

## mandos.c

[mandos.c](../Vitis/app_Proyecto_V2/src/mandos.c) lee los potenciómetros por I²C y posiciona el servo.

| Función | Qué hace |
| --- | --- |
| `potenciometro_leer` | Recibe el índice del mando, 0 o 1, y la escala de salida. Selecciona el registro de lectura cuando hace falta, reconstruye la muestra de 12 bits y la convierte al rango pedido usando 2177 como máximo medido. Devuelve `-1` si falla la transferencia. |
| `servo_init` | Reinicia y configura el servo Futaba a 50 Hz y lo lleva a 0°. |
| `servo_posicion` | Limita la posición a 0–180° y solo escribe cuando cambia. Si falla el segundo mando en AUTO 3 y llega `-1`, aplica 0°. |

## mediciones.c

[mediciones.c](../Vitis/app_Proyecto_V2/src/mediciones.c) reúne las medidas ambientales y eléctricas y actualiza el indicador RGB.

| Función | Qué hace |
| --- | --- |
| `rgb_escribir` | Escribe los porcentajes PWM de rojo, verde y azul cuando cambia la combinación pedida. |
| `ina_escribir` | Envía por I²C el registro y sus dos bytes de datos, empezando por el más significativo. Indica si se enviaron los tres bytes. |
| `ina_leer` | Selecciona el registro, recibe dos bytes y recompone el valor de 16 bits. Indica si se completaron las transferencias. |
| `ina_configurar` | Reinicia y calibra el INA219 con una escala de corriente de 50 µA por unidad y deja configurada la medición. |
| `mediciones_init` | Reinicia el RGB, configura su frecuencia a 2 kHz, muestra azul al arrancar e intenta configurar el INA219. |
| `mediciones_leer` | Combina la parte entera con signo y la fracción del DS18B20. Lee corriente y tensión del INA219, detecta desbordamientos y reintenta la configuración tras un fallo. Actualiza el nivel y el color del LED. |

El aviso se activa a partir de 30 °C o 250 mA y la alarma a partir de 40 °C o 350 mA. Se usa la magnitud de la corriente. Con lecturas válidas, el LED gradúa el color de verde a rojo pasando por amarillo. El rojo fijo indica alarma o desbordamiento. El morado indica un fallo de lectura del INA219 cuando el nivel de temperatura no exige mostrar rojo. El juego usa el nivel para ajustar el movimiento de las palas.

## juego.c

[juego.c](../Vitis/app_Proyecto_V2/src/juego.c) implementa la partida de AUTO 4 y transforma su estado en órdenes para el motor y el servo.

| Función | Qué hace |
| --- | --- |
| `saque` | Centra la pelota y fija el sentido inicial del saque. |
| `juego_inicio` | Reinicia el marcador, coloca las palas, prepara el saque y dibuja los límites del campo. |
| `juego_paso` | Convierte los mandos a posiciones de las palas y limita su avance según el nivel de medición. Mueve la pelota, comprueba los rebotes y anota un gol si sale por un lateral. La partida se detiene al llegar a cinco goles. |
| `juego_consigna` | Devuelve 0 RPM con empate. Si hay ventaja, devuelve 40 RPM más 8 RPM por gol de diferencia, con el signo según el jugador que va por delante. |
| `juego_servo` | Convierte la coordenada horizontal de la pelota en un ángulo de 0 a 180°. |
| `repasar` | Recalcula los píxeles de una zona a partir de las posiciones actuales de las dos palas y la pelota, respetando los bordes del campo. |
| `juego_dibujar` | Actualiza el marcador o el mensaje de victoria y redibuja las zonas afectadas por el movimiento de las figuras. |

## pantalla.c

[pantalla.c](../Vitis/app_Proyecto_V2/src/pantalla.c) concentra la presentación de menús, medidas, diagnóstico y gráficas.

| Función | Qué hace |
| --- | --- |
| `pantalla_inicio` | Inicializa la OLED y limpia su contenido. |
| `pantalla_limpiar` | Borra la pantalla y reinicia el texto que se usa para detectar qué líneas cambiaron. |
| `pantalla_linea` | Formatea los argumentos en una línea de texto y actualiza la fila si su contenido ha cambiado. |
| `graficas_inicio` | Prepara los ejes y reinicia el historial de las gráficas de RPM y duty. |
| `graficas_paso` | Añade una muestra de cada señal, la escala a píxeles y actualiza las trazas con un historial de hasta 60 muestras. |
| `mostrar_sensores` | Formatea la temperatura y la corriente, con indicaciones si falta la medida del INA219 o se ha desbordado. |
| `mostrar_voltaje` | Presenta la tensión de bus en voltios cuando la lectura es válida. |
| `nombre_app` | Convierte el código de modo en el nombre que se muestra en la OLED. |
| `pantalla_conf_app` | Muestra la selección de modo o la página para ajustar el duty y la consigna. |
| `pantalla_conf_pi` | Muestra el perfil confirmado, la opción resaltada y sus ganancias. En la página de edición indica si está seleccionado Kp o Ki. |
| `mostrar_estado_motor` | Presenta el duty en manual, el estado de parada, un fallo de mando o la consigna y el duty del control automático. |
| `mostrar_diagnostico` | En MANUAL recuerda cómo ajustar el duty. En AUTO 1 indica consigna cero, ganancias cero o el estado del PI. |
| `pantalla_ejecucion` | Presenta las páginas CONFIG, VALORES, PI, GRÁFICAS y OTROS. Muestra los datos pertinentes al modo, incluidos los mandos y el servo en AUTO 3. |
| `pantalla_juego` | Muestra la orden de velocidad, el duty, el estado del motor y los datos de sensores durante la partida. |

[Descripción del proyecto](README_Proyecto.md) · [Catálogo de IP](IPS/README.md) · [Buses I²C](IPS/AXI_IIC/README.md)
