#include "maquinaPremio.h"
#include "inicializarInfotronic.h"

namespace
{
    // Posiciones del servo en grados (el g_servo va de 0 a 180). El medio es 90.
    constexpr int RECORRIDO = 180;                  // igual que el ultimo parametro de g_servo
    constexpr int MEDIO = 90;                       // compuerta cerrada

    // Cuanto gira para abrir cada puertita. Si con el juego 13 ves que de algun lado
    // hace tope antes de los 90, bajas el de ese lado (por ejemplo a 80).
    constexpr int GIRO_ANTIHORARIO = 90;
    constexpr int GIRO_HORARIO = 90;
    constexpr int ANTIHORARIO = MEDIO + GIRO_ANTIHORARIO;  // 180 en el juego 13
    constexpr int HORARIO = MEDIO - GIRO_HORARIO;          // 0 en el juego 13

    // En el SG90 un pulso mas largo (mas grados) lo hace girar en sentido antihorario.
    // Si en el arcade gira al reves, poner esto en true.
    constexpr bool SENTIDO_INVERTIDO = false;

    // Velocidad: avanza PASO_GRADOS cada MS_POR_PASO.
    // Cada pulso dura 20 ms, asi que MS_POR_PASO tiene que ser multiplo de 20.
    // Con 3 grados cada 40 ms, 90 grados tardan 1,2 segundos.
    constexpr int PASO_GRADOS = 3;
    constexpr uint16_t MS_POR_PASO = 40;
    constexpr uint16_t MS_ABIERTA = 1000;           // cuanto se queda abierta cada puertita
    constexpr uint16_t MS_AL_ARRANCAR = 500;        // tanda para llevarlo al medio al encender

    // A donde va el servo, en orden. Para cambiar la secuencia alcanza con cambiar esta tabla.
    const int secuencia[] = { ANTIHORARIO, MEDIO, HORARIO, MEDIO };
    constexpr int CANTIDAD_PASOS = sizeof(secuencia) / sizeof(secuencia[0]);

    int posicion = MEDIO;           // donde esta el servo ahora
    int indice = CANTIDAD_PASOS;    // paso de la secuencia; CANTIDAD_PASOS = quieto

    // Manda la posicion actual al servo durante "duracion" milisegundos
    bool Mandar(uint16_t duracion)
    {
        int grados = SENTIDO_INVERTIDO ? RECORRIDO - posicion : posicion;
        return g_servo.setPosicion(grados, duracion);
    }
}

void InicializarPremio(void)
{
    posicion = MEDIO;
    indice = CANTIDAD_PASOS;
    Mandar(MS_AL_ARRANCAR);
}

void LanzarPremio(void)
{
    if (PremioEnCurso())
        return;
    indice = 0;
}

bool PremioEnCurso(void)
{
    return indice < CANTIDAD_PASOS;
}

int AnguloPremio(void)
{
    return posicion - MEDIO;
}

void MaquinaPremio(void)
{
    // Quieto, o el servo todavia esta mandando la tanda anterior: no hay nada que hacer
    if (!PremioEnCurso() || g_servo.activo())
        return;

    int destino = secuencia[indice];

    if (posicion == destino)
    {
        // Llego a este punto de la secuencia. Si es una puertita, se queda abierta un rato
        // (se le siguen mandando pulsos asi no se mueve) y despues sigue con el proximo.
        if (destino != MEDIO)
            Mandar(MS_ABIERTA);
        indice++;
        return;
    }

    // Se acerca al destino de a PASO_GRADOS, sin pasarse
    if (destino > posicion)
        posicion = (posicion + PASO_GRADOS > destino) ? destino : posicion + PASO_GRADOS;
    else
        posicion = (posicion - PASO_GRADOS < destino) ? destino : posicion - PASO_GRADOS;

    // Si el servo no acepta la orden (por ejemplo, no se pudo inicializar) se cancela
    if (!Mandar(MS_POR_PASO))
        indice = CANTIDAD_PASOS;
}
