# Puertos y pines de la PYNQ-Z2

Esta guía recoge el cableado del esquema KiCad `motorcurrent.kicad_sch` y sus anotaciones manuscritas. La columna **Pin FPGA** indica el `PACKAGE_PIN` del Zynq. `JA…` y `JB…` son las etiquetas de los conectores PMODA y PMODB. Las tablas de puertos activos usan `LVCMOS33` (lógica de 3,3 V), según el informe de implementación de Vivado. [Diagrama de bloques](../dise%C3%B1o.pdf)

## Botones e interruptores de la placa

| Control | Puerto Vivado | Pin FPGA | Función |
| --- | --- | --- | --- |
| SW0 | `sw0` | `M19` | Bit 0 del selector. |
| SW1 | `sw1` | `M20` | Bit 1 del selector. |
| + | `btn_mas` | `L19` | Avanza o aumenta el valor. |
| − | `btn_menos` | `L20` | Retrocede o disminuye el valor. |
| VIS | `btn_vis` | `D20` | Cambia de pantalla. |
| REG | `btn_reg` | `D19` | Confirma el modo o cambia el parámetro seleccionado. |

## Motor, sensores y actuadores

| Señal | Puerto Vivado | Pin FPGA | Etiqueta o destino | Sentido desde la FPGA |
| --- | --- | --- | --- | --- |
| PWM motor A | `pwm_dc_motor_0[1]` | `Y18` | `JA1P`, `DC_MTR_A` a `BIN1` del DRV8833 | Salida |
| PWM motor B | `pwm_dc_motor_0[0]` | `Y19` | `JA1N`, `DC_MTR_B` a `BIN2` del DRV8833 | Salida |
| Hall azul | `hall_azul` | `T11` | `JB2P`, J6.1 (`NCDR_HALL_A`) | Entrada |
| Hall verde | `hall_verde` | `T10` | `JB2N`, J6.2 (`NCDR_HALL_B`) | Entrada |
| Temperatura 1-Wire | `temperatura` | `W16` | `JB3N`, J8.2 (`DS18B20_INOUT`) | Bidireccional |
| PWM servo | `servo_pwm_0` | `W13` | `JB4N`, GROOVE3.4 (`GRV3_IO2`) | Salida |
| LED rojo | `pwm_R_0` | `M15` | RGB de la placa | Salida |
| LED verde | `pwm_G_0` | `L14` | RGB de la placa | Salida |
| LED azul | `pwm_B_0` | `G14` | RGB de la placa | Salida |

## Buses I²C

Cada par SDA/SCL es bidireccional en los puertos externos. Las direcciones son las de 7 bits que usa la aplicación de Vitis.

| Dispositivo | Controlador y dirección | Puerto SDA | Pin SDA | Puerto SCL | Pin SCL |
| --- | --- | --- | --- | --- | --- |
| OLED | `axi_iic_0`, `0x3C` | `iic_oled_sda_io` | `Y16` (`JA2P`) | `iic_oled_scl_io` | `Y17` (`JA2N`) |
| INA219 | `axi_iic_1`, `0x40` | `IIC_corriente_sda_io` | `Y14` (`JB1N`) | `IIC_corriente_scl_io` | `W14` (`JB1P`) |
| Potenciómetro 1 | `axi_iic_2`, `0x50` | `potenciometro0_sda_io` | `U18` (`JA3P`) | `potenciometro0_scl_io` | `U19` (`JA3N`) |
| Potenciómetro 2 | `axi_iic_3`, `0x51` | `potenciometro1_sda_io` | `W18` (`JA4P`) | `potenciometro1_scl_io` | `W19` (`JA4N`) |

## Contactos de PMODA y PMODB

Los números de esta tabla siguen los símbolos `PMODA1` y `PMODB1` de KiCad. Para el cableado del OLED, revisa la discrepancia indicada más abajo.

