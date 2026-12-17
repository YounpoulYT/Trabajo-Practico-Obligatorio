#include "MdeGeneral.h"
#include "inicializarInfotronic.h"
#include "aplicacion.h"
#include "Juegos/utilJuegos.h"
#include "Juegos/Viborita/maquinaViborita.h"
#include "Juegos/Dibujos/maquinaDibujo.h"
#include "Juegos/Pong/maquinaPong.h"
#include "Juegos/Caritas/maquinaCaritas.h"
#include "Juegos/Tron/maquinaTron.h"
#include "Juegos/Duelo/maquinaDuelo.h"
#include "Juegos/Cinchada/maquinaCinchada.h"
#include "Juegos/Tateti/maquinaTateti.h"
#include "Juegos/Muro/maquinaMuro.h"
#include "Juegos/Flappy/maquinaFlappy.h"
#include "Juegos/Dino/maquinaDino.h"
#include "Juegos/Simon/maquinaSimon.h"
#include "Juegos/PruebaServo/maquinaPruebaServo.h"
#include "Juegos/PruebaBotones/maquinaPruebaBotones.h"
#include "Premio/maquinaPremio.h"
#include "MAX7219.h"

enum estadosGeneral { ESPERANDO, SELECCIONANDO, JUGANDO, RESULTADO };
static estadosGeneral estado = ESPERANDO;
// La lista de juegos (enum juegos) esta en MdeGeneral.h
static uint8_t juegoSeleccionado;
static bool movimientoHabilitado;
static bool confirmarHabilitado;
static void comenzar(void);
static void comenzarR(void);
static uint16_t record[CANTIDAD_JUEGOS + 1];   // mejor puntaje de cada juego de a uno
static Timer esperaperder(Timer::SEG, comenzar);
static Timer esperaRecord(Timer::SEG, comenzarR);

// Cuanto dura la pantalla de resultado (perdiste / ganaste / record) antes de volver al menu.
// Apretando cualquier boton se vuelve antes.
static const uint32_t TIEMPO_RESULTADO = 10;   // segundos
static const uint32_t TIEMPO_CARTEL_RECORD = 3; // segundos que se ve NEW RECORD antes de GAME OVER
// Los primeros segundos del resultado no se acepta el boton (en las caritas
// los jugadores siguen apretando cuando termina y se saltearian el festejo)
static const uint8_t TIEMPO_MINIMO_RESULTADO = 2;  // segundos
static uint8_t segundosEnResultado = 0;

// ---------------------------------------------------------------------------
// COMUNICACION CON QT
// Cada medio segundo se manda a la PC una trama segun el estado (ver CONEXIONES.txt):
//   ESPERANDO      -> #M00$
//   SELECCIONANDO  -> #M01$ .. #M14$  (juego marcado)
//   cada juego     -> su propia trama (ver la tabla en CONEXIONES.txt)
// ---------------------------------------------------------------------------

// Estado de la partida que se le manda a Qt (primer digito de la trama de cada juego).
// Juegos de a uno: 1 gano, 2 perdio, 4 record. Juegos de a dos: 1 gano J1, 2 gano J2, 3 empate.
enum estadosQt
{
    QT_JUGANDO = 0,
    QT_GANO = 1, QT_PERDIO = 2, QT_ABANDONO = 3, QT_RECORD = 4,     // de a uno
    QT_GANO_J1 = 1, QT_GANO_J2 = 2, QT_EMPATE = 3,                  // de a dos
    QT_PREPARANDO = 5       // cuenta regresiva, "LISTOS" del duelo o esperando la primera apretada
};

// Cuantos puntos vale cada manzana (Qt muestra puntaje y manzanas por separado)
static const uint16_t PUNTOS_POR_MANZANA = 10;

static void EvPC(void);
static void EvSegundo(void);
static void EnviarTrazoQt(const Trazo &trazo);

static Timer t_PC(Timer::DEC, EvPC);             // envio a Qt, cada 5 decimas
static Timer t_Segundo(Timer::SEG, EvSegundo);   // reloj de la partida, cada 1 segundo

