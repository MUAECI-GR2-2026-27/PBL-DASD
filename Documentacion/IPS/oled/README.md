# OLED · Biblioteca de visualización

La OLED monocroma SSD1306 de 128 × 64 píxeles usa el bus `axi_iic_0`, dirección I²C `0x3C`. En Vitis, `oled96.c` y `oled96.h` implementan el acceso y `fonts.c` contiene las fuentes.

| Función | Uso |
|---|---|
| `oledInit(IIC_SLAVE_ADDR, OLED_128x64, 0, 0)` | Inicializa la pantalla |
| `oledFill(0)` | Borra la pantalla |
| `oledWriteString(x, fila, texto, FONT_NORMAL)` | Escribe texto. La fila de texto va de 0 a 7 |
| `oledSetPixel(x, y, valor)` | Enciende o apaga un píxel. Las coordenadas válidas son 0–127 y 0–63 |

`pantalla.c` presenta menús, medidas, avisos y gráficas de RPM y duty. AUTO 4 dibuja la partida y el modo libre muestra un retrato monocromo de 64 × 64 almacenado en `imagen_oled.h`. La biblioteca dibuja el retrato mediante escrituras I²C al cambiar cada píxel.

[AXI IIC](../AXI_IIC/README.md) · [Catálogo](../README.md)
