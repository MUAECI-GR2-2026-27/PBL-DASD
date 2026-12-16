# Processor System Reset · Reset del sistema

La instancia `rst_ps7_0_100M` sincroniza el reset distribuido a la lógica programable. `slowest_sync_clk` recibe el reloj de 100 MHz y `ext_reset_in` la señal de reset del Zynq según la polaridad configurada en el diseño. La salida activa a nivel bajo `peripheral_aresetn` alimenta la red de reset AXI del diseño.

Este bloque actúa sobre el bus y la lógica que toma esa señal. Los resets por registro de las IP propias se gestionan en el firmware.

[Catálogo](../README.md)
