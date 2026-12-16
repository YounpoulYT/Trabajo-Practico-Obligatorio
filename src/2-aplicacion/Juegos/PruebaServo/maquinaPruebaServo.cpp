#include "maquinaPruebaServo.h"
#include "inicializarInfotronic.h"
#include "aplicacion.h"
#include "Juegos/utilJuegos.h"

namespace
{
    constexpr uint16_t POSICION_MAXIMA = 180;   // grados de recorrido del servo
    constexpr uint16_t POSICION_INICIAL = 90;   // arranca en el medio
    constexpr uint16_t PASO = 5;                // grados que gira por cada decima con el joystick empujado
    constexpr uint16_t DURACION_MS = 100;       // tanda de pulsos que se manda en cada movimiento

    // Con la mayoria de los servos, mas grados (pulso mas largo) es girar en sentido ANTIHORARIO.
    // Por eso al ir a la derecha se le mandan menos grados. Si en el de ustedes gira al reves,
    // cambiar esto a true.
    constexpr bool SENTIDO_INVERTIDO = false;

    Timer reloj;
    EstadoPruebaServo estado;
    uint16_t posicion;          // 0 = todo a la izquierda, 180 = todo a la derecha
    bool hayQueMandar;          // la posicion cambio y todavia no se le mando al servo
    bool anteriorPalanca;

    // Grados que se le mandan al servo segun la posicion del joystick
    uint16_t GradosServo()
    {
        return SENTIDO_INVERTIDO ? posicion : POSICION_MAXIMA - posicion;
    }

    // Arriba "SERVO", en el medio la posicion y abajo una barra que crece hacia la derecha
    void Dibujar()
    {
        g_matriz.Limpiar();
        EscribirCentrado("SERVO", 1);

        char numero[4];
        uint16_t n = posicion;
        int i = 0;
        if (n >= 100) numero[i++] = char('0' + n / 100);
        if (n >= 10)  numero[i++] = char('0' + (n / 10) % 10);
        numero[i++] = char('0' + n % 10);
        numero[i] = '\0';
        EscribirCentrado(numero, 8);

        int largo = posicion * MATRIZ_COLUMNAS / (POSICION_MAXIMA + 1) + 1;
        for (int c = 0; c < largo; c++)
            PixelJuego(15, c);

        if (!MostrarMatriz())
            estado = PRUEBA_SERVO_ERROR_MATRIZ;
    }

    // Cada decima: si el joystick esta empujado a un costado, mueve la posicion
    void Paso()
    {
        Joystick::direccion_t direccion = g_joy1.GetDireccion();

        if (direccion == Joystick::DERECHA && posicion < POSICION_MAXIMA)
        {
            posicion = (posicion + PASO > POSICION_MAXIMA) ? POSICION_MAXIMA : posicion + PASO;
            hayQueMandar = true;
            Dibujar();
        }
        else if (direccion == Joystick::IZQUIERDA && posicion > 0)
        {
            posicion = (posicion < PASO) ? 0 : posicion - PASO;
            hayQueMandar = true;
            Dibujar();
        }

        if (estado == PRUEBA_SERVO_EN_CURSO)
            reloj.TimerStart(1, Paso, Timer::DEC);
    }

    // El servo recibe una tanda de pulsos por movimiento. Si todavia esta mandando la
    // anterior, setPosicion devuelve false y se prueba de nuevo en la proxima vuelta.
    void MandarAlServo()
    {
        if (hayQueMandar && !g_servo.activo())
        {
            if (g_servo.setPosicion(GradosServo(), DURACION_MS))
                hayQueMandar = false;
        }
    }
}

void IniciarPruebaServo(void)
{
    reloj.TimerStop();
    anteriorPalanca = true;     // la palanca con la que se eligio el juego no cuenta

    if (!g_matrizLista || !g_matriz.SetIntensidad(BRILLO_ALTO))
    {
        g_matrizLista = false;
        estado = PRUEBA_SERVO_ERROR_MATRIZ;
        return;
    }

    estado = PRUEBA_SERVO_EN_CURSO;
    posicion = POSICION_INICIAL;
    hayQueMandar = true;        // al entrar, el servo va al medio
    Dibujar();
    reloj.TimerStart(1, Paso, Timer::DEC);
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
    MandarAlServo();
    return estado;
}
