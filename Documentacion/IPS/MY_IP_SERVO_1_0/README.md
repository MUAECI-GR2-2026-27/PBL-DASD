# MY_IP_SERVO · Posición angular

La instancia `MY_IP_SERVO_0` tiene base AXI `0x43C80000`. El puerto `servo_pwm` transmite el ángulo pedido al servomotor.

| Offset | Acceso | Campo |
|---|---|---|
| `0x00` | R/W | Bit 0. Reset activo a 1 |
| `0x04` | R/W | Bits 7:0. Posición de 0 a 180° |
| `0x08` | R/W | Bits 9:0. Frecuencia PWM en Hz |
| `0x0C` | R/W | Bits 2:0. Tipo de servo. 0 genérico, 1 SG90, 2 FUTABA 3003 |
| `0x10` | R | Bit 0. Error por ángulo superior a 180° |

La aplicación inicia a 50 Hz con tipo 2. En AUTO 3 usa el segundo potenciómetro y en AUTO 4 sigue la posición horizontal de la pelota. Un `div_gen_servo` determina el periodo PWM.

Fuentes de referencia en el repositorio. `IPS/MY_IP_SERVO_1_0/hdl` y `mandos.c`.

[Catálogo](../README.md)