static uint16_t tiempoPartida = 0;               // segundos que lleva la partida actual
static uint8_t resultadoQt = QT_JUGANDO;         // como termino la ultima partida
static uint8_t estadoJuegoQt = QT_JUGANDO;       // mientras se juega: jugando o preparando

// Escala del juego 13: el cero mostrado corresponde al cierre mecanico.
// Cada orden dura cinco periodos de PWM. El CTIMER0 avisa al terminar.
namespace
{
    constexpr int AMPLITUD_PREMIO = 65;

    enum FasePremio { REPOSO, CERRAR, IDA, VUELTA };
    FasePremio fasePremio = REPOSO;
    int posicionPremio;
    bool premioSolicitado = false;

    void iniciarPremio()
    {
        if (premioSolicitado || g_servo.recorrido() < CIERRE_SERVO + AMPLITUD_PREMIO)
            return;

        premioSolicitado = true;
        fasePremio = posicionPremio == CIERRE_SERVO ? IDA : CERRAR;
    }

    void actualizarPremio()
    {
        if (fasePremio == REPOSO || g_servo.activo())
            return;

        const int destino = fasePremio == IDA ? CIERRE_SERVO + AMPLITUD_PREMIO : CIERRE_SERVO;
        FasePremio siguiente = REPOSO;
        if (fasePremio == CERRAR)
            siguiente = IDA;
        else if (fasePremio == IDA)
            siguiente = VUELTA;

        int paso = destino - posicionPremio;
        if (paso > PASO_SERVO_GRADOS)
            paso = PASO_SERVO_GRADOS;
        else if (paso < -PASO_SERVO_GRADOS)
            paso = -PASO_SERVO_GRADOS;

        const int nueva = posicionPremio + paso;
        // Misma inversion que en Mover() de la prueba manual.
        if (!g_servo.setPosicion(g_servo.recorrido() - nueva, INTERVALO_SERVO_MS))
        {
            fasePremio = REPOSO;
            return;
        }

        posicionPremio = nueva;
        if (posicionPremio == destino)
            fasePremio = siguiente;
    }
}

static void entrarAlSelector()
{
    movimientoHabilitado = false;
    confirmarHabilitado = false;
    MostrarSelector(juegoSeleccionado);
    estado = SELECCIONANDO;
}

// Pasa a la pantalla de resultado. El timer que la termina lo arranca quien la llama.
static void entrarAResultado()
{
    confirmarHabilitado = false;
    segundosEnResultado = 0;
    estado = RESULTADO;
}

// ---------------------------------------------------------------------------
// COMO EMPIEZA Y COMO TERMINA CADA JUEGO
// ---------------------------------------------------------------------------

static void iniciarJuego()
{
    premioSolicitado = false;
    tiempoPartida = 0;          // empieza una partida nueva: el reloj vuelve a 0
    resultadoQt = QT_JUGANDO;
    estadoJuegoQt = QT_JUGANDO;
    DetenerAnimacion();

    switch (juegoSeleccionado)
    {
        case VIBORITA:        IniciarViborita();   break;
        case PONG:            IniciarPong();       break;
        case DIBUJAR_CARITAS: IniciarCaritas();    break;
        case PINTAR:          IniciarDibujo();     break;
        case TRON:            IniciarTron();       break;
        case DUELO:           IniciarDuelo();      break;
        case CINCHADA:        IniciarCinchada();   break;
        case TATETI:          IniciarTateti();     break;
        case MURO:            IniciarMuro();       break;
        case FLAPPY:          IniciarFlappy();     break;
        case DINO:            IniciarDino();       break;
        case SIMON:           IniciarSimon();      break;
        case PRUEBA_SERVO:    IniciarPruebaServo(posicionPremio); break;
    }

    estado = JUGANDO;
}

// Perdio en un juego de a uno: si supero el record de ese juego muestra NEW RECORD,
// si no GAME OVER
static void terminarSolo(uint16_t puntaje)
{
    if (puntaje > record[juegoSeleccionado])
    {
        record[juegoSeleccionado] = puntaje;
        resultadoQt = QT_RECORD;
        NewRecord();
        esperaRecord.TimerStart(TIEMPO_CARTEL_RECORD);
    }
    else
    {
        resultadoQt = QT_PERDIO;
        GameOver();
        esperaperder.TimerStart(TIEMPO_RESULTADO);
    }
    entrarAResultado();
}

