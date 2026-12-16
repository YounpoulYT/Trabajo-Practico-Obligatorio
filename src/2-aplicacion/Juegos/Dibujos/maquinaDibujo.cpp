#include "maquinaDibujo.h"
#include "inicializarInfotronic.h"
#include "Juegos/utilJuegos.h"

namespace
{
    constexpr int DECIMAS_POR_PASO = 1;
    constexpr int PASOS_POR_MOVIMIENTO = 2;     // con el joystick apretado, se mueve cada 2 pasos
    constexpr int PASOS_PARPADEO = 3;           // en un lugar vacio el cursor titila: 3 pasos prendido, 3 apagado
    constexpr int PASOS_PARPADEO_PINTADO = 6;   // sobre el dibujo se apaga solo 1 paso de cada 6
    constexpr int MAX_TRAZOS = 32;              // trazos esperando a ser mandados a Qt

    Timer reloj;
    EstadoDibujo estado;
    uint32_t lienzo[MATRIZ_FILAS];      // el dibujo: cada bit es una columna (32 columnas = 32 bits)
    int fila, columna;                  // donde esta el cursor
    Joystick::direccion_t direccionAnterior;
    int pasosSinMover;
    int pasos;
    bool anteriorPalanca, anteriorIzq, anteriorDer;

    // Cola de trazos para Qt (buffer circular, como el de la Uart)
    Trazo trazos[MAX_TRAZOS];
    int inTrazo, outTrazo;

    bool EstaPintado(int f, int c)
    {
        return lienzo[f] & (1UL << c);
    }

    void GuardarTrazo(uint8_t accion)
    {
        int siguiente = (inTrazo + 1) % MAX_TRAZOS;
        if (siguiente == outTrazo)
            return;                     // cola llena: se pierde (no deberia pasar)

        trazos[inTrazo].accion = accion;
        trazos[inTrazo].fila = fila;
        trazos[inTrazo].columna = columna;
        inTrazo = siguiente;
    }

    void Pintar()
    {
        if (!EstaPintado(fila, columna))
        {
            lienzo[fila] |= 1UL << columna;
            GuardarTrazo(TRAZO_PINTAR);
        }
    }

    void Borrar()
    {
        if (EstaPintado(fila, columna))
        {
            lienzo[fila] &= ~(1UL << columna);
            GuardarTrazo(TRAZO_BORRAR);
        }
    }

    // Como se ve el pixel del cursor. No hay nada especial en la matriz: cada vez que
    // se redibuja (cada 1 decima), el pixel del cursor se prende o se apaga segun "pasos".
    //  - En un lugar vacio: 3 pasos prendido y 3 apagado (titila).
    //  - Sobre el dibujo: casi siempre prendido, se apaga 1 paso de cada 6. Asi el dibujo
    //    se ve fijo pero igual se nota donde esta el cursor.
    bool PixelCursor()
    {
        if (EstaPintado(fila, columna))
            return (pasos % PASOS_PARPADEO_PINTADO) != 0;
        return (pasos / PASOS_PARPADEO) % 2 == 0;
    }

    void Dibujar(bool conCursor)
    {
        g_matriz.Limpiar();

        for (int f = 0; f < MATRIZ_FILAS; f++)
            for (int c = 0; c < MATRIZ_COLUMNAS; c++)
            {
                bool prendido = EstaPintado(f, c);
                if (conCursor && f == fila && c == columna)
                    prendido = PixelCursor();
                if (prendido)
                    g_matriz.SetPixel(f, c);
            }

        if (!MostrarMatriz())
            estado = DIBUJO_ERROR_MATRIZ;
    }

    void Mover(Joystick::direccion_t direccion)
    {
        if (direccion == Joystick::ARRIBA && fila > 0)
            fila--;
        if (direccion == Joystick::ABAJO && fila < MATRIZ_FILAS - 1)
            fila++;
        if (direccion == Joystick::IZQUIERDA && columna > 0)
            columna--;
        if (direccion == Joystick::DERECHA && columna < MATRIZ_COLUMNAS - 1)
            columna++;
    }