| Contacto | PMODA1 · etiqueta y pin FPGA | Red de PMODA1 en KiCad | PMODB1 · etiqueta y pin FPGA | Red de PMODB1 en KiCad |
| --- | --- | --- | --- | --- |
| 1 | `JA1P` · `Y18` | `DC_MTR_A` | `JB1P` · `W14` | `IIC0_SCL` |
| 2 | `JA3P` · `U18` | `GRV1_IO1` | `JB3P` · `V16` | Sin conexión |
| 3 | `JA1N` · `Y19` | `DC_MTR_B` | `JB1N` · `Y14` | `IIC0_SDA` |
| 4 | `JA3N` · `U19` | `GRV1_IO2` | `JB3N` · `W16` | `DS18B20_INOUT` |
| 5 | `JA2P` · `Y16` | `IIC1_SCL` | `JB2P` · `T11` | `NCDR_HALL_A` |
| 6 | `JA4P` · `W18` | `GRV2_IO1` | `JB4P` · `V12` | `GRV3_IO1` |
| 7 | `JA2N` · `Y17` | `IIC1_SDA` | `JB2N` · `T10` | `NCDR_HALL_B` |
| 8 | `JA4N` · `W19` | `GRV2_IO2` | `JB4N` · `W13` | `GRV3_IO2` |
| 9 y 10 | GND | GND | GND | GND |
| 11 y 12 | +3,3 V | +3,3 V | +3,3 V | +3,3 V |

## Conectores de los módulos

| Conector o módulo | Contactos según KiCad |
| --- | --- |
| OLED (`IIC_ACCEL1`) | 1 GND, 2 +3,3 V, 3 `IIC1_SDA`, 4 `IIC1_SCL`. |
| Hall (J6) | 1 Hall A, 2 Hall B, 3 GND, 4 +3,3 V. A y B llevan resistencias de 4,7 kΩ a +3,3 V. |
| Motor (J5) | 1 `BOUT1`, 2 `BOUT2`. Son las salidas de potencia del DRV8833. |
| J7 | 1 `GRV1_IO1`, 2 `/SLEEP` del DRV8833, 3 `GRV1_IO2`, 4 `FAULT` del DRV8833. El dibujo comparte las señales `GRV1_IO1/IO2` con GROOVE1. Conviene comprobar si hay puentes en J7 cuando GROOVE1 se usa para el potenciómetro. |
| INA219 | 1 +3,3 V, 2 GND, 3 `IIC0_SCL`, 4 `IIC0_SDA`, 5 `VIN−` hacia `MTR_VIN`, 6 `VIN+` a +5 V. Así queda en serie con la alimentación del driver. |
| Potenciómetro 1 (GROOVE1) | 1 GND, 2 +3,3 V, 3 `GRV1_IO1` (SDA en el diseño), 4 `GRV1_IO2` (SCL). |
| Potenciómetro 2 (GROOVE2) | 1 GND, 2 +3,3 V, 3 `GRV2_IO1` (SDA en el diseño), 4 `GRV2_IO2` (SCL). |
| Servo (GROOVE3) | 1 GND, 2 +3,3 V según el dibujo, 3 `GRV3_IO1`, 4 `GRV3_IO2` (PWM en el diseño). |
| DS18B20 (J8) | 1 GND, 2 datos, 3 +3,3 V. |
| J1, J2, J3 y J4 | 1 +5 V, 2 GND. |

## Alimentación y driver del motor

Los +5 V de J1–J4 llegan a `VIN+` del INA219. Desde `VIN−`, la red `MTR_VIN` alimenta `VIN` del DRV8833 (pin 15). El driver recibe los dos PWM en `BIN1` (pin 3) y `BIN2` (pin 4) y mueve el motor por `BOUT1` (pin 14) y `BOUT2` (pin 13). Sus pines 1 y 16 van a GND. `/SLEEP` (pin 7) y `FAULT` (pin 8) llegan a J7. La resistencia R1 de 4,7 kΩ mantiene `FAULT` a +3,3 V en reposo. El canal A del driver figura como sin conexión en el esquema.


[Volver al README del proyecto](../README.md)
