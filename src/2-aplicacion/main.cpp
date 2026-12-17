#include "inicializarInfotronic.h"
#include "aplicacion.h"

int main(void)
{
    InicializarInfotronic();
    InicializarAplicacion();

    while (1)
    {
        Aplicacion();
    }
}
