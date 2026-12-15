#include "maquinaFlappy.h"
#include "inicializarInfotronic.h"
#include "Juegos/utilJuegos.h"

namespace
{
    constexpr int COLUMNA_PAJARO = 5;       // el pajaro ocupa esta columna y la siguiente
    constexpr int HUECO = 6;                // filas libres de cada tubo
    constexpr int ANCHO_TUBO = 2;
    constexpr int DISTANCIA_TUBOS = 12;     // columnas entre un tubo y el siguiente
    constexpr int MAX_TUBOS = 3;
    constexpr int DECIMAS_POR_PASO = 1;
    constexpr int IMPULSO = -3;             // velocidad al aletear (negativa = hacia arriba)
    constexpr int VELOCIDAD_MAXIMA = 2;     // velocidad maxima de caida

    struct Tubo
    {
        int columna;        // columna de la izquierda del tubo
        int hueco;          // primera fila libre
        bool contado;       // ya se sumo el punto de este tubo
    };

    Timer reloj;
    EstadoFlappy estado;
    // La altura se cuenta en MEDIAS filas para que la caida sea mas suave:
    // la fila en la matriz es altura / 2
    int altura;
    int velocidad;          // medias filas por paso (positiva = hacia abajo)
    Tubo tubos[MAX_TUBOS];
    int cantidadTubos;
    uint16_t puntos;
    uint8_t pasos;
    bool anterior[3];       // palanca, izquierdo y derecho del jugador 1

    bool Aleteo()
    {
        bool a = SeApreto(g_swJoy1, anterior[0]);
        bool b = SeApreto(g_izqJoy1, anterior[1]);
        bool c = SeApreto(g_derJoy1, anterior[2]);
        return a || b || c;
    }

    void NuevoTubo(int columna)
    {
        if (cantidadTubos == MAX_TUBOS)
            return;
        tubos[cantidadTubos].columna = columna;
        tubos[cantidadTubos].hueco = 2 + Azar(MATRIZ_FILAS - HUECO - 3);
        tubos[cantidadTubos].contado = false;
        cantidadTubos++;
    }

    void Dibujar()
    {
        g_matriz.Limpiar();

        for (int i = 0; i < cantidadTubos; i++)
            for (int c = 0; c < ANCHO_TUBO; c++)
                for (int f = 0; f < MATRIZ_FILAS; f++)
                    if (f < tubos[i].hueco || f >= tubos[i].hueco + HUECO)
                        PixelJuego(f, tubos[i].columna + c);

        PixelJuego(altura / 2, COLUMNA_PAJARO);
        PixelJuego(altura / 2, COLUMNA_PAJARO + 1);

        if (!MostrarMatriz())
            estado = FLAPPY_ERROR_MATRIZ;
    }

    bool Choco()
    {
        int fila = altura / 2;

        if (fila >= MATRIZ_FILAS)
            return true;        // se cayo al piso

        for (int i = 0; i < cantidadTubos; i++)
        {
            bool mismaColumna = tubos[i].columna <= COLUMNA_PAJARO + 1 &&
                                tubos[i].columna + ANCHO_TUBO - 1 >= COLUMNA_PAJARO;
            bool fueraDelHueco = fila < tubos[i].hueco || fila >= tubos[i].hueco + HUECO;
            if (mismaColumna && fueraDelHueco)
                return true;
        }
        return false;
    }

    void MoverTubos()
    {
        for (int i = 0; i < cantidadTubos; i++)
        {
            tubos[i].columna--;

            if (!tubos[i].contado && tubos[i].columna + ANCHO_TUBO - 1 < COLUMNA_PAJARO)
            {
                tubos[i].contado = true;
                puntos++;
            }
        }

        // El primer tubo salio por la izquierda: se saca de la lista
        if (cantidadTubos > 0 && tubos[0].columna + ANCHO_TUBO <= 0)
        {
            for (int i = 1; i < cantidadTubos; i++)
                tubos[i - 1] = tubos[i];
            cantidadTubos--;
        }

        // Cuando el ultimo tubo se alejo lo suficiente, entra uno nuevo por la derecha
        if (cantidadTubos == 0 || tubos[cantidadTubos - 1].columna <= MATRIZ_COLUMNAS - DISTANCIA_TUBOS)
            NuevoTubo(MATRIZ_COLUMNAS);
    }

    void Paso()
    {
        // Gravedad: la velocidad de caida aumenta hasta un maximo
        if (velocidad < VELOCIDAD_MAXIMA)
            velocidad++;
        altura += velocidad;
        if (altura < 0)
        {
            altura = 0;         // el techo no mata, solo frena
            velocidad = 0;
        }

        // Los tubos avanzan una columna cada 2 pasos
        pasos++;
        if ((pasos % 2) == 0)
            MoverTubos();

        if (Choco())
            estado = FLAPPY_PERDIDA;
        else
        {
            Dibujar();
            if (estado == FLAPPY_EN_CURSO)
                reloj.TimerStart(DECIMAS_POR_PASO, Paso, Timer::DEC);
        }
    }
}

void IniciarFlappy()
{
    reloj.TimerStop();

    altura = MATRIZ_FILAS;      // fila 8 (en medias filas)
    velocidad = 0;
    cantidadTubos = 0;
    puntos = 0;
    pasos = 0;

    // Si el boton que confirmo el juego sigue apretado, no cuenta hasta soltarlo
    for (int b = 0; b < 3; b++)
        anterior[b] = true;

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_MEDIO))
    {
        g_matrizLista = false;
        estado = FLAPPY_ERROR_MATRIZ;
        return;
    }

    estado = FLAPPY_ESPERANDO;
    Dibujar();
}

EstadoFlappy MaquinaFlappy()
{
    if (estado == FLAPPY_ESPERANDO)
    {
        if (Aleteo())
        {
            estado = FLAPPY_EN_CURSO;
            velocidad = IMPULSO;
            NuevoTubo(MATRIZ_COLUMNAS);
            reloj.TimerStart(DECIMAS_POR_PASO, Paso, Timer::DEC);
        }
    }
    else if (estado == FLAPPY_EN_CURSO)
    {
        if (Aleteo())
            velocidad = IMPULSO;
        reloj.TmrEvent();
    }

    return estado;
}

uint16_t PuntajeFlappy()
{
    return puntos;
}
