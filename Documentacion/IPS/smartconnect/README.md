# AXI SmartConnect · Interconexión

La instancia `axi_smc` conecta el maestro `M_AXI_GP0` del Zynq con los 19 periféricos del diseño. Encauza cada transacción a partir de su dirección, según el mapa exportado por Vivado.

| Puerto | Uso |
|---|---|
| `S00_AXI` | Recibe las transacciones del procesador |
| `M00_AXI` a `M18_AXI` | Conectan los 19 periféricos AXI |
| `aclk`, `aresetn` | Reloj del sistema y reset de la interconexión |

[Catálogo](../README.md)
