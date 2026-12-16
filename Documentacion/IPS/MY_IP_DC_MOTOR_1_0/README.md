# MY_IP_DC_MOTOR · PWM del motor

La instancia `MY_IP_DC_MOTOR_0` tiene base AXI `0x43C00000`. Recibe en `duty_cycle[31:0]` el porcentaje que entrega el selector. `pwm_dc_motor_0[1:0]` conecta con las entradas del driver DRV8833.

| Offset | Acceso | Campo |
|---|---|---|
| `0x00` | R/W | Bit 0. Reset activo a 1, con el PWM cortado |
| `0x04` | R/W | Bit 0. Selección de sentido |
| `0x08` | R/W | Bits 16:0. Frecuencia PWM en Hz |
| `0x0C` | R | Bit 0. Indicador `error_dc` |
| `0x10` | R | Lectura del duty recibido por el puerto externo, de 0 a 100 % en operación normal |

Vitis usa 500 Hz. Para cambiar el sentido, el firmware deshabilita primero el PI y corta el PWM. Su núcleo `div_gen_motor` calcula el periodo y se reutiliza para calcular los ciclos activos del PWM.

Fuentes de referencia en el repositorio. `IPS/MY_IP_DC_MOTOR_1_0/hdl` y `motor.c`.

[Catálogo](../README.md)
