# MY_IP_HALL_T2 · Velocidad del motor

La instancia `MY_IP_HALL_T2_0` tiene base AXI `0x43C30000`. Recibe `hall_verde_filtro` y `hall_azul_filtro` de los filtros. La salida `rpm_instant_sal[31:0]` llega directamente al puerto `Sensor` del PI.

| Offset | Acceso | Campo |
|---|---|---|
| `0x00` | R/W | Bit 0. Reinicio activo a 1 |
| `0x04` | R | RPM medias de ocho muestras, Q16.16 |
| `0x08` | R | RPM instantáneas, Q16.16 |
| `0x0C` | R | Bit 0. Sentido detectado |

Inicializa primero los filtros, pulsa el reset del Hall y lee `0x08`. Un valor de `65536` representa 1 RPM. `motor_rpm()` redondea esta lectura para mostrarla. El cálculo instantáneo usa un núcleo `div_gen_hall`. La media usa una división por la constante 8 en HDL.

Fuentes de referencia en el repositorio. `IPS/MY_IP_HALL_T2_1_0/hdl` y `motor.c`.

[Catálogo](../README.md)
