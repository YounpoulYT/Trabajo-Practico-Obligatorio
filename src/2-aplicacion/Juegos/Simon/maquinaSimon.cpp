#include "maquinaSimon.h"
#include "inicializarInfotronic.h"
#include "Juegos/utilJuegos.h"

namespace
{
    // Partes de una ronda
    enum Fase
    {
        MOSTRANDO,          // la matriz muestra la secuencia
        REPITIENDO,         // el jugador la repite con el joystick
        ENTRE_RONDAS        // pausa corta antes de mostrar la secuencia mas larga
    };

    constexpr int LARGO_MAXIMO = 32;
    constexpr int DECIMAS_FLECHA = 5;       // cuanto se ve cada flecha
    constexpr int DECIMAS_APAGADO = 2;      // pausa entre flecha y flecha
    constexpr int DECIMAS_ENTRE_RONDAS = 8;

    Timer reloj;
    EstadoSimon estado;
    Fase fase;
    Joystick::direccion_t secuencia[LARGO_MAXIMO];
    int largo;                  // largo de la secuencia de esta ronda
    int indice;                 // flecha que se esta mostrando o que tiene que repetir
    bool movimientoHabilitado;  // hay que volver al centro entre flecha y flecha
    uint16_t puntos;

    Joystick::direccion_t FlechaAlAzar()
    {
        switch (Azar(4))
        {
            case 0:  return Joystick::ARRIBA;
            case 1:  return Joystick::ABAJO;
            case 2:  return Joystick::IZQUIERDA;
            default: return Joystick::DERECHA;
        }
    }

    void Mostrar()
    {
        if (!MostrarMatriz())
            estado = SIMON_ERROR_MATRIZ;
    }

    // Flechas grandes (triangulos) en cada borde de la matriz
    void DibujarFlecha(Joystick::direccion_t flecha)
    {
        g_matriz.Limpiar();

        for (int i = 0; i < 6; i++)
        {
            for (int j = -i; j <= i + 1; j++)
            {
                if (flecha == Joystick::ARRIBA)
                    PixelJuego(1 + i, 15 + j);
                if (flecha == Joystick::ABAJO)
                    PixelJuego(MATRIZ_FILAS - 2 - i, 15 + j);
                if (flecha == Joystick::IZQUIERDA)
                    PixelJuego(7 + j, 2 + i);
                if (flecha == Joystick::DERECHA)
                    PixelJuego(7 + j, MATRIZ_COLUMNAS - 3 - i);
            }
        }

        Mostrar();
    }

    // Turno del jugador: un cuadradito en el centro
    void DibujarEspera()
    {
        g_matriz.Limpiar();
        PixelJuego(7, 15);
        PixelJuego(7, 16);
        PixelJuego(8, 15);
        PixelJuego(8, 16);
        Mostrar();
    }

    void MostrarFlecha();

    void ApagarFlecha()
    {
        g_matriz.Limpiar();
        Mostrar();

        indice++;
        if (indice < largo)
            reloj.TimerStart(DECIMAS_APAGADO, MostrarFlecha, Timer::DEC);
        else
        {
            // Termino de mostrar: ahora repite el jugador
            fase = REPITIENDO;
            indice = 0;
            // Si el joystick esta en el centro, el primer movimiento cuenta enseguida.
            // Si lo estaban empujando mientras miraban la secuencia, primero hay que soltarlo.
            movimientoHabilitado = (g_joy1.GetDireccion() == Joystick::CENTRO);
            DibujarEspera();
        }
    }

    void MostrarFlecha()
    {
        DibujarFlecha(secuencia[indice]);
        reloj.TimerStart(DECIMAS_FLECHA, ApagarFlecha, Timer::DEC);
    }

    // Antes de mostrar la secuencia se apaga la matriz un momento: asi se nota que
    // empieza aunque la primera flecha sea igual a la ultima que movio el jugador
    void EmpezarRonda()
    {
        fase = MOSTRANDO;
        indice = 0;
        g_matriz.Limpiar();
        Mostrar();
        reloj.TimerStart(2 * DECIMAS_APAGADO, MostrarFlecha, Timer::DEC);
    }

    void LeerJugador()
    {
        Joystick::direccion_t direccion = g_joy1.GetDireccion();

        if (direccion == Joystick::CENTRO)
        {
            if (!movimientoHabilitado)
            {
                movimientoHabilitado = true;
                DibujarEspera();        // se suelta el joystick: se apaga la flecha
            }
            return;
        }
        if (!movimientoHabilitado)
            return;

        movimientoHabilitado = false;
        DibujarFlecha(direccion);       // se ve la flecha que eligio

        if (direccion != secuencia[indice])
        {
            estado = SIMON_PERDIDA;
            return;
        }

        indice++;
        if (indice == largo)
        {
            // Completo la ronda
            puntos = largo;
            if (largo == LARGO_MAXIMO)
            {
                estado = SIMON_GANADA;
                return;
            }
            secuencia[largo] = FlechaAlAzar();
            largo++;
            fase = ENTRE_RONDAS;
            reloj.TimerStart(DECIMAS_ENTRE_RONDAS, EmpezarRonda, Timer::DEC);
        }
    }
}

void IniciarSimon()
{
    reloj.TimerStop();

    largo = 1;
    puntos = 0;
    secuencia[0] = FlechaAlAzar();

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_MEDIO))
    {
        g_matrizLista = false;
        estado = SIMON_ERROR_MATRIZ;
        return;
    }

    estado = SIMON_EN_CURSO;
    fase = ENTRE_RONDAS;
    g_matriz.Limpiar();
    Mostrar();
    reloj.TimerStart(DECIMAS_ENTRE_RONDAS, EmpezarRonda, Timer::DEC);
}

EstadoSimon MaquinaSimon()
{
    if (estado == SIMON_EN_CURSO)
    {
        if (fase == REPITIENDO)
            LeerJugador();
        else
            reloj.TmrEvent();
    }

    return estado;
}

uint16_t PuntajeSimon()
{
    return puntos;
}

bool TurnoJugadorSimon()
{
    return fase == REPITIENDO;
}
