#include "utilJuegos.h"
#include "aplicacion.h"

namespace
{
    uint32_t semilla = 12345;

    Timer relojCuenta;
    uint8_t cuenta = 0;         // 3, 2, 1 (0 = termino)

    void DibujarCuenta()
    {
        char numero[] = { char('0' + cuenta), '\0' };

        g_matriz.Limpiar();
        EscribirCentrado(numero, 5);
        MostrarMatriz();
    }

    void PasoCuenta()
    {
        cuenta--;

        if (cuenta > 0)
        {
            DibujarCuenta();
            relojCuenta.TimerStart(1, PasoCuenta, Timer::SEG);
        }
    }
}

void PixelJuego(int fila, int columna)
{
    if (fila >= 0 && fila < MATRIZ_FILAS && columna >= 0 && columna < MATRIZ_COLUMNAS)
        g_matriz.SetPixel(fila, columna);
}

bool MostrarMatriz(void)
{
    if (!g_matriz.Actualizar())
    {
        g_matrizLista = false;
        return false;
    }
    return true;
}

bool SeApreto(DigitalInputs &boton, bool &anterior)
{
    bool ahora = boton.get();
    bool flanco = ahora && !anterior;
    anterior = ahora;
    return flanco;
}

uint16_t Azar(uint16_t maximo)
{
    // Generador congruencial lineal (el mismo que usa la viborita para las manzanas)
    semilla = semilla * 1664525u + 1013904223u;

    if (maximo == 0)
        return 0;
    return (semilla >> 8) % maximo;
}

void MezclarAzar(void)
{
    semilla++;
}

void IniciarCuentaRegresiva(void)
{
    cuenta = 3;
    DibujarCuenta();
    relojCuenta.TimerStart(1, PasoCuenta, Timer::SEG);
}

bool CuentaRegresivaTerminada(void)
{
    relojCuenta.TmrEvent();
    return cuenta == 0;
}
