#include "maquinaDuelo.h"
#include "inicializarInfotronic.h"
#include "aplicacion.h"
#include "Juegos/utilJuegos.h"

namespace
{
    // La senal aparece entre 2 y 5 segundos despues de que se paran los vaqueros (al azar)
    constexpr uint16_t ESPERA_MINIMA = 20;     // decimas
    constexpr uint16_t ESPERA_VARIABLE = 30;   // decimas
    constexpr uint16_t TIEMPO_DISPARO = 15;    // decimas que se ve el disparo antes del resultado

    // Dibujos ("sprites") de 14 filas. Cada '#' es un LED prendido.
    // Estan mirando a la derecha (jugador 1); el jugador 2 se dibuja espejado.
    // Qt tiene los MISMOS dibujos (animaciones.cpp) para que se vea igual.
    constexpr int ALTO_VAQUERO = 14;

    const char *const VAQUERO_PARADO[ALTO_VAQUERO] =
    {
        "..###..",
        "..###..",
        "#######",      // ala del sombrero
        "..###..",
        "..###..",
        "...#...",
        ".#####.",
        "#.###.#",
        "#.###.#",
        "#.###.#",
        "..#.#.#",      // la pistola en la cartuchera
        "..#.#..",
        "..#.#..",
        ".##.##."
    };

    const char *const VAQUERO_DISPARANDO[ALTO_VAQUERO] =
    {
        "..###....",
        "..###....",
        "#######..",
        "..###....",
        "..###....",
        "...#.....",
        ".#####...",
        "#.#######",    // brazo estirado con la pistola
        "#.###..#.",
        "#.###....",
        "..#.#....",
        "..#.#....",
        "..#.#....",
        ".##.##..."
    };

    // El que pierde queda tirado en el piso (3 filas)
    constexpr int ALTO_CAIDO = 3;
    const char *const VAQUERO_CAIDO[ALTO_CAIDO] =
    {
        "###.........",     // el sombrero volando
        ".##..#...#..",
        ".##########."
    };

    // Un cactus en el medio mientras esperan
    constexpr int ALTO_CACTUS = 7;
    const char *const CACTUS[ALTO_CACTUS] =
    {
        "..#..",
        "..#.#",
        "#.#.#",
        "#.###",
        "###..",
        "..#..",
        "..#.."
    };

    // Donde se para cada vaquero (columna del borde de afuera) y la fila de arriba del dibujo
    constexpr int COLUMNA_J1 = 2;
    constexpr int COLUMNA_J2 = MATRIZ_COLUMNAS - 1 - 2;
    constexpr int FILA_VAQUERO = 1;
    constexpr int FILA_PISO = MATRIZ_FILAS - 1;

    Timer reloj;
    EstadoDuelo estado;
    int ganador;                // 1 o 2, cuando alguien disparo
    bool salidaEnFalso;         // alguien apreto antes de la senal
    bool anterior[2][3];        // por jugador: palanca, izquierdo, derecho

    void Mostrar()
    {
        if (!MostrarMatriz())
            estado = DUELO_ERROR_MATRIZ;
    }

    // Dibuja un sprite con su esquina de arriba en "fila".
    // Si espejado es false, "columna" es su borde izquierdo y se dibuja tal cual.
    // Si espejado es true, "columna" es su borde derecho y se dibuja dado vuelta.
    void DibujarSprite(const char *const sprite[], int alto, int fila, int columna, bool espejado)
    {
        for (int f = 0; f < alto; f++)
        {
            for (int c = 0; sprite[f][c] != '\0'; c++)
            {
                if (sprite[f][c] == '#')
                    PixelJuego(fila + f, espejado ? columna - c : columna + c);
            }
        }
    }

    void DibujarPiso()
    {
        for (int c = 0; c < MATRIZ_COLUMNAS; c++)
            PixelJuego(FILA_PISO, c);
    }

    // Los dos vaqueros parados, frente a frente
    void DibujarVaqueros()
    {
        DibujarSprite(VAQUERO_PARADO, ALTO_VAQUERO, FILA_VAQUERO, COLUMNA_J1, false);
        DibujarSprite(VAQUERO_PARADO, ALTO_VAQUERO, FILA_VAQUERO, COLUMNA_J2, true);
        DibujarPiso();
    }

    // Esperando: los vaqueros y el cactus en el medio
    void DibujarListos()
    {
        g_matriz.Limpiar();
        DibujarVaqueros();
        DibujarSprite(CACTUS, ALTO_CACTUS, FILA_PISO - ALTO_CACTUS, MATRIZ_COLUMNAS / 2 - 2, false);
        Mostrar();
    }