// Gano un juego de a uno (viborita llena, muro roto, simon completo)
static void terminarGanado(uint16_t puntaje)
{
    if (puntaje > record[juegoSeleccionado])
        record[juegoSeleccionado] = puntaje;

    resultadoQt = QT_GANO;
    iniciarPremio();
    YouWin();
    esperaperder.TimerStart(TIEMPO_RESULTADO);
    entrarAResultado();
}

// Termino un juego de a dos: ganador 1 o 2, o 0 si fue empate
static void terminarDeADos(uint8_t ganador)
{
    resultadoQt = (ganador == 0) ? QT_EMPATE : ganador;

    if (ganador == 1 || ganador == 2)
        iniciarPremio();

    if (ganador == 1)
        Player1Wins();
    else if (ganador == 2)
        Player2Wins();
    else
        Empate();

    esperaperder.TimerStart(TIEMPO_RESULTADO);
    entrarAResultado();
}

// Termino el dibujo: queda en la matriz durante la pantalla de resultado
// (mientras tanto Qt lo repite paso a paso)
static void terminarDibujo()
{
    resultadoQt = QT_GANO;      // en pintar, 1 = dibujo terminado
    esperaperder.TimerStart(TIEMPO_RESULTADO);
    entrarAResultado();
}

// Fallo la matriz: se muestra el resultado (sin animacion) y se vuelve al menu
static void terminarPorError()
{
    resultadoQt = QT_PERDIO;
    esperaperder.TimerStart(TIEMPO_RESULTADO);
    entrarAResultado();
}

void InicializarMdeGeneral(void)
{
    posicionPremio = CIERRE_SERVO;
    t_PC.TimerStart(5);         // 5 decimas
    t_Segundo.TimerStart(1);    // 1 segundo
}

