# MY_IP_RGB · LED de estado

La instancia `MY_IP_RGB_0` tiene base AXI `0x43C70000` y genera `pwm_R`, `pwm_G` y `pwm_B`. Los tres canales comparten la frecuencia y tienen duty independientes.

| Offset | Acceso | Campo |
|---|---|---|
| `0x00` | R/W | Bit 0. Reset activo a 1 |
| `0x04` | R/W | Frecuencia PWM en Hz |
| `0x08`, `0x0C`, `0x10` | R/W | Duty rojo, verde y azul, respectivamente, de 0 a 100 % |
| `0x14` | R | Bit 0. Indicador `error_dc` |

Configura 2 kHz y escribe los tres porcentajes para fijar el color. `mediciones.c` aplica una transición de verde a rojo según temperatura y corriente. El rojo indica alarma o desbordamiento del INA219, el morado indica un fallo de lectura del INA219 y el azul se usa al arrancar.

Cuatro instancias de `div_gen_rgb` calculan el periodo común y los tres anchos de pulso. Fuentes de referencia en el repositorio. `IPS/MY_IP_RGB_1_0/hdl` y `mediciones.c`.

[Catálogo](../README.md)
