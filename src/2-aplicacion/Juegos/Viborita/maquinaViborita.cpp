#include "maquinaViborita.h"
#include "inicializarInfotronic.h"

namespace
{
    struct Celda
    {
        uint8_t fila;
        uint8_t columna;
    };

    constexpr int CAPACIDAD = MATRIZ_FILAS * MATRIZ_COLUMNAS;
    constexpr int LONGITUD_INICIAL = 3;

    Celda cuerpo[CAPACIDAD];  // cuerpo[0] es la cabeza
    uint16_t longitud;
    Celda manzana;

    Timer reloj;
    EstadoViborita estado;
    Joystick::direccion_t rumbo;
    Joystick::direccion_t proximoRumbo;
    uint8_t scoreViborita = 0;

    uint32_t semilla = 731;




    void ColocarManzana()
    {
        // Cada bit representa una columna ocupada en esa fila.
        uint32_t ocupadas[MATRIZ_FILAS] = {};

        for (int i = 0; i < longitud; i++)
            ocupadas[cuerpo[i].fila] |= 1UL << cuerpo[i].columna;

        semilla = semilla * 1664525u + 1013904223u;
        int libresAntes = (semilla >> 8) % (CAPACIDAD - longitud);

        for (uint8_t fila = 0; fila < MATRIZ_FILAS; fila++)
        {
            for (uint8_t columna = 0; columna < MATRIZ_COLUMNAS; columna++)
            {
                if (ocupadas[fila] & (1UL << columna))
                    continue;

                if (libresAntes == 0)
                {
                    manzana = {fila, columna};
                    return;
                }

                libresAntes--;
            }
        }
    }

    void Dibujar()
    {
        g_matriz.Limpiar();

        for (int i = 0; i < longitud; i++)
            g_matriz.SetPixel(cuerpo[i].fila, cuerpo[i].columna);

        if (longitud < CAPACIDAD)
            g_matriz.SetPixel(manzana.fila, manzana.columna);

        if (!g_matriz.Actualizar())
        {
            g_matrizLista = false;
            estado = VIBORITA_ERROR_MATRIZ;
        }
    }

    void Avanzar();

    void ProgramarPaso()
    {
        // Arranca en 500 ms. Cada tres manzanas baja 100 ms, hasta 100 ms.
    	int decimas = 5 - PuntajeViborita() / 3;

        if (decimas < 1)
            decimas = 1;

        reloj.TimerStart(decimas, Avanzar, Timer::DEC);
    }

    void Avanzar()
    {
        rumbo = proximoRumbo;

        int fila = cuerpo[0].fila;
        int columna = cuerpo[0].columna;

        switch (rumbo)
        {
            case Joystick::ARRIBA:    fila--;    break;
            case Joystick::ABAJO:     fila++;    break;
            case Joystick::IZQUIERDA: columna--; break;
            case Joystick::DERECHA:   columna++; break;
            default: return;
        }

        // El borde entre las dos tiras (filas 7 y 8) se cruza normalmente.
        if (fila < 0 || fila >= MATRIZ_FILAS ||
            columna < 0 || columna >= MATRIZ_COLUMNAS)
        {
            estado = VIBORITA_PERDIDA;
            return;
        }

        bool come = fila == manzana.fila && columna == manzana.columna;

        // Si no come, la cola libera su celda en este mismo paso.
        int segmentosQueQuedan = longitud - 1;
        if (come)
            segmentosQueQuedan++;

        for (int i = 0; i < segmentosQueQuedan; i++)
        {
            if (fila == cuerpo[i].fila && columna == cuerpo[i].columna)
            {
                estado = VIBORITA_PERDIDA;
                return;
            }
        }

        if (come){
            longitud++;
            scoreViborita+=1;
        }

        // Desplazamos desde la cola para conservar las posiciones anteriores.
        for (int i = longitud - 1; i > 0; i--)
            cuerpo[i] = cuerpo[i - 1];

        cuerpo[0] = {static_cast<uint8_t>(fila),
                     static_cast<uint8_t>(columna)};

        if (longitud == CAPACIDAD)
            estado = VIBORITA_GANADA;
        else if (come)
            ColocarManzana();

        Dibujar();

        if (estado == VIBORITA_EN_CURSO)
            ProgramarPaso();
    }
} // Fin del namespace

void IniciarViborita()
{
    reloj.TimerStop();
    scoreViborita =0;
    estado = VIBORITA_EN_CURSO;
    longitud = LONGITUD_INICIAL;
    rumbo = Joystick::DERECHA;
    proximoRumbo = rumbo;

    for (int i = 0; i < longitud; i++)
        cuerpo[i] = {7, static_cast<uint8_t>(15 - i)};

    if (!g_matrizLista || !g_matriz.SetIntensidad(7))
    {
        g_matrizLista = false;
        estado = VIBORITA_ERROR_MATRIZ;
        return;
    }

    ColocarManzana();
    Dibujar();

    if (estado == VIBORITA_EN_CURSO)
        ProgramarPaso();
}

EstadoViborita MaquinaViborita()
{
    if (estado == VIBORITA_EN_CURSO)
    {
        // Guardamos un giro hasta que el timer haga avanzar la cabeza.
        if (proximoRumbo == rumbo)
        {
            Joystick::direccion_t lectura = g_joy1.GetDireccion();

            bool horizontal = rumbo == Joystick::DERECHA ||
                              rumbo == Joystick::IZQUIERDA;

            bool pideHorizontal = lectura == Joystick::DERECHA ||
                                  lectura == Joystick::IZQUIERDA;

            if (lectura != Joystick::CENTRO && horizontal != pideHorizontal)
                proximoRumbo = lectura;
        }

        reloj.TmrEvent();
    }

    return estado;
}

uint16_t PuntajeViborita()
{
    return longitud >= LONGITUD_INICIAL ? longitud - LONGITUD_INICIAL : 0;
}

uint8_t viboritaScore(void){
	return scoreViborita;
}