void MdeGeneral(void)
{
    actualizarPremio();
    esperaperder.TmrEvent();
    esperaRecord.TmrEvent();
    t_PC.TmrEvent();
    t_Segundo.TmrEvent();
    MezclarAzar();      // los juegos con azar dependen de cuanto tarda la gente en apretar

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
                if (fasePremio != REPOSO)
                    break;
                iniciarJuego();
                break;
            }

            Joystick::direccion_t direccion = g_joy1.GetDireccion();
            if (direccion == Joystick::CENTRO)
                movimientoHabilitado = true;
            if (movimientoHabilitado && direccion == Joystick::DERECHA)
            {
                movimientoHabilitado = false;
                if (juegoSeleccionado < CANTIDAD_JUEGOS)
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
            switch (juegoSeleccionado)
            {
                case VIBORITA:
                {
                    EstadoViborita resultado = MaquinaViborita();
                    if (resultado == VIBORITA_PERDIDA)
                        terminarSolo(viboritaScore());
                    else if (resultado == VIBORITA_GANADA)
                        terminarGanado(viboritaScore());
                    else if (resultado == VIBORITA_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case PONG:
                {
                    EstadoPong resultado = MaquinaPong();
                    // Durante el festejo del pong, a Qt se le manda quien gano
                    // Se recibe PONG_FESTEJO durante muchos ciclos de la misma partida.
                    if (resultado == PONG_FESTEJO || resultado == PONG_GANO_1 || resultado == PONG_GANO_2)
                        iniciarPremio();
                    if (resultado == PONG_FESTEJO)
                        estadoJuegoQt = (PuntosPong(0) > PuntosPong(1)) ? QT_GANO_J1 : QT_GANO_J2;
                    // El pong muestra su propio festejo y vuelve directo al selector.
                    // PONG_GANO_1/2 llega una sola vez (al terminar el festejo): ahi se da el premio.
                    if (resultado == PONG_GANO_1 || resultado == PONG_GANO_2)
                    {
                        LanzarPremio();
                        entrarAlSelector();
                    }
                    else if (resultado == PONG_ERROR_MATRIZ)
                        entrarAlSelector();     // si falla la matriz tambien vuelve
                    break;
                }

                case DIBUJAR_CARITAS:
                {
                    EstadoCaritas resultado = MaquinaCaritas();
                    estadoJuegoQt = (resultado == CARITAS_CUENTA_REGRESIVA) ? QT_PREPARANDO : QT_JUGANDO;
                    if (resultado == CARITAS_GANO_1)
                        terminarDeADos(1);
                    else if (resultado == CARITAS_GANO_2)
                        terminarDeADos(2);
                    else if (resultado == CARITAS_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case PINTAR:
                {
                    EstadoDibujo resultado = MaquinaDibujo();

                    // Cada pixel pintado o borrado se le manda a Qt enseguida, en orden
                    Trazo trazo;
                    while (SacarTrazo(trazo))
                        EnviarTrazoQt(trazo);

                    if (resultado == DIBUJO_TERMINADO)
                        terminarDibujo();
                    else if (resultado == DIBUJO_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case TRON:
                {
                    EstadoTron resultado = MaquinaTron();
                    estadoJuegoQt = (resultado == TRON_CUENTA_REGRESIVA) ? QT_PREPARANDO : QT_JUGANDO;
                    if (resultado == TRON_GANO_1)
                        terminarDeADos(1);
                    else if (resultado == TRON_GANO_2)
                        terminarDeADos(2);
                    else if (resultado == TRON_EMPATE)
                        terminarDeADos(0);
                    else if (resultado == TRON_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case DUELO:
                {
                    EstadoDuelo resultado = MaquinaDuelo();
                    estadoJuegoQt = (resultado == DUELO_ESPERANDO) ? QT_PREPARANDO : QT_JUGANDO;
                    if (resultado == DUELO_GANO_1)
                        terminarDeADos(1);
                    else if (resultado == DUELO_GANO_2)
                        terminarDeADos(2);
                    else if (resultado == DUELO_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case CINCHADA:
                {
                    EstadoCinchada resultado = MaquinaCinchada();
                    estadoJuegoQt = (resultado == CINCHADA_CUENTA_REGRESIVA) ? QT_PREPARANDO : QT_JUGANDO;
                    if (resultado == CINCHADA_GANO_1)
                        terminarDeADos(1);
                    else if (resultado == CINCHADA_GANO_2)
                        terminarDeADos(2);
                    else if (resultado == CINCHADA_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case TATETI:
                {
                    EstadoTateti resultado = MaquinaTateti();
                    if (resultado == TATETI_GANO_1)
                        terminarDeADos(1);
                    else if (resultado == TATETI_GANO_2)
                        terminarDeADos(2);
                    else if (resultado == TATETI_EMPATE)
                        terminarDeADos(0);
                    else if (resultado == TATETI_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case MURO:
                {
                    EstadoMuro resultado = MaquinaMuro();
                    if (resultado == MURO_PERDIDA)
                        terminarSolo(PuntajeMuro());
                    else if (resultado == MURO_GANADA)
                        terminarGanado(PuntajeMuro());
                    else if (resultado == MURO_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case FLAPPY:
                {
                    EstadoFlappy resultado = MaquinaFlappy();
                    estadoJuegoQt = (resultado == FLAPPY_ESPERANDO) ? QT_PREPARANDO : QT_JUGANDO;
                    if (resultado == FLAPPY_PERDIDA)
                        terminarSolo(PuntajeFlappy());
                    else if (resultado == FLAPPY_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case DINO:
                {
                    EstadoDino resultado = MaquinaDino();
                    if (resultado == DINO_PERDIDA)
                        terminarSolo(PuntajeDino());
                    else if (resultado == DINO_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case SIMON:
                {
                    EstadoSimon resultado = MaquinaSimon();
                    if (resultado == SIMON_PERDIDA)
                        terminarSolo(PuntajeSimon());
                    else if (resultado == SIMON_GANADA)
                        terminarGanado(PuntajeSimon());
                    else if (resultado == SIMON_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case PRUEBA_SERVO:
                {
                    // Es solo una prueba: con la palanca se vuelve directo al selector
                    EstadoPruebaServo resultado = MaquinaPruebaServo();
                    // Si se dejo la prueba lejos del centro, volver en pasos al ganar.
                    posicionPremio = PosicionPruebaServo();
                    if (resultado == PRUEBA_SERVO_SALIR)
                        entrarAlSelector();
                    else if (resultado == PRUEBA_SERVO_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }

                case PRUEBA_BOTONES:
                {
                    // Tambien es una prueba: al mantener la palanca 1 se vuelve directo al selector
                    EstadoPruebaBotones resultado = MaquinaPruebaBotones();
                    if (resultado == PRUEBA_BOTONES_SALIR)
                        entrarAlSelector();
                    else if (resultado == PRUEBA_BOTONES_ERROR_MATRIZ)
                        terminarPorError();
                    break;
                }
            }
            break;

        case RESULTADO:
        {
            // Se sale esperando TIEMPO_RESULTADO (lo hace el timer) o apretando un boton.
            // Igual que en el selector: primero hay que soltar el boton, asi un boton que
            // ya estaba apretado al perder no saltea la pantalla sin querer.
            bool botonApretado = g_swJoy1.get() || g_derJoy1.get() || g_izqJoy1.get();
            if (!botonApretado && segundosEnResultado >= TIEMPO_MINIMO_RESULTADO)
                confirmarHabilitado = true;
            if (confirmarHabilitado && botonApretado)
            {
                esperaperder.TimerStop();
                esperaRecord.TimerStop();
                comenzar();
            }
            break;
        }
    }
}

// Termina la pantalla de resultado: vuelve al menu de juegos con el ultimo juego marcado
static void comenzar(void)
{
    DetenerAnimacion();
    entrarAlSelector();
}

// Despues del cartel de NEW RECORD se muestra GAME OVER el resto del tiempo
static void comenzarR(void)
{
    DetenerAnimacion();
    GameOver();
    esperaperder.TimerStart(TIEMPO_RESULTADO - TIEMPO_CARTEL_RECORD);
}

// ---------------------------------------------------------------------------
// COMUNICACION CON QT
// ---------------------------------------------------------------------------

// Arma y manda la trama del juego actual (ver la tabla en CONEXIONES.txt).
// "e" es el estado: jugando, preparando o como termino.
static void EnviarJuegoQt(uint8_t e)
{
    uint16_t t = tiempoPartida;
    uint16_t r = record[juegoSeleccionado];

    switch (juegoSeleccionado)
    {
        case VIBORITA:
        {
            uint16_t manzanas = viboritaScore();
            g_pc.EnviarSerpiente(e, manzanas * PUNTOS_POR_MANZANA, manzanas, t);
            break;
        }
        case PONG:      // #P e v a b ttt$   velocidad, puntos J1, puntos J2, tiempo
        {
            const uint16_t v[] = { e, (uint16_t)NivelPong(), (uint16_t)PuntosPong(0), (uint16_t)PuntosPong(1), t };
            const uint8_t  a[] = { 1, 1, 1, 1, 3 };
            g_pc.EnviarJuego('P', v, a, 5);
            break;
        }
        case DIBUJAR_CARITAS:   // #C e aaa bbb ttt$   porcentaje J1, porcentaje J2, tiempo
        {
            const uint16_t v[] = { e, PorcentajeCaritas(0), PorcentajeCaritas(1), t };
            const uint8_t  a[] = { 1, 3, 3, 3 };
            g_pc.EnviarJuego('C', v, a, 4);
            break;
        }
        case PINTAR:    // #D e ttt$   (e = 1: termino el dibujo). Los trazos van aparte: #L$
        {
            const uint16_t v[] = { e, t };
            const uint8_t  a[] = { 1, 3 };
            g_pc.EnviarJuego('D', v, a, 2);
            break;
        }
        case TRON:      // #T e ttt$
        {
            const uint16_t v[] = { e, t };
            const uint8_t  a[] = { 1, 3 };
            g_pc.EnviarJuego('T', v, a, 2);
            break;
        }
        case DUELO:     // #U e f$   f = 1 si alguien se adelanto
        {
            const uint16_t v[] = { e, (uint16_t)(SalidaEnFalsoDuelo() ? 1 : 0) };
            const uint8_t  a[] = { 1, 1 };
            g_pc.EnviarJuego('U', v, a, 2);
            break;
        }
        case CINCHADA:  // #G e pp ttt$   pp = posicion del nudo + 12 (00 a 24, 12 = medio)
        {
            const uint16_t v[] = { e, (uint16_t)(PosicionCinchada() + 12), t };
            const uint8_t  a[] = { 1, 2, 3 };
            g_pc.EnviarJuego('G', v, a, 3);
            break;
        }
        case TATETI:    // #X e j ccccccccc$   turno y las 9 casillas (0 vacia, 1 X, 2 O)
        {
            uint16_t v[11];
            uint8_t  a[11];
            v[0] = e;
            v[1] = TurnoTateti();
            for (int i = 0; i < 9; i++)
                v[2 + i] = CasillaTateti(i / 3, i % 3);
            for (int i = 0; i < 11; i++)
                a[i] = 1;
            g_pc.EnviarJuego('X', v, a, 11);
            break;
        }
        case MURO:      // #R e lll v rrr ttt$   ladrillos rotos, vidas, record, tiempo
        {
            const uint16_t v[] = { e, PuntajeMuro(), VidasMuro(), r, t };
            const uint8_t  a[] = { 1, 3, 1, 3, 3 };
            g_pc.EnviarJuego('R', v, a, 5);
            break;
        }
        case FLAPPY:    // #F e ppp rrr ttt$
        {
            const uint16_t v[] = { e, PuntajeFlappy(), r, t };
            const uint8_t  a[] = { 1, 3, 3, 3 };
            g_pc.EnviarJuego('F', v, a, 4);
            break;
        }
        case DINO:      // #N e ppp rrr ttt$
        {
            const uint16_t v[] = { e, PuntajeDino(), r, t };
            const uint8_t  a[] = { 1, 3, 3, 3 };
            g_pc.EnviarJuego('N', v, a, 4);
            break;
        }
        case SIMON:     // #I e f ppp rrr$   f = 1 si le toca repetir al jugador
        {
            const uint16_t v[] = { e, (uint16_t)(TurnoJugadorSimon() ? 1 : 0), PuntajeSimon(), r };
            const uint8_t  a[] = { 1, 1, 3, 3 };
            g_pc.EnviarJuego('I', v, a, 4);
            break;
        }
        case PRUEBA_SERVO:      // las pruebas no tienen pantalla propia:
        case PRUEBA_BOTONES:    // Qt sigue mostrando el menu con la prueba marcada
            g_pc.EnviarMenu(juegoSeleccionado);
            break;
    }
}

// Un trazo del dibujo: #L a ff cc$   a = 1 pinto / 0 borro, fila, columna
static void EnviarTrazoQt(const Trazo &trazo)
{
    const uint16_t v[] = { trazo.accion, trazo.fila, trazo.columna };
    const uint8_t  a[] = { 1, 2, 2 };
    g_pc.EnviarJuego('L', v, a, 3);
}

// Cada 5 decimas: le avisa a Qt en que estado esta la maquina general
static void EvPC(void)
{
    t_PC.TimerStart(5);     // se vuelve a llamar dentro de medio segundo

    switch (estado)
    {
        case ESPERANDO:
            g_pc.EnviarMenu(0);                     // pantalla de PRESS TO START
            break;

        case SELECCIONANDO:
            g_pc.EnviarMenu(juegoSeleccionado);     // juego marcado en el menu
            break;

        case JUGANDO:
            EnviarJuegoQt(estadoJuegoQt);           // jugando o preparando
            break;

        case RESULTADO:
            EnviarJuegoQt(resultadoQt);             // como termino
            break;
    }
}

// Cada 1 segundo: mientras se juega, suma un segundo al reloj de la partida
static void EvSegundo(void)
{
    t_Segundo.TimerStart(1);

    if (estado == JUGANDO && tiempoPartida < 999)
        tiempoPartida++;

    if (estado == RESULTADO && segundosEnResultado < 255)
        segundosEnResultado++;
}
