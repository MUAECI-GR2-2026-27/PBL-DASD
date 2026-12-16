# MY_IP_DS18B20 · Temperatura

La instancia `MY_IP_DS18B20_0` tiene base AXI `0x43C50000`. La lógica de la IP actualiza la lectura por el puerto 1-Wire bidireccional `ds_data_bus`, que sale como `temperatura` en la placa.

| Offset | Acceso | Campo |
|---|---|---|
| `0x04` | R | Bits 7:0. Parte entera con signo |
| `0x08` | R | Bits 3:0. Fracción en pasos de 1/16 °C |

Lee ambos registros, interpreta el byte entero con signo y suma `fracción / 16`. La app actualiza esta medida en `mediciones_leer()` y la usa para AUTO 2, la OLED y el nivel de aviso del RGB. Los registros `0x00` y `0x0C` son registros del envoltorio AXI sin función en la lectura.

Fuentes de referencia en el repositorio. `IPS/MY_IP_DS18B20_1_0/hdl` y `mediciones.c`.

[Catálogo](../README.md)
