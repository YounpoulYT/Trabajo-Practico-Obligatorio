#include "maquinaTateti.h"
#include "inicializarInfotronic.h"
#include "Juegos/utilJuegos.h"

namespace
{
    enum Casilla { VACIA, CRUZ, CIRCULO };

    // Tablero de 3x3 casillas de 4x4 pixeles, separadas por lineas de 1 pixel (14x14 en total)
    constexpr int FILA_TABLERO = 1;
    constexpr int COLUMNA_TABLERO = 9;
    constexpr int LADO = 4;             // pixeles por casilla
    constexpr int DECIMAS_PARPADEO = 3; // el cursor titila
    constexpr int DECIMAS_FINAL = 15;   // cuanto se ve el tablero terminado

    // Dibujos de 4x4 de la X y la O (cada fila son 4 bits, el de la izquierda es el 8)
    const uint8_t dibujoCruz[LADO]    = { 0b1001, 0b0110, 0b0110, 0b1001 };
    const uint8_t dibujoCirculo[LADO] = { 0b0110, 0b1001, 0b1001, 0b0110 };

    Timer reloj;
    EstadoTateti estado;
    EstadoTateti resultado;             // se devuelve despues de mostrar el tablero final
    Casilla tablero[3][3];
    int turno;                          // 0 = jugador 1 (X), 1 = jugador 2 (O)
    int filaCursor, columnaCursor;
    bool cursorVisible;
    int jugadas;
    bool movimientoHabilitado[2];       // hay que volver al centro entre movimiento y movimiento
    bool anterior[2][3];                // por jugador: palanca, izquierdo, derecho

    void DibujarFigura(const uint8_t *figura, int fila, int columna)
    {
        for (int f = 0; f < LADO; f++)
            for (int c = 0; c < LADO; c++)
                if (figura[f] & (0b1000 >> c))
                    PixelJuego(fila + f, columna + c);
    }

    void Dibujar()
    {
        g_matriz.Limpiar();

        // Lineas del tablero (las dos verticales y las dos horizontales)
        for (int i = 0; i < 3 * LADO + 2; i++)
        {
            PixelJuego(FILA_TABLERO + LADO, COLUMNA_TABLERO + i);
            PixelJuego(FILA_TABLERO + 2 * LADO + 1, COLUMNA_TABLERO + i);
            PixelJuego(FILA_TABLERO + i, COLUMNA_TABLERO + LADO);
            PixelJuego(FILA_TABLERO + i, COLUMNA_TABLERO + 2 * LADO + 1);
        }

        for (int f = 0; f < 3; f++)
        {
            for (int c = 0; c < 3; c++)
            {
                int fila = FILA_TABLERO + f * (LADO + 1);
                int columna = COLUMNA_TABLERO + c * (LADO + 1);

                // El cursor titila: cuando se ve, la casilla se prende entera
                if (estado == TATETI_EN_CURSO && cursorVisible && f == filaCursor && c == columnaCursor)
                {
                    const uint8_t lleno[LADO] = { 0b1111, 0b1111, 0b1111, 0b1111 };
                    DibujarFigura(lleno, fila, columna);
                }
                else if (tablero[f][c] == CRUZ)
                    DibujarFigura(dibujoCruz, fila, columna);
                else if (tablero[f][c] == CIRCULO)
                    DibujarFigura(dibujoCirculo, fila, columna);
            }
        }

        // A quien le toca: una X chica a la izquierda o una O chica a la derecha
        if (estado == TATETI_EN_CURSO)
        {
            if (turno == 0)
                DibujarFigura(dibujoCruz, 6, 2);
            else
                DibujarFigura(dibujoCirculo, 6, MATRIZ_COLUMNAS - 6);
        }

        if (!MostrarMatriz())
            estado = TATETI_ERROR_MATRIZ;
    }

    void Parpadeo()
    {
        cursorVisible = !cursorVisible;
        Dibujar();
        if (estado == TATETI_EN_CURSO)
            reloj.TimerStart(DECIMAS_PARPADEO, Parpadeo, Timer::DEC);
    }

    void FinDelTablero()
    {
        estado = resultado;
    }

    bool HayTresEnLinea(Casilla ficha)
    {
        for (int i = 0; i < 3; i++)
        {
            if (tablero[i][0] == ficha && tablero[i][1] == ficha && tablero[i][2] == ficha)
                return true;    // fila
            if (tablero[0][i] == ficha && tablero[1][i] == ficha && tablero[2][i] == ficha)
                return true;    // columna
        }
        if (tablero[0][0] == ficha && tablero[1][1] == ficha && tablero[2][2] == ficha)
            return true;        // diagonal
        if (tablero[0][2] == ficha && tablero[1][1] == ficha && tablero[2][0] == ficha)
            return true;        // la otra diagonal
        return false;
    }

