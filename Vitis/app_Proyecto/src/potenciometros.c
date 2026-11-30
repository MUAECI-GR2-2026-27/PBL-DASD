#include "xiic_l.h"
#include "modulos.h"

int potenciometro_init(unsigned base, unsigned char direccion)
{
    u8 registro = 0;
    return XIic_Send(base, direccion, &registro, 1, XIIC_STOP) == 1;
}

int potenciometro_leer(unsigned base, unsigned char direccion)
{
    u8 datos[2];
    if (XIic_Recv(base, direccion, datos, 2, XIIC_STOP) != 2)
        return -1;
    return ((datos[0] & 0x0F) << 8) | datos[1];
}

int potenciometro_escalar(int lectura, int minimo, int maximo, int escala)
{
    if (lectura < 0 || maximo <= minimo)
        return -1;
    if (lectura <= minimo)
        return 0;
    if (lectura >= maximo)
        return escala;
    return (lectura - minimo) * escala / (maximo - minimo);
}
