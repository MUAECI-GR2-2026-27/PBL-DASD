# MY_IP_FILTRO_V1 · Filtro digital

Filtra cambios breves en una señal digital. El puerto `entrada` recibe la señal física y `salida_pin` lleva la señal estable a la IP Hall o al selector.

| Instancia | Base AXI | Señal |
|---|---|---|
| `_0` | `0x43C10000` | Hall verde |
| `_1` | `0x43C20000` | Hall azul |
| `_2` | `0x43C60000` | Botón + |
| `_3` | `0x43C90000` | Botón − |
| `_4` | `0x43CA0000` | VIS |
| `_5` | `0x43CB0000` | REG |
| `_6` | `0x43CC0000` | SW0 |
| `_7` | `0x43CD0000` | SW1 |

| Offset | Acceso | Campo |
|---|---|---|
| `0x00` | R/W | Bit 0. Reinicio activo a 1 |
| `0x04` | R/W | Bits 19:0. Ventana de filtrado en microsegundos con el reloj de 100 MHz |
| `0x08` | R | Bit 0. Nivel filtrado |
| `0x0C` | R | Contador de rebotes |

El firmware configura una ventana de 100 µs para Hall y de 20 ms para los mandos, y aplica un pulso de reinicio. La lógica evalúa la entrada cada 100 ciclos del reloj de 100 MHz.

Fuentes de referencia en el repositorio. `IPS/MY_IP_FILTRO_V1_1_0/hdl`, `motor.c` y `selector.c`.

[Catálogo](../README.md)