    // Mueve el cursor con el joystick del jugador que tiene el turno (un lugar por movimiento)
    void MoverCursor(int jugador, Joystick &joy)
    {
        Joystick::direccion_t direccion = joy.GetDireccion();

        if (direccion == Joystick::CENTRO)
        {
            movimientoHabilitado[jugador] = true;
            return;
        }
        if (jugador != turno || !movimientoHabilitado[jugador])
            return;

        movimientoHabilitado[jugador] = false;

        if (direccion == Joystick::ARRIBA && filaCursor > 0)
            filaCursor--;
        if (direccion == Joystick::ABAJO && filaCursor < 2)
            filaCursor++;
        if (direccion == Joystick::IZQUIERDA && columnaCursor > 0)
            columnaCursor--;
        if (direccion == Joystick::DERECHA && columnaCursor < 2)
            columnaCursor++;

        cursorVisible = true;   // al moverse se ve enseguida donde quedo
        Dibujar();
    }

    // Devuelve true si el jugador acaba de apretar cualquiera de sus tres botones
    bool Apreto(int jugador, DigitalInputs &sw, DigitalInputs &izq, DigitalInputs &der)
    {
        bool a = SeApreto(sw, anterior[jugador][0]);
        bool b = SeApreto(izq, anterior[jugador][1]);
        bool c = SeApreto(der, anterior[jugador][2]);
        return a || b || c;
    }

    void Marcar()
    {
        if (tablero[filaCursor][columnaCursor] != VACIA)
            return;             // casilla ocupada: no pasa nada

        Casilla ficha = (turno == 0) ? CRUZ : CIRCULO;
        tablero[filaCursor][columnaCursor] = ficha;
        jugadas++;

        if (HayTresEnLinea(ficha))
            resultado = (turno == 0) ? TATETI_GANO_1 : TATETI_GANO_2;
        else if (jugadas == 9)
            resultado = TATETI_EMPATE;
        else
        {
            turno = 1 - turno;
            Dibujar();
            return;
        }

        // Termino: se muestra el tablero sin cursor un momento y despues el resultado
        estado = TATETI_FINAL;
        Dibujar();
        reloj.TimerStart(DECIMAS_FINAL, FinDelTablero, Timer::DEC);
    }
}

void IniciarTateti()
{
    reloj.TimerStop();

    for (int f = 0; f < 3; f++)
        for (int c = 0; c < 3; c++)
            tablero[f][c] = VACIA;

    turno = 0;
    filaCursor = 1;
    columnaCursor = 1;
    cursorVisible = true;
    jugadas = 0;

    for (int j = 0; j < 2; j++)
    {
        movimientoHabilitado[j] = false;
        // Si alguien ya tiene un boton apretado (el que confirmo el juego),
        // no cuenta hasta que lo suelte y lo vuelva a apretar.
        for (int b = 0; b < 3; b++)
            anterior[j][b] = true;
    }

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_MEDIO))
    {
        g_matrizLista = false;
        estado = TATETI_ERROR_MATRIZ;
        return;
    }

    estado = TATETI_EN_CURSO;
    Dibujar();
    reloj.TimerStart(DECIMAS_PARPADEO, Parpadeo, Timer::DEC);
}

EstadoTateti MaquinaTateti()
{
    if (estado == TATETI_EN_CURSO)
    {
        MoverCursor(0, g_joy1);
        MoverCursor(1, g_joy2);

        // Se leen los botones de los dos (para tener bien el "anterior"),
        // pero solo marca el que tiene el turno
        bool apreto1 = Apreto(0, g_swJoy1, g_izqJoy1, g_derJoy1);
        bool apreto2 = Apreto(1, g_swJoy2, g_izqJoy2, g_derJoy2);

        if ((turno == 0 && apreto1) || (turno == 1 && apreto2))
            Marcar();

        reloj.TmrEvent();
    }
    else if (estado == TATETI_FINAL)
        reloj.TmrEvent();

    return estado;
}

int TurnoTateti()
{
    return turno + 1;
}

int CasillaTateti(int fila, int columna)
{
    if (fila < 0 || fila > 2 || columna < 0 || columna > 2)
        return 0;
    return tablero[fila][columna];      // VACIA = 0, CRUZ = 1, CIRCULO = 2
}
