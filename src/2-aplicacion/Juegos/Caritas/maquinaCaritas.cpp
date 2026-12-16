#include "maquinaCaritas.h"
#include "inicializarInfotronic.h"
#include "aplicacion.h"

namespace
{
    // Carita de 7x7 que se va dibujando. Cada 1 es un pixel a completar.
    const uint8_t cara[7] =
    {
        0b0011100,
        0b0100010,
        0b1010101,
        0b1000001,
        0b1010101,
        0b0101010,
        0b0011100
    };

    // La carita se dibuja al doble de tamano (14x14): cada pixel ocupa un cuadrado de 2x2.
    constexpr int ESCALA = 2;
    constexpr int FILA_CARA = 1;                    // fila de arriba de las dos caritas
    constexpr int COLUMNA_CARA[2] = { 1, 17 };      // jugador 1 a la izquierda, jugador 2 a la derecha

    // Cuantas veces hay que apretar para que aparezca un pixel nuevo de la carita.
    constexpr int PULSACIONES_POR_PIXEL = 2;

    Timer reloj;                    // cuenta regresiva
    EstadoCaritas estado;
    uint8_t cuenta;                 // 3, 2, 1
    uint8_t totalPixeles;           // pixeles que tiene la carita (se cuentan al iniciar)
    uint16_t pulsaciones[2];        // cuantas veces apreto cada jugador
    bool anteriorIzq[2];            // para detectar cuando se APRIETA cada boton
    bool anteriorDer[2];

    void pixel(int fila, int columna)
    {
        if (fila >= 0 && fila < MATRIZ_FILAS && columna >= 0 && columna < MATRIZ_COLUMNAS)
            g_matriz.SetPixel(fila, columna);
    }

    uint8_t PixelesCompletos(int jugador)
    {
        int completos = pulsaciones[jugador] / PULSACIONES_POR_PIXEL;
        if (completos > totalPixeles)
            completos = totalPixeles;
        return completos;
    }

    // Dibuja los primeros "cantidad" pixeles de la carita, fila por fila
    void DibujarCara(int jugador, int cantidad)
    {
        int dibujados = 0;

        for (int f = 0; f < 7; f++)
        {
            for (int c = 0; c < 7; c++)
            {
                if (!(cara[f] & (1U << (6 - c))))
                    continue;

                if (dibujados == cantidad)
                    return;
                dibujados++;

                for (int i = 0; i < ESCALA; i++)
                    for (int j = 0; j < ESCALA; j++)
                        pixel(FILA_CARA + f * ESCALA + i, COLUMNA_CARA[jugador] + c * ESCALA + j);
            }
        }
    }

    void Mostrar()
    {
        if (!g_matriz.Actualizar())
        {
            g_matrizLista = false;
            estado = CARITAS_ERROR_MATRIZ;
        }
    }

    void Dibujar()
    {
        g_matriz.Limpiar();

        // Linea punteada en el medio para separar las dos canchas
        for (int f = 0; f < MATRIZ_FILAS; f += 2)
        {
            pixel(f, 15);
            pixel(f, 16);
        }

        DibujarCara(0, PixelesCompletos(0));
        DibujarCara(1, PixelesCompletos(1));

        Mostrar();
    }

    void DibujarCuenta()
    {
        char numero[] = { char('0' + cuenta), '\0' };

        g_matriz.Limpiar();
        EscribirCentrado(numero, 5);
        Mostrar();
    }

    // Cada segundo de la cuenta regresiva: 3, 2, 1 y arranca
    void PasoCuenta()
    {
        cuenta--;

        if (cuenta == 0)
        {
            estado = CARITAS_EN_CURSO;
            Dibujar();
            return;
        }

        DibujarCuenta();
        reloj.TimerStart(1, PasoCuenta, Timer::SEG);
    }

    // Devuelve true si el boton se acaba de apretar (antes estaba suelto)
    bool SeApreto(DigitalInputs &boton, bool &anterior)
    {
        bool ahora = boton.get();
        bool flanco = ahora && !anterior;
        anterior = ahora;
        return flanco;
    }

    // Lee los botones de un jugador. Vale apretar el izquierdo y el derecho alternados.
    bool LeerJugador(int jugador, DigitalInputs &izq, DigitalInputs &der)
    {
        bool apreto = false;

        if (SeApreto(izq, anteriorIzq[jugador]))
        {
            pulsaciones[jugador]++;
            apreto = true;
        }
        if (SeApreto(der, anteriorDer[jugador]))
        {
            pulsaciones[jugador]++;
            apreto = true;
        }
        return apreto;
    }

    // Durante la cuenta regresiva solo se guarda como estan los botones:
    // apretar antes de tiempo no suma.
    void IgnorarBotones()
    {
        anteriorIzq[0] = g_izqJoy1.get();
        anteriorDer[0] = g_derJoy1.get();
        anteriorIzq[1] = g_izqJoy2.get();
        anteriorDer[1] = g_derJoy2.get();
    }
} // Fin del namespace

void IniciarCaritas()
{
    reloj.TimerStop();

    // Contamos los pixeles de la carita (asi se puede cambiar el dibujo sin tocar nada mas)
    totalPixeles = 0;
    for (int f = 0; f < 7; f++)
        for (int c = 0; c < 7; c++)
            if (cara[f] & (1U << (6 - c)))
                totalPixeles++;

    for (int j = 0; j < 2; j++)
    {
        pulsaciones[j] = 0;
        // Si alguien ya tiene el boton apretado (por ejemplo el que confirmo el juego),
        // no cuenta hasta que lo suelte y lo vuelva a apretar.
        anteriorIzq[j] = true;
        anteriorDer[j] = true;
    }

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_MEDIO))
    {
        g_matrizLista = false;
        estado = CARITAS_ERROR_MATRIZ;
        return;
    }

    estado = CARITAS_CUENTA_REGRESIVA;
    cuenta = 3;
    DibujarCuenta();
    reloj.TimerStart(1, PasoCuenta, Timer::SEG);
}

EstadoCaritas MaquinaCaritas()
{
    if (estado == CARITAS_CUENTA_REGRESIVA)
    {
        IgnorarBotones();
        reloj.TmrEvent();
    }
    else if (estado == CARITAS_EN_CURSO)
    {
        bool cambio = LeerJugador(0, g_izqJoy1, g_derJoy1);
        cambio = LeerJugador(1, g_izqJoy2, g_derJoy2) || cambio;

        // Solo se redibuja cuando alguien apreto, para no mandar la matriz en cada vuelta
        if (cambio)
        {
            Dibujar();

            if (estado == CARITAS_EN_CURSO)
            {
                if (PixelesCompletos(0) == totalPixeles)
                    estado = CARITAS_GANO_1;
                else if (PixelesCompletos(1) == totalPixeles)
                    estado = CARITAS_GANO_2;
            }
        }
    }

    return estado;
}

uint8_t PorcentajeCaritas(uint8_t jugador)
{
    if (jugador > 1 || totalPixeles == 0)
        return 0;
    return PixelesCompletos(jugador) * 100 / totalPixeles;
}
