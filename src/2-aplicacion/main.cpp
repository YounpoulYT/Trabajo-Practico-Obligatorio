#include "inicializarInfotronic.h"

int main(void)
{
    InicializarInfotronic();

    if (g_matrizLista)
    {
        g_matriz.SetPixel(0, 0);  // Fila 0, columna 0
        g_matriz.Actualizar();    // Envía el dibujo a la matriz
    }

    while (1)
    {
    }
}