    // Despues de pintar, el cursor pasa al pixel de la derecha.
    // Si ya esta en el borde derecho, sube uno (y si esta en la esquina de arriba, se queda).
    void Avanzar()
    {
        if (columna < MATRIZ_COLUMNAS - 1)
            columna++;
        else if (fila > 0)
            fila--;
    }

    // Boton izquierdo: si el pixel del cursor esta vacio, lo pinta y corre el cursor uno.
    //                  Si ya estaba pintado, lo borra (y el cursor se queda ahi).
    // Boton derecho:   borra el pixel del cursor (el cursor no se mueve).
    void LeerBotones()
    {
        if (SeApreto(g_izqJoy1, anteriorIzq))
        {
            if (EstaPintado(fila, columna))
                Borrar();
            else
            {
                Pintar();
                Avanzar();
            }
            pasos = 0;          // el cursor arranca prendido (o titilando) en su lugar
            Dibujar(true);
        }
        if (SeApreto(g_derJoy1, anteriorDer))
        {
            Borrar();
            pasos = 0;
            Dibujar(true);
        }
    }

    // Si el joystick se deja empujado, el cursor sigue moviendose cada 2 pasos
    void Paso()
    {
        pasos++;

        if (g_joy1.GetDireccion() != Joystick::CENTRO)
        {
            pasosSinMover++;
            if (pasosSinMover >= PASOS_POR_MOVIMIENTO)
            {
                Mover(g_joy1.GetDireccion());
                pasosSinMover = 0;
            }
        }

        Dibujar(true);
        if (estado == DIBUJO_EN_CURSO)
            reloj.TimerStart(DECIMAS_POR_PASO, Paso, Timer::DEC);
    }

    // Apenas se empuja el joystick el cursor se mueve, sin esperar al proximo paso
    // (asi un toque corto tambien mueve)
    void LeerJoystick()
    {
        Joystick::direccion_t direccion = g_joy1.GetDireccion();

        if (direccion != Joystick::CENTRO && direccionAnterior == Joystick::CENTRO)
        {
            Mover(direccion);
            pasosSinMover = 0;
            Dibujar(true);
        }
        direccionAnterior = direccion;
    }
}

void IniciarDibujo()
{
    reloj.TimerStop();

    for (int f = 0; f < MATRIZ_FILAS; f++)
        lienzo[f] = 0;

    fila = MATRIZ_FILAS / 2;
    columna = MATRIZ_COLUMNAS / 2;
    direccionAnterior = Joystick::CENTRO;
    pasosSinMover = 0;
    pasos = 0;
    inTrazo = outTrazo = 0;
    anteriorPalanca = true;     // si la palanca sigue apretada desde el menu, no termina
    anteriorIzq = true;         // lo mismo con los botones
    anteriorDer = true;

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_MEDIO))
    {
        g_matrizLista = false;
        estado = DIBUJO_ERROR_MATRIZ;
        return;
    }

    estado = DIBUJO_EN_CURSO;
    Dibujar(true);
    reloj.TimerStart(DECIMAS_POR_PASO, Paso, Timer::DEC);
}

EstadoDibujo MaquinaDibujo()
{
    if (estado == DIBUJO_EN_CURSO)
    {
        if (SeApreto(g_swJoy1, anteriorPalanca))
        {
            // Termina: queda el dibujo en la matriz, sin el cursor
            estado = DIBUJO_TERMINADO;
            reloj.TimerStop();
            Dibujar(false);
        }
        else
        {
            LeerBotones();
            LeerJoystick();
            reloj.TmrEvent();
        }
    }

    return estado;
}

bool SacarTrazo(Trazo &trazo)
{
    if (outTrazo == inTrazo)
        return false;

    trazo = trazos[outTrazo];
    outTrazo = (outTrazo + 1) % MAX_TRAZOS;
    return true;
}
