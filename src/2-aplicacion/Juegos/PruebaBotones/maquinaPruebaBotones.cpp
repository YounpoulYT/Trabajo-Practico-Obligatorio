#include "maquinaPruebaBotones.h"
#include "inicializarInfotronic.h"
#include "Juegos/utilJuegos.h"

namespace
{
    constexpr int DECIMAS_PARA_SALIR = 20;  // 2 segundos con la palanca del jugador 1 apretada

    // Lugar de cada cosa en la matriz (columna de la izquierda). Entre cada cosa queda
    // una columna libre, y entre los dos jugadores dos:
    //   J1: palanca 0-6, izquierdo 8-10, derecho 12-14 | J2: izquierdo 17-19, derecho 21-23, palanca 25-31
    constexpr int COLUMNA_PALANCA_J1 = 0;   // cuadrado de 7x7
    constexpr int COLUMNA_IZQ_J1 = 8;       // botones de 3x5
    constexpr int COLUMNA_DER_J1 = 12;
    constexpr int COLUMNA_IZQ_J2 = 17;
    constexpr int COLUMNA_DER_J2 = 21;
    constexpr int COLUMNA_PALANCA_J2 = 25;

    constexpr int FILA_PALANCA = 4;         // el cuadrado ocupa de la fila 4 a la 10
    constexpr int LADO_PALANCA = 7;
    constexpr int FILA_BOTON = 5;           // los botones ocupan de la fila 5 a la 9
    constexpr int FILA_BARRA = 15;          // barra para salir

    Timer reloj;
    EstadoPruebaBotones estado;
    int decimasApretada;                    // cuanto hace que se mantiene la palanca del jugador 1
    bool palancaSoltada;                    // la palanca con la que se eligio el juego ya se solto

    // Rectangulo vacio (solo el borde) o lleno
    void Rectangulo(int fila, int columna, int alto, int ancho, bool lleno)
    {
        for (int f = fila; f < fila + alto; f++)
            for (int c = columna; c < columna + ancho; c++)
            {
                bool borde = (f == fila || f == fila + alto - 1 || c == columna || c == columna + ancho - 1);
                if (lleno || borde)
                    PixelJuego(f, c);
            }
    }

    // Cuadrado de la palanca con un punto de 3x3 que va hacia donde se empuja.
    // Con el boton de la palanca apretado, el cuadrado se llena entero.
    void DibujarPalanca(int columna, Joystick &joystick, DigitalInputs &sw)
    {
        if (sw.get())
        {
            Rectangulo(FILA_PALANCA, columna, LADO_PALANCA, LADO_PALANCA, true);
            return;
        }

        Rectangulo(FILA_PALANCA, columna, LADO_PALANCA, LADO_PALANCA, false);

        // Centro del punto: en el medio del cuadrado, o corrido 1 lugar hacia la direccion
        int fila = FILA_PALANCA + LADO_PALANCA / 2;
        int col = columna + LADO_PALANCA / 2;
        switch (joystick.GetDireccion())
        {
            case Joystick::ARRIBA:      fila -= 1;  break;
            case Joystick::ABAJO:       fila += 1;  break;
            case Joystick::IZQUIERDA:   col -= 1;   break;
            case Joystick::DERECHA:     col += 1;   break;
            default:                                break;
        }
        Rectangulo(fila - 1, col - 1, 3, 3, true);
    }

    void DibujarBoton(int columna, DigitalInputs &boton)
    {
        Rectangulo(FILA_BOTON, columna, 5, 3, boton.get());
    }

    void Dibujar()
    {
        g_matriz.Limpiar();

        // Jugador 1: palanca a la izquierda y botones a la derecha (como el control)
        DibujarPalanca(COLUMNA_PALANCA_J1, g_joy1, g_swJoy1);
        DibujarBoton(COLUMNA_IZQ_J1, g_izqJoy1);
        DibujarBoton(COLUMNA_DER_J1, g_derJoy1);

        // Jugador 2: botones a la izquierda y palanca a la derecha
        DibujarBoton(COLUMNA_IZQ_J2, g_izqJoy2);
        DibujarBoton(COLUMNA_DER_J2, g_derJoy2);
        DibujarPalanca(COLUMNA_PALANCA_J2, g_joy2, g_swJoy2);

        // Barra para salir: se llena mientras se mantiene la palanca del jugador 1
        int largo = decimasApretada * MATRIZ_COLUMNAS / DECIMAS_PARA_SALIR;
        for (int c = 0; c < largo; c++)
            PixelJuego(FILA_BARRA, c);

        if (!MostrarMatriz())
            estado = PRUEBA_BOTONES_ERROR_MATRIZ;
    }

    // Cada decima se redibuja todo con lo que esta apretado en ese momento
    void Paso()
    {
        if (!g_swJoy1.get())
        {
            palancaSoltada = true;
            decimasApretada = 0;
        }
        else if (palancaSoltada)
        {
            decimasApretada++;
            if (decimasApretada >= DECIMAS_PARA_SALIR)
            {
                estado = PRUEBA_BOTONES_SALIR;
                return;
            }
        }

        Dibujar();
        if (estado == PRUEBA_BOTONES_EN_CURSO)
            reloj.TimerStart(1, Paso, Timer::DEC);
    }
}

void IniciarPruebaBotones(void)
{
    reloj.TimerStop();

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_ALTO))
    {
        g_matrizLista = false;
        estado = PRUEBA_BOTONES_ERROR_MATRIZ;
        return;
    }

    estado = PRUEBA_BOTONES_EN_CURSO;
    decimasApretada = 0;
    palancaSoltada = false;     // la palanca con la que se eligio el juego no cuenta para salir
    Dibujar();
    reloj.TimerStart(1, Paso, Timer::DEC);
}

EstadoPruebaBotones MaquinaPruebaBotones(void)
{
    if (estado == PRUEBA_BOTONES_EN_CURSO)
        reloj.TmrEvent();
    return estado;
}
