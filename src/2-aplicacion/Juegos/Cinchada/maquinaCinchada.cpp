#include "maquinaCinchada.h"
#include "inicializarInfotronic.h"
#include "Juegos/utilJuegos.h"

namespace
{
    // El nudo arranca en el medio (posicion 0). Jugador 1 tira hacia la izquierda
    // (posicion negativa) y jugador 2 hacia la derecha. Gana el que llega a LIMITE.
    constexpr int LIMITE = 12;
    constexpr int COLUMNA_CENTRO = 15;
    constexpr int FILA_SOGA = 7;

    EstadoCinchada estado;
    int posicion;
    bool anteriorIzq[2];        // para detectar cuando se APRIETA cada boton
    bool anteriorDer[2];

    void Dibujar()
    {
        g_matriz.Limpiar();

        // Soga de lado a lado
        for (int c = 0; c < MATRIZ_COLUMNAS; c++)
            PixelJuego(FILA_SOGA, c);

        // Lineas de cada jugador: si el nudo llega ahi, gana
        for (int f = FILA_SOGA - 4; f <= FILA_SOGA + 4; f++)
        {
            PixelJuego(f, COLUMNA_CENTRO - LIMITE - 1);
            PixelJuego(f, COLUMNA_CENTRO + LIMITE + 1);
        }

        // Marca del medio (arriba y abajo)
        PixelJuego(0, COLUMNA_CENTRO);
        PixelJuego(MATRIZ_FILAS - 1, COLUMNA_CENTRO);

        // Nudo de 3x3
        int columna = COLUMNA_CENTRO + posicion;
        for (int f = FILA_SOGA - 1; f <= FILA_SOGA + 1; f++)
            for (int c = columna - 1; c <= columna + 1; c++)
                PixelJuego(f, c);

        if (!MostrarMatriz())
            estado = CINCHADA_ERROR_MATRIZ;
    }

    // Cuantas veces apreto el jugador en esta vuelta (vale alternar izquierdo y derecho)
    int Tirones(int jugador, DigitalInputs &izq, DigitalInputs &der)
    {
        int tirones = 0;
        if (SeApreto(izq, anteriorIzq[jugador]))
            tirones++;
        if (SeApreto(der, anteriorDer[jugador]))
            tirones++;
        return tirones;
    }

    // Durante la cuenta solo se guarda como estan los botones: apretar antes no suma
    void IgnorarBotones()
    {
        anteriorIzq[0] = g_izqJoy1.get();
        anteriorDer[0] = g_derJoy1.get();
        anteriorIzq[1] = g_izqJoy2.get();
        anteriorDer[1] = g_derJoy2.get();
    }
}

void IniciarCinchada()
{
    posicion = 0;

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_MEDIO))
    {
        g_matrizLista = false;
        estado = CINCHADA_ERROR_MATRIZ;
        return;
    }

    estado = CINCHADA_CUENTA_REGRESIVA;
    IniciarCuentaRegresiva();
}

EstadoCinchada MaquinaCinchada()
{
    if (estado == CINCHADA_CUENTA_REGRESIVA)
    {
        IgnorarBotones();
        if (CuentaRegresivaTerminada())
        {
            estado = CINCHADA_EN_CURSO;
            Dibujar();
        }
    }
    else if (estado == CINCHADA_EN_CURSO)
    {
        int tirones1 = Tirones(0, g_izqJoy1, g_derJoy1);
        int tirones2 = Tirones(1, g_izqJoy2, g_derJoy2);

        // Solo se redibuja cuando alguien tiro, para no mandar la matriz en cada vuelta
        if (tirones1 != tirones2)
        {
            posicion += tirones2 - tirones1;

            if (posicion <= -LIMITE)
                estado = CINCHADA_GANO_1;
            else if (posicion >= LIMITE)
                estado = CINCHADA_GANO_2;
            else
                Dibujar();
        }
    }

    return estado;
}

int PosicionCinchada()
{
    return posicion;
}
