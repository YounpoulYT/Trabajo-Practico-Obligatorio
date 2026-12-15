#include "maquinaTron.h"
#include "inicializarInfotronic.h"
#include "Juegos/utilJuegos.h"

namespace
{
    constexpr int DECIMAS_POR_PASO = 1;     // las motos avanzan un lugar por decima

    struct Moto
    {
        int fila;
        int columna;
        Joystick::direccion_t rumbo;
        Joystick::direccion_t proximoRumbo;
    };

    Timer reloj;
    EstadoTron estado;
    Moto motos[2];

    // Cada bit es una columna ocupada por una estela (32 columnas = 32 bits)
    uint32_t ocupada[MATRIZ_FILAS];

    bool EstaOcupada(int fila, int columna)
    {
        return ocupada[fila] & (1UL << columna);
    }

    void Ocupar(int fila, int columna)
    {
        ocupada[fila] |= 1UL << columna;
    }

    void Dibujar()
    {
        g_matriz.Limpiar();

        for (int f = 0; f < MATRIZ_FILAS; f++)
            for (int c = 0; c < MATRIZ_COLUMNAS; c++)
                if (EstaOcupada(f, c))
                    g_matriz.SetPixel(f, c);

        if (!MostrarMatriz())
            estado = TRON_ERROR_MATRIZ;
    }

    bool SonOpuestos(Joystick::direccion_t a, Joystick::direccion_t b)
    {
        return (a == Joystick::ARRIBA && b == Joystick::ABAJO) ||
               (a == Joystick::ABAJO && b == Joystick::ARRIBA) ||
               (a == Joystick::IZQUIERDA && b == Joystick::DERECHA) ||
               (a == Joystick::DERECHA && b == Joystick::IZQUIERDA);
    }

    // Guarda el giro que pide el jugador; no se puede volver para atras
    void LeerJoystick(Moto &moto, Joystick &joy)
    {
        Joystick::direccion_t lectura = joy.GetDireccion();

        if (lectura != Joystick::CENTRO && !SonOpuestos(lectura, moto.rumbo))
            moto.proximoRumbo = lectura;
    }

    // Mueve la moto un lugar. Devuelve true si choca.
    bool Avanzar(Moto &moto)
    {
        moto.rumbo = moto.proximoRumbo;

        switch (moto.rumbo)
        {
            case Joystick::ARRIBA:    moto.fila--;    break;
            case Joystick::ABAJO:     moto.fila++;    break;
            case Joystick::IZQUIERDA: moto.columna--; break;
            case Joystick::DERECHA:   moto.columna++; break;
            default: break;
        }

        if (moto.fila < 0 || moto.fila >= MATRIZ_FILAS ||
            moto.columna < 0 || moto.columna >= MATRIZ_COLUMNAS)
            return true;

        return EstaOcupada(moto.fila, moto.columna);
    }

    void Paso()
    {
        bool choco1 = Avanzar(motos[0]);
        bool choco2 = Avanzar(motos[1]);

        // Si las dos cabezas caen en el mismo lugar, chocan las dos
        if (motos[0].fila == motos[1].fila && motos[0].columna == motos[1].columna)
            choco1 = choco2 = true;

        if (choco1 && choco2)
            estado = TRON_EMPATE;
        else if (choco1)
            estado = TRON_GANO_2;
        else if (choco2)
            estado = TRON_GANO_1;
        else
        {
            Ocupar(motos[0].fila, motos[0].columna);
            Ocupar(motos[1].fila, motos[1].columna);
            Dibujar();
        }

        if (estado == TRON_EN_CURSO)
            reloj.TimerStart(DECIMAS_POR_PASO, Paso, Timer::DEC);
    }
}

void IniciarTron()
{
    reloj.TimerStop();

    for (int f = 0; f < MATRIZ_FILAS; f++)
        ocupada[f] = 0;

    // Jugador 1 a la izquierda yendo a la derecha, jugador 2 al reves
    motos[0] = { 7, 3, Joystick::DERECHA, Joystick::DERECHA };
    motos[1] = { 8, MATRIZ_COLUMNAS - 4, Joystick::IZQUIERDA, Joystick::IZQUIERDA };
    Ocupar(motos[0].fila, motos[0].columna);
    Ocupar(motos[1].fila, motos[1].columna);

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_MEDIO))
    {
        g_matrizLista = false;
        estado = TRON_ERROR_MATRIZ;
        return;
    }

    estado = TRON_CUENTA_REGRESIVA;
    IniciarCuentaRegresiva();
}

EstadoTron MaquinaTron()
{
    if (estado == TRON_CUENTA_REGRESIVA)
    {
        if (CuentaRegresivaTerminada())
        {
            estado = TRON_EN_CURSO;
            Dibujar();
            reloj.TimerStart(DECIMAS_POR_PASO, Paso, Timer::DEC);
        }
    }
    else if (estado == TRON_EN_CURSO)
    {
        LeerJoystick(motos[0], g_joy1);
        LeerJoystick(motos[1], g_joy2);
        reloj.TmrEvent();
    }

    return estado;
}
