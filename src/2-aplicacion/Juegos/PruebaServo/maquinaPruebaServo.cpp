#include "maquinaPruebaServo.h"
#include "inicializarInfotronic.h"
#include "aplicacion.h"
#include "Juegos/utilJuegos.h"
#include "Premio/maquinaPremio.h"

namespace
{
    constexpr int MINIMO = 0;               // grados que se le pueden mandar al servo
    constexpr int MAXIMO = 180;
    constexpr int CERRADA = 90;             // compuerta cerrada (el medio)
    constexpr int PASO_JOYSTICK = 5;        // grados por decima con el joystick empujado
    constexpr int PASO_BOTON = 1;           // grados por cada apretada de boton
    constexpr uint16_t MS_POR_ORDEN = 100;  // tanda de pulsos de cada movimiento

    Timer reloj;
    EstadoPruebaServo estado;
    int grados;                 // lo que se le manda al servo (0 a 180)
    bool hayQueMandar;          // grados cambio y todavia no se le mando al servo
    bool saliendo;              // se apreto la palanca: vuelve a 90 y despues sale
    bool anteriorPalanca;
    bool anteriorDerecho;
    bool anteriorIzquierdo;

    // Suma (o resta) grados sin salirse de 0 a 180
    void Mover(int cuanto)
    {
        grados += cuanto;
        if (grados > MAXIMO) grados = MAXIMO;
        if (grados < MINIMO) grados = MINIMO;
        hayQueMandar = true;
    }

    // Arriba "SERVO", en el medio los grados y abajo una barra hasta donde esta
    void Dibujar()
    {
        g_matriz.Limpiar();
        EscribirCentrado("SERVO", 1);

        char numero[4];
        int i = 0;
        if (grados >= 100) numero[i++] = char('0' + grados / 100);
        if (grados >= 10)  numero[i++] = char('0' + (grados / 10) % 10);
        numero[i++] = char('0' + grados % 10);
        numero[i] = '\0';
        EscribirCentrado(numero, 8);

        int largo = grados * MATRIZ_COLUMNAS / (MAXIMO + 1) + 1;
        for (int c = 0; c < largo; c++)
            PixelJuego(15, c);

        if (!MostrarMatriz())
            estado = PRUEBA_SERVO_ERROR_MATRIZ;
    }

    // Cada decima: mueve con el joystick (o vuelve a 90 si esta saliendo) y redibuja
    void Paso()
    {
        if (saliendo)
        {
            // Vuelve a la compuerta cerrada de a PASO_JOYSTICK como mucho, para que no golpee
            int falta = CERRADA - grados;
            if (falta > PASO_JOYSTICK)  falta = PASO_JOYSTICK;
            if (falta < -PASO_JOYSTICK) falta = -PASO_JOYSTICK;
            if (falta != 0)
                Mover(falta);
        }
        else
        {
            Joystick::direccion_t direccion = g_joy1.GetDireccion();
            if (direccion == Joystick::DERECHA)
                Mover(PASO_JOYSTICK);
            else if (direccion == Joystick::IZQUIERDA)
                Mover(-PASO_JOYSTICK);
        }

        Dibujar();
        if (estado == PRUEBA_SERVO_EN_CURSO)
            reloj.TimerStart(1, Paso, Timer::DEC);
    }

    // El servo recibe una tanda de pulsos por orden. Si todavia esta mandando la
    // anterior, se prueba de nuevo en la proxima vuelta.
    void MandarAlServo()
    {
        if (hayQueMandar && !g_servo.activo())
        {
            if (g_servo.setPosicion(grados, MS_POR_ORDEN))
                hayQueMandar = false;
        }
    }
}

void IniciarPruebaServo(void)
{
    reloj.TimerStop();

    // Los botones con los que se eligio el juego no cuentan
    anteriorPalanca = true;
    anteriorDerecho = true;
    anteriorIzquierdo = true;

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_ALTO))
    {
        g_matrizLista = false;
        estado = PRUEBA_SERVO_ERROR_MATRIZ;
        return;
    }

    estado = PRUEBA_SERVO_EN_CURSO;
    grados = CERRADA;
    hayQueMandar = true;        // al entrar se le manda 90 (compuerta cerrada)
    saliendo = false;
    Dibujar();
    reloj.TimerStart(1, Paso, Timer::DEC);
}

EstadoPruebaServo MaquinaPruebaServo(void)
{
    if (estado != PRUEBA_SERVO_EN_CURSO)
        return estado;

    // Si estaba andando el premio de una partida ganada, se espera a que termine
    // (si no, los dos le mandarian ordenes al servo a la vez)
    if (PremioEnCurso())
        return estado;

    // Palanca: primero vuelve a 90 y recien cuando llego (y termino la ultima orden) sale.
    // Asi el premio, que siempre arranca desde el medio, encuentra la compuerta cerrada.
    if (SeApreto(g_swJoy1, anteriorPalanca))
        saliendo = true;

    if (saliendo && grados == CERRADA && !hayQueMandar && !g_servo.activo())
    {
        reloj.TimerStop();
        estado = PRUEBA_SERVO_SALIR;
        return estado;
    }

    // Ajuste fino con los botones (hay que llamar a las dos siempre, asi cada una
    // guarda como estaba su boton)
    bool derecho = SeApreto(g_derJoy1, anteriorDerecho);
    bool izquierdo = SeApreto(g_izqJoy1, anteriorIzquierdo);
    if (!saliendo && derecho)
        Mover(PASO_BOTON);
    if (!saliendo && izquierdo)
        Mover(-PASO_BOTON);

    // PRUEBA DEL PREMIO (pausada). Para volver a probar la secuencia completa sin ganar
    // un juego: comentar el ajuste fino de arriba y descomentar estas dos lineas.
    // if (derecho || izquierdo)
    //     LanzarPremio();

    reloj.TmrEvent();
    MandarAlServo();
    return estado;
}
