#include "MdeGeneral.h"
#include "inicializarInfotronic.h"
#include "aplicacion.h"
#include "Viborita/maquinaViborita.h"
#include "Dibujos/maquinaDibujo.h"
#include "Pong/maquinaPong.h"
#include "C:\Users\User\Git-REPOS\Trabajo-Practico-Obligatorio\src\1-modulos\16-MAX7219\MAX7219.h"
enum estadosGeneral { ESPERANDO, SELECCIONANDO, JUGANDO, RESULTADO };
static estadosGeneral estado = ESPERANDO;
enum estadosJuegos { VIBORITA = 1, PONG, DIBUJAR_CARITAS, PINTAR };
static uint8_t juegoSeleccionado;
bool movimientoHabilitado;
bool confirmarHabilitado;
void comenzar(void);
void comenzarR(void);
static uint8_t recordVib = 0;
Timer esperaperder(Timer::SEG, comenzar);
Timer esperaRecord(Timer::SEG, comenzarR);
bool estadoPintar;

static void entrarAlSelector()
{
    movimientoHabilitado = false;
    confirmarHabilitado = false;
    MostrarSelector(juegoSeleccionado);
    estado = SELECCIONANDO;
}

void MdeGeneral(void)
{
    esperaperder.TmrEvent();
    esperaRecord.TmrEvent();

    switch (estado)
    {
        case ESPERANDO:
            PressToStart();
            if (g_swJoy1.get() || g_derJoy1.get() || g_izqJoy1.get())
            {
                juegoSeleccionado = VIBORITA;
                entrarAlSelector();
            }
            break;

        case SELECCIONANDO:
        {
            bool botonApretado = g_swJoy1.get() || g_derJoy1.get() || g_izqJoy1.get();
            if (!botonApretado)
                confirmarHabilitado = true;
            if (confirmarHabilitado && botonApretado)
            {
                confirmarHabilitado = false;
                if (juegoSeleccionado == VIBORITA)
                {
                    DetenerAnimacion();
                    IniciarViborita();
                    estado = JUGANDO;
                }
                if (juegoSeleccionado == PINTAR)
                {
                    DetenerAnimacion();
                    g_matriz.Limpiar();
                    estado = JUGANDO;
                }
                if (juegoSeleccionado == PONG)
                {
                    IniciarPong();
                    estado = JUGANDO;
                }
                break;
            }

            Joystick::direccion_t direccion = g_joy1.GetDireccion();
            if (direccion == Joystick::CENTRO)
                movimientoHabilitado = true;
            if (movimientoHabilitado && direccion == Joystick::DERECHA)
            {
                movimientoHabilitado = false;
                if (juegoSeleccionado < PINTAR)
                    MostrarSelector(++juegoSeleccionado);
            }
            else if (movimientoHabilitado && direccion == Joystick::IZQUIERDA)
            {
                movimientoHabilitado = false;
                if (juegoSeleccionado > VIBORITA)
                    MostrarSelector(--juegoSeleccionado);
            }
            break;
        }

        case JUGANDO:
            if (juegoSeleccionado == VIBORITA)
            {
                EstadoViborita resultado = MaquinaViborita();
                if (resultado == VIBORITA_PERDIDA)
                {
                    if (viboritaScore() > recordVib)
                    {
                        recordVib = viboritaScore();
                        NewRecord();
                        esperaRecord.TimerStart(3);
                    }
                    else
                    {
                        GameOver();
                        esperaperder.TimerStart(3);
                    }
                    estado = RESULTADO;
                }
                else if (resultado == VIBORITA_GANADA)
                {
                    YouWin();
                    esperaperder.TimerStart(2);
                    estado = RESULTADO;
                }
                else if (resultado == VIBORITA_ERROR_MATRIZ)
                    estado = RESULTADO;
            }
            if (juegoSeleccionado == PINTAR)
            {
                estadoPintar = iniciarDibujo();
                if (estadoPintar == false)
                    estado = ESPERANDO;
            }
            if (juegoSeleccionado == PONG)
            {
                EstadoPong resultado = MaquinaPong();
                if (resultado == PONG_GANO_1 || resultado == PONG_GANO_2)
                    entrarAlSelector();
            }
            break;

        case RESULTADO:
            break;
    }
}

void comenzar(void)
{
    DetenerAnimacion();
    estado = ESPERANDO;
}

void comenzarR(void)
{
    DetenerAnimacion();
    GameOver();
    esperaperder.TimerStart(3);
}
