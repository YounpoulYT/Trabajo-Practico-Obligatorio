#include "maquinaMuro.h"
#include "inicializarInfotronic.h"
#include "Juegos/utilJuegos.h"

namespace
{
    constexpr int FILAS_LADRILLOS = 4;      // filas de ladrillos
    constexpr int FILA_LADRILLOS = 2;       // fila de arriba de los ladrillos
    constexpr int ANCHO_LADRILLO = 2;       // pixeles por ladrillo (16 ladrillos por fila)
    constexpr int LADRILLOS_POR_FILA = MATRIZ_COLUMNAS / ANCHO_LADRILLO;
    constexpr int TOTAL_LADRILLOS = FILAS_LADRILLOS * LADRILLOS_POR_FILA;

    constexpr int FILA_PALETA = MATRIZ_FILAS - 1;
    constexpr int ANCHO_PALETA = 6;
    constexpr int VIDAS = 3;

    // Cada decima se mueve la paleta. La pelota se mueve cada 2 decimas al principio
    // y cada decima cuando ya se rompio la mitad del muro.
    constexpr int DECIMAS_POR_PASO = 1;

    Timer reloj;
    EstadoMuro estado;
    uint16_t ladrillos[FILAS_LADRILLOS];    // cada bit es un ladrillo (16 por fila)
    int paleta;                             // columna de la izquierda de la paleta
    int x, y, dx, dy;                       // pelota
    int vidas;
    uint16_t rotos;
    uint8_t pasos;
    uint8_t espera;                         // pasos de pausa despues de perder una vida

    bool HayLadrillo(int fila, int columna)
    {
        int f = fila - FILA_LADRILLOS;
        if (f < 0 || f >= FILAS_LADRILLOS)
            return false;
        return ladrillos[f] & (1U << (columna / ANCHO_LADRILLO));
    }

    void RomperLadrillo(int fila, int columna)
    {
        ladrillos[fila - FILA_LADRILLOS] &= ~(1U << (columna / ANCHO_LADRILLO));
        rotos++;
    }

    // La pelota arranca arriba de la paleta, yendo hacia arriba
    void Sacar()
    {
        x = paleta + ANCHO_PALETA / 2;
        y = FILA_PALETA - 1;
        dx = (rotos % 2) ? 1 : -1;
        dy = -1;
        espera = 10;
    }

    void Dibujar()
    {
        g_matriz.Limpiar();

        for (int f = 0; f < FILAS_LADRILLOS; f++)
            for (int c = 0; c < MATRIZ_COLUMNAS; c++)
                if (HayLadrillo(FILA_LADRILLOS + f, c))
                    PixelJuego(FILA_LADRILLOS + f, c);

        for (int i = 0; i < ANCHO_PALETA; i++)
            PixelJuego(FILA_PALETA, paleta + i);

        // Vidas que quedan: puntitos arriba a la izquierda
        for (int i = 0; i < vidas; i++)
            PixelJuego(0, i * 2);

        // Mientras espera para sacar, la pelota titila
        if (espera == 0 || (espera % 2) == 0)
            PixelJuego(y, x);

        if (!MostrarMatriz())
            estado = MURO_ERROR_MATRIZ;
    }

    void MoverPaleta()
    {
        Joystick::direccion_t direccion = g_joy1.GetDireccion();

        if (direccion == Joystick::IZQUIERDA && paleta > 0)
            paleta--;
        if (direccion == Joystick::DERECHA && paleta < MATRIZ_COLUMNAS - ANCHO_PALETA)
            paleta++;
    }

    void MoverPelota()
    {
        // Paredes de los costados y techo
        if (x + dx < 0 || x + dx >= MATRIZ_COLUMNAS)
            dx = -dx;
        if (y + dy < 0)
            dy = -dy;

        int siguienteX = x + dx;
        int siguienteY = y + dy;

        // Ladrillo: se rompe y la pelota rebota para el otro lado
        if (HayLadrillo(siguienteY, siguienteX))
        {
            RomperLadrillo(siguienteY, siguienteX);
            dy = -dy;
            return;
        }

        // Paleta: rebota. Si pega en la mitad izquierda sale a la izquierda y si no, a la derecha
        if (siguienteY == FILA_PALETA)
        {
            if (siguienteX >= paleta && siguienteX < paleta + ANCHO_PALETA)
            {
                dy = -1;
                dx = (siguienteX < paleta + ANCHO_PALETA / 2) ? -1 : 1;
                return;
            }
        }

        x = siguienteX;
        y = siguienteY;

        // Se fue por abajo: pierde una vida
        if (y >= MATRIZ_FILAS)
        {
            vidas--;
            if (vidas == 0)
                estado = MURO_PERDIDA;
            else
                Sacar();
        }
    }

    void Paso()
    {
        MoverPaleta();

        if (espera > 0)
        {
            espera--;
            x = paleta + ANCHO_PALETA / 2;      // la pelota acompana a la paleta antes del saque
        }
        else
        {
            pasos++;
            bool rapido = rotos >= TOTAL_LADRILLOS / 2;
            if (rapido || (pasos % 2) == 0)
                MoverPelota();
        }

        if (rotos == TOTAL_LADRILLOS)
            estado = MURO_GANADA;

        if (estado == MURO_EN_CURSO)
        {
            Dibujar();
            reloj.TimerStart(DECIMAS_POR_PASO, Paso, Timer::DEC);
        }
    }
}

void IniciarMuro()
{
    reloj.TimerStop();

    for (int f = 0; f < FILAS_LADRILLOS; f++)
        ladrillos[f] = 0xFFFF;      // los 16 ladrillos de la fila

    paleta = (MATRIZ_COLUMNAS - ANCHO_PALETA) / 2;
    vidas = VIDAS;
    rotos = 0;
    pasos = 0;
    Sacar();

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_MEDIO))
    {
        g_matrizLista = false;
        estado = MURO_ERROR_MATRIZ;
        return;
    }

    estado = MURO_EN_CURSO;
    Dibujar();
    reloj.TimerStart(DECIMAS_POR_PASO, Paso, Timer::DEC);
}

EstadoMuro MaquinaMuro()
{
    if (estado == MURO_EN_CURSO)
        reloj.TmrEvent();

    return estado;
}

uint16_t PuntajeMuro()
{
    return rotos;
}

uint8_t VidasMuro()
{
    return vidas;
}
