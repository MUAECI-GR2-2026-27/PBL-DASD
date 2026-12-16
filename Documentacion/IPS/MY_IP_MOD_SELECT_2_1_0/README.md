# MY_IP_MOD_SELECT_2 · Mandos y modos

La instancia `MY_IP_MOD_SELECT_2_0` tiene base AXI `0x43CE0000`. Recibe `sw[1:0]` y los botones filtrados `btn_mas`, `btn_menos`, `btn_vis` y `btn_reg`. Selecciona la orden que sale por `pwm_out[31:0]` hacia el motor. En manual usa el duty configurado y en los modos automáticos usa la entrada `pwm_pi[31:0]`.

| Offset | Acceso | Campo |
|---|---|---|
| `0x00` | R/W | Bit 0. Reinicio de la lógica |
| `0x04` | R | Estado. 0 configuración de app, 1 libre, 2 configuración PI, 3 ejecución |
| `0x08` | R | Opción resaltada o parámetro que se está editando |
| `0x0C` | R | Aplicación confirmada. 0 STOP, 1 manual, 2–5 AUTO 1–4 |
| `0x10` | R | Índice del perfil PI confirmado, de 0 a 5 |
| `0x14` | R | Página de visualización |
| `0x18` | R | Consigna configurada en RPM |
| `0x1C` | R | Duty manual configurado en % |
| `0x20`, `0x24` | R | Contadores de Kp y Ki del selector |

El selector procesa los botones al soltarlos. En Vitis, `selector_leer()` lee el estado y la configuración. Los seis pares de ganancias residen en RAM y se actualizan por perfil en `selector_editar_pi()`.

Fuentes de referencia en el repositorio. `IPS/MY_IP_MOD_SELECT_2_1_0/hdl` y `selector.c`.

[Catálogo](../README.md)
