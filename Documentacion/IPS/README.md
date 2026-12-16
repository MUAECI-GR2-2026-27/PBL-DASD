# Catálogo de IP · Grupo 2

El diseño de la PYNQ-Z2 tiene **19 periféricos AXI** (15 bloques del proyecto y 4 controladores I²C) y **4 bloques de infraestructura**. Los offsets de cada ficha se suman a la dirección base de su instancia. **R** indica lectura y **R/W** lectura y escritura.

| Bloque | Instancias | Función |
|---|---:|---|
| [Filtro](MY_IP_FILTRO_V1_1_0/README.md) | 8 | Filtra dos señales Hall, cuatro botones y dos interruptores |
| [Hall](MY_IP_HALL_T2_1_0/README.md) | 1 | Mide el sentido y la velocidad del motor |
| [Motor DC](MY_IP_DC_MOTOR_1_0/README.md) | 1 | Genera el PWM y selecciona el sentido de giro |
| [DS18B20](MY_IP_DS18B20_1_0/README.md) | 1 | Lee la temperatura por 1-Wire |
| [Selector de modos](MY_IP_MOD_SELECT_2_1_0/README.md) | 1 | Procesa los mandos y selecciona el duty del motor |
| [RGB](MY_IP_RGB_1_0/README.md) | 1 | Controla el color del LED de estado |
| [Servo](MY_IP_SERVO_1_0/README.md) | 1 | Genera el PWM de posición del servo |
| [Regulador PI](../REGULADOR/README.md) | 1 | Calcula la acción de control de velocidad |
| [AXI IIC](AXI_IIC/README.md) | 4 | Comunica la OLED, el INA219 y los dos potenciómetros |
| [Zynq Processing System](processing_system7/README.md) | 1 | Ejecuta el firmware y proporciona reloj, reset y acceso AXI |
| [AXI SmartConnect](smartconnect/README.md) | 1 | Conecta el procesador con los 19 periféricos AXI |
| [Processor System Reset](proc_sys_reset/README.md) | 1 | Distribuye el reset sincronizado del sistema |
| [Concat](xlconcat/README.md) | 1 | Agrupa los dos interruptores en un bus |

El catálogo incluye además la [IP del HC-SR04](MY_IP_HCSR04_1_0/README.md), con cero instancias en el diseño final, y la [biblioteca de la OLED](oled/README.md), que utiliza uno de los cuatro controladores I²C.

[Proyecto](../../README.md) · [Diagrama de bloques](../../dise%C3%B1o.pdf) · [Puertos y pines](../README_puertos_y_pines.md)
