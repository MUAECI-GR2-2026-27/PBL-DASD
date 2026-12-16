# Concat · Interruptores

La instancia `xlconcat_0` forma el bus `sw[1:0]` del selector. Es un bloque combinacional con los siguientes puertos.

| Puerto | Conexión |
|---|---|
| `In0[0:0]` | SW0 filtrado, bit menos significativo |
| `In1[0:0]` | SW1 filtrado, bit más significativo |
| `dout[1:0]` | Entrada `sw` de `MY_IP_MOD_SELECT_2_0` |

[Catálogo](../README.md)
