#include "maquinaDino.h"
#include "inicializarInfotronic.h"
#include "Juegos/utilJuegos.h"

namespace
{
    constexpr int FILA_PISO = MATRIZ_FILAS - 1;
    constexpr int COLUMNA_DINO = 3;         // el dino ocupa esta columna y la siguiente
    constexpr int ALTO_DINO = 3;
    constexpr int MAX_CACTUS = 4;
    constexpr int DECIMAS_POR_PASO = 1;
    constexpr int PUNTOS_PARA_ACELERAR = 5; // al principio los cactus van a la mitad de velocidad

    // Altura del dino en cada paso del salto (10 pasos: 10 columnas que avanzan los cactus)
    const uint8_t alturaSalto[] = { 2, 4, 5, 6, 6, 6, 5, 4, 2, 0 };
    constexpr int PASOS_SALTO = sizeof(alturaSalto) / sizeof(alturaSalto[0]);

    struct Cactus
    {
        int columna;
        int alto;           // 2 o 3 pixeles
        bool contado;       // ya se sumo el punto de este cactus
    };

    Timer reloj;
    EstadoDino estado;
    int pasoSalto;          // -1 = en el piso
    Cactus cactus[MAX_CACTUS];
    int cantidadCactus;
    int proximaDistancia;   // columnas hasta el proximo cactus
    uint16_t puntos;
    uint8_t pasos;
    bool anterior[3];       // palanca, izquierdo y derecho del jugador 1

    int AlturaDino()
    {
        return (pasoSalto < 0) ? 0 : alturaSalto[pasoSalto];
    }

    bool PideSaltar()
    {
        bool a = SeApreto(g_swJoy1, anterior[0]);
        bool b = SeApreto(g_izqJoy1, anterior[1]);
        bool c = SeApreto(g_derJoy1, anterior[2]);
        return a || b || c || g_joy1.GetDireccion() == Joystick::ARRIBA;
    }

    void NuevoCactus()
    {
        if (cantidadCactus == MAX_CACTUS)
            return;
        cactus[cantidadCactus].columna = MATRIZ_COLUMNAS - 1;
        cactus[cantidadCactus].alto = 2 + Azar(2);
        cactus[cantidadCactus].contado = false;
        cantidadCactus++;
        proximaDistancia = 10 + Azar(10);
    }

    void Dibujar()
    {
        g_matriz.Limpiar();

        for (int c = 0; c < MATRIZ_COLUMNAS; c++)
            PixelJuego(FILA_PISO, c);

        for (int i = 0; i < cantidadCactus; i++)
            for (int f = 0; f < cactus[i].alto; f++)
                PixelJuego(FILA_PISO - 1 - f, cactus[i].columna);

        // Dino: cuerpo de 2x2 y la cabeza arriba a la derecha
        int abajo = FILA_PISO - 1 - AlturaDino();
        PixelJuego(abajo, COLUMNA_DINO);
        PixelJuego(abajo, COLUMNA_DINO + 1);
        PixelJuego(abajo - 1, COLUMNA_DINO);
        PixelJuego(abajo - 1, COLUMNA_DINO + 1);
        PixelJuego(abajo - 2, COLUMNA_DINO + 1);

        if (!MostrarMatriz())
            estado = DINO_ERROR_MATRIZ;
    }

    bool Choco()
    {
        int abajoDino = FILA_PISO - 1 - AlturaDino();

        for (int i = 0; i < cantidadCactus; i++)
        {
            int arribaCactus = FILA_PISO - cactus[i].alto;
            bool mismaColumna = cactus[i].columna == COLUMNA_DINO || cactus[i].columna == COLUMNA_DINO + 1;
            if (mismaColumna && abajoDino >= arribaCactus)
                return true;
        }
        return false;
    }

    void MoverCactus()
    {
        for (int i = 0; i < cantidadCactus; i++)
        {
            cactus[i].columna--;

            if (!cactus[i].contado && cactus[i].columna < COLUMNA_DINO)
            {
                cactus[i].contado = true;
                puntos++;
            }
        }

        // El primer cactus salio por la izquierda: se saca de la lista
        if (cantidadCactus > 0 && cactus[0].columna < 0)
        {
            for (int i = 1; i < cantidadCactus; i++)
                cactus[i - 1] = cactus[i];
            cantidadCactus--;
        }

        proximaDistancia--;
        if (proximaDistancia <= 0)
            NuevoCactus();
    }

    void Paso()
    {
        // Al principio el mundo avanza cada 2 pasos; despues, en cada paso.
        // El salto avanza junto con los cactus: asi un salto siempre cubre la
        // misma distancia, vayan lentos o rapidos.
        pasos++;
        if (puntos >= PUNTOS_PARA_ACELERAR || (pasos % 2) == 0)
        {
            if (pasoSalto >= 0)
            {
                pasoSalto++;
                if (pasoSalto == PASOS_SALTO)
                    pasoSalto = -1;
            }
            MoverCactus();
        }

        if (Choco())
            estado = DINO_PERDIDA;
        else
        {
            Dibujar();
            if (estado == DINO_EN_CURSO)
                reloj.TimerStart(DECIMAS_POR_PASO, Paso, Timer::DEC);
        }
    }
}

void IniciarDino()
{
    reloj.TimerStop();

    pasoSalto = -1;
    cantidadCactus = 0;
    proximaDistancia = 0;
    puntos = 0;
    pasos = 0;

    // Si el boton que confirmo el juego sigue apretado, no cuenta hasta soltarlo
    for (int b = 0; b < 3; b++)
        anterior[b] = true;

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_MEDIO))
    {
        g_matrizLista = false;
        estado = DINO_ERROR_MATRIZ;
        return;
    }

    estado = DINO_EN_CURSO;
    NuevoCactus();
    Dibujar();
    reloj.TimerStart(DECIMAS_POR_PASO, Paso, Timer::DEC);
}

EstadoDino MaquinaDino()
{
    if (estado == DINO_EN_CURSO)
    {
        // Solo se puede saltar desde el piso
        if (PideSaltar() && pasoSalto < 0)
            pasoSalto = 0;

        reloj.TmrEvent();
    }

    return estado;
}

uint16_t PuntajeDino()
{
    return puntos;
}
