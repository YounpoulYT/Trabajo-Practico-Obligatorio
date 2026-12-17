#include "maquinaPruebaServo.h"
#include "inicializarInfotronic.h"
#include "aplicacion.h"
#include "Juegos/utilJuegos.h"

namespace
{
    uint16_t recorrido;
    Timer reloj;
    EstadoPruebaServo estado;
    uint16_t posicion;
    bool anteriorPalanca;
    bool inicioPendiente;
    bool palancaHabilitada;

    // Arriba "SERVO", en el medio la posicion y abajo una barra que crece hacia la derecha
    void Dibujar()
    {
        g_matriz.Limpiar();
        EscribirCentrado("SERVO", 1);

        char numero[6];
        const int relativo = int(posicion) - CIERRE_SERVO;
        const int n = relativo < 0 ? -relativo : relativo;
        int i = 0;
        if (relativo < 0) numero[i++] = '-';
        if (n >= 100) numero[i++] = char('0' + n / 100);
        if (n >= 10)  numero[i++] = char('0' + (n / 10) % 10);
        numero[i++] = char('0' + n % 10);
        numero[i] = '\0';
        EscribirCentrado(numero, 8);

        int largo = posicion * MATRIZ_COLUMNAS / (recorrido + 1) + 1;
        for (int c = 0; c < largo; c++)
            PixelJuego(15, c);

        if (!MostrarMatriz())
            estado = PRUEBA_SERVO_ERROR_MATRIZ;
    }

    void Mover(uint16_t destino, uint16_t duracionMs)
    {
        if (!g_servo.setPosicion(recorrido - destino, duracionMs))
        {
            reloj.TimerStop();
            g_matriz.Limpiar();
            EscribirCentrado("ERROR", 5);
            if (!MostrarMatriz())
                estado = PRUEBA_SERVO_ERROR_MATRIZ;
            return;
        }
        posicion = destino;
        Dibujar();
    }

    void Paso()
    {
        if (estado != PRUEBA_SERVO_EN_CURSO)
            return;

        reloj.TimerStart(1, Paso, Timer::DEC);
        if (g_servo.activo())
            return;

        if (inicioPendiente)
        {
            // Volver al cero original desde la ultima orden, sin buscar el centro.
            if (posicion > CIERRE_SERVO)
            {
                Mover(posicion - 1, INTERVALO_SERVO_MS);
                return;
            }
            inicioPendiente = false;
            Dibujar();
            return;
        }

        Joystick::direccion_t direccion = g_joy1.GetDireccion();
        if (direccion == Joystick::CENTRO)
            palancaHabilitada = true;

        if (!palancaHabilitada)
            return;

        if (direccion == Joystick::DERECHA && posicion < recorrido)
            Mover(posicion + PASO_SERVO_GRADOS > recorrido ? recorrido : posicion + PASO_SERVO_GRADOS, INTERVALO_SERVO_MS);
        else if (direccion == Joystick::IZQUIERDA && posicion > 0)
            Mover(posicion < PASO_SERVO_GRADOS ? 0 : posicion - PASO_SERVO_GRADOS, INTERVALO_SERVO_MS);
    }
}

void IniciarPruebaServo(uint16_t posicionActual)
{
    reloj.TimerStop();
    recorrido = g_servo.recorrido();
    posicion = posicionActual;
    anteriorPalanca = true;     // la palanca con la que se eligio el juego no cuenta

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_ALTO))
    {
        g_matrizLista = false;
        estado = PRUEBA_SERVO_ERROR_MATRIZ;
        return;
    }

    estado = PRUEBA_SERVO_EN_CURSO;
    palancaHabilitada = false;
    inicioPendiente = true;
    Paso();
}

EstadoPruebaServo MaquinaPruebaServo(void)
{
    if (estado != PRUEBA_SERVO_EN_CURSO)
        return estado;

    if (SeApreto(g_swJoy1, anteriorPalanca))
    {
        reloj.TimerStop();
        estado = PRUEBA_SERVO_SALIR;
        return estado;
    }

    reloj.TmrEvent();
    return estado;
}

int PosicionPruebaServo(void)
{
    return posicion;
}