    // La senal: los vaqueros, "YA!" en el medio y un marco alrededor de toda la matriz
    void DibujarYa()
    {
        g_matriz.Limpiar();
        DibujarVaqueros();

        for (int c = 0; c < MATRIZ_COLUMNAS; c++)
            PixelJuego(0, c);
        for (int f = 0; f < MATRIZ_FILAS; f++)
        {
            PixelJuego(f, 0);
            PixelJuego(f, MATRIZ_COLUMNAS - 1);
        }

        EscribirCentrado("YA!", 4);
        Mostrar();
    }

    // El ganador dispara y el otro queda tirado. La bala deja una linea punteada.
    void DibujarDisparo()
    {
        g_matriz.Limpiar();
        DibujarPiso();

        int filaBala = FILA_VAQUERO + 7;    // la fila del brazo estirado

        if (ganador == 1)
        {
            DibujarSprite(VAQUERO_DISPARANDO, ALTO_VAQUERO, FILA_VAQUERO, COLUMNA_J1, false);
            DibujarSprite(VAQUERO_CAIDO, ALTO_CAIDO, FILA_PISO - ALTO_CAIDO, COLUMNA_J2, true);
            for (int c = COLUMNA_J1 + 10; c < COLUMNA_J2 - 4; c += 2)
                PixelJuego(filaBala, c);
        }
        else
        {
            DibujarSprite(VAQUERO_DISPARANDO, ALTO_VAQUERO, FILA_VAQUERO, COLUMNA_J2, true);
            DibujarSprite(VAQUERO_CAIDO, ALTO_CAIDO, FILA_PISO - ALTO_CAIDO, COLUMNA_J1, false);
            for (int c = COLUMNA_J2 - 10; c > COLUMNA_J1 + 4; c -= 2)
                PixelJuego(filaBala, c);
        }
        Mostrar();
    }

    void Senal()
    {
        estado = DUELO_YA;
        DibujarYa();
    }

    // Termino de verse el disparo: ahora si se avisa quien gano
    void FinDisparo()
    {
        estado = (ganador == 1) ? DUELO_GANO_1 : DUELO_GANO_2;
    }

    void Disparar(int jugador)
    {
        ganador = jugador;
        estado = DUELO_DISPARO;
        DibujarDisparo();
        reloj.TimerStart(TIEMPO_DISPARO, FinDisparo, Timer::DEC);
    }

    // Devuelve true si el jugador acaba de apretar cualquiera de sus tres botones
    bool Apreto(int jugador, DigitalInputs &sw, DigitalInputs &izq, DigitalInputs &der)
    {
        bool a = SeApreto(sw, anterior[jugador][0]);
        bool b = SeApreto(izq, anterior[jugador][1]);
        bool c = SeApreto(der, anterior[jugador][2]);
        return a || b || c;
    }
}

void IniciarDuelo()
{
    reloj.TimerStop();

    // Si alguien ya tiene un boton apretado (el que confirmo el juego),
    // no cuenta hasta que lo suelte y lo vuelva a apretar.
    for (int j = 0; j < 2; j++)
        for (int b = 0; b < 3; b++)
            anterior[j][b] = true;

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_ALTO))
    {
        g_matrizLista = false;
        estado = DUELO_ERROR_MATRIZ;
        return;
    }

    salidaEnFalso = false;
    ganador = 0;
    estado = DUELO_ESPERANDO;
    DibujarListos();
    reloj.TimerStart(ESPERA_MINIMA + Azar(ESPERA_VARIABLE), Senal, Timer::DEC);
}

EstadoDuelo MaquinaDuelo()
{
    if (estado == DUELO_ESPERANDO || estado == DUELO_YA)
    {
        bool apreto1 = Apreto(0, g_swJoy1, g_izqJoy1, g_derJoy1);
        bool apreto2 = Apreto(1, g_swJoy2, g_izqJoy2, g_derJoy2);

        if (estado == DUELO_ESPERANDO)
        {
            // Apretar antes de la senal: pierde el que se adelanto (el otro le dispara)
            if (apreto1)
            {
                salidaEnFalso = true;
                Disparar(2);
            }
            else if (apreto2)
            {
                salidaEnFalso = true;
                Disparar(1);
            }
            else
                reloj.TmrEvent();
        }
        else
        {
            if (apreto1)
                Disparar(1);
            else if (apreto2)
                Disparar(2);
        }
    }
    else if (estado == DUELO_DISPARO)
        reloj.TmrEvent();

    return estado;
}

bool SalidaEnFalsoDuelo()
{
    return salidaEnFalso;
}
