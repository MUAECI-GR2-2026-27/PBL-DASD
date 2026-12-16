# AXI IIC · Buses de periféricos

Las cuatro instancias de AXI IIC comparten el mismo tipo de IP. Cada una tiene una base AXI y un par SDA/SCL propios. En Vitis se usan `XIic_Send` y `XIic_Recv`, con la base del controlador y la dirección I²C de 7 bits del dispositivo.

| Instancia | Base AXI | Dispositivo | Dirección I²C | Puerto externo |
|---|---|---|---|---|
| `axi_iic_0` | `0x41600000` | OLED SSD1306 | `0x3C` | `iic_oled` |
| `axi_iic_1` | `0x41610000` | INA219, corriente y tensión | `0x40` | `IIC_corriente` |
| `axi_iic_2` | `0x41620000` | Potenciómetro 1 | `0x50` | `potenciometro0` |
| `axi_iic_3` | `0x41630000` | Potenciómetro 2 | `0x51` | `potenciometro1` |

Los siguientes registros pertenecen al **dispositivo remoto**. El driver XIic se encarga de los registros del controlador AXI IIC.

| Dispositivo | Registros o datos usados |
|---|---|
| INA219 | `0x00` configuración, `0x02` tensión de bus, `0x04` corriente y `0x05` calibración. Los registros manejados tienen 16 bits, con el byte alto primero |
| Potenciómetros | Se selecciona `0x00` y se leen dos bytes. Se toman los 12 bits bajos y se escalan al rango del modo |
| OLED | Se envían comandos y datos de pantalla mediante la biblioteca `oled96` |

Las lecturas de corriente y tensión se gestionan en `mediciones.c` y las de los potenciómetros en `mandos.c`.

[Catálogo](../README.md) · [OLED](../oled/README.md) · [Pines](../../README_puertos_y_pines.md)
