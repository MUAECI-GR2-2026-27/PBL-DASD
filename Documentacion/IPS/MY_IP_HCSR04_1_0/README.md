# MY_IP_HCSR04 · Distancia por ultrasonidos

IP disponible en el catálogo, con **cero instancias en el XSA final**. AUTO 3 utiliza dos potenciómetros I²C.

El puerto `trigger` genera el disparo y `echo` recibe el pulso del sensor. Un `div_gen_0` convierte la duración del eco a distancia en milímetros. Al instanciarla, se le asigna una base AXI desde Vivado.

| Offset | Acceso | Campo |
|---|---|---|
| `0x00` | R/W | Bit 0. Reset activo a 1 |
| `0x04` | R | Bits 15:0. Distancia en mm |
| `0x08` | R | Bit 0. Indicador fuera de rango |

Después de soltar el reset, comprueba el indicador de rango antes de usar la distancia. Fuente de referencia en el repositorio. `IPS/MY_IP_HCSR04_1_0/hdl`.

[Catálogo](../README.md)
