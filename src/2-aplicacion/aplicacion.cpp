#include "aplicacion.h"

static Timer t_Animacion;
static Timer t_Calibracion;

static bool aplicacionLista = false;

static void EvCalibracion(void);

// SCHEDULLER

void Sheduller(void)
{
    for (uint8_t i = 0;
         i < PerifericoTemporizado::m_countPerifericosTemporizados;
         i++)
    {
        g_perifericosTemporizados[i]->HandlerDelPeriferico();
    }
}

// INICIALIZACION

void InicializarAplicacion(void)
{
    t_Calibracion.TimerStart(2, EvCalibracion, Timer::DEC);

    // Timers de la maquina general: envio de tramas a Qt y reloj de la partida
    InicializarMdeGeneral();


}
static void EvCalibracion(void)
{
    g_joy1.Calibrar();
    g_joy2.Calibrar();

    aplicacionLista = true;
}

bool AplicacionLista(void)
{
    return g_matrizLista;
}

// APLICACION PRINCIPAL

void Aplicacion(void)
{
    t_Calibracion.TmrEvent();
    t_Animacion.TmrEvent();

    MdeGeneral();
}

struct Letra
{
    char c;
    uint8_t filas[5];
};

static const Letra fuente[] =
{
    {'A', {2,5,7,5,5}},
    {'C', {7,4,4,4,7}},
    {'D', {6,5,5,5,6}},
    {'E', {7,4,6,4,7}},
    {'G', {7,4,5,5,7}},
    {'I', {7,2,2,2,7}},
    {'L', {4,4,4,4,7}},
    {'M', {5,7,7,5,5}},
    {'N', {5,7,7,7,5}},
    {'O', {7,5,5,5,7}},
    {'P', {6,5,6,4,4}},
    {'R', {6,5,6,5,5}},
    {'S', {7,4,7,1,7}},
    {'T', {7,2,2,2,2}},
    {'U', {5,5,5,5,7}},
    {'W', {5,5,7,7,5}},
    {'Y', {5,5,2,2,2}},
	{'V', {5, 5, 5, 5, 2}},

    {'B', {6,5,6,5,6}},
    {'F', {7,4,6,4,4}},
    {'H', {5,5,7,5,5}},
    {'J', {1,1,1,5,7}},
    {'K', {5,5,6,5,5}},
    {'Q', {7,5,5,7,1}},
    {'X', {5,5,2,5,5}},
    {'Z', {7,1,2,4,7}},

    {'0', {7,5,5,5,7}},
    {'1', {2,6,2,2,7}},
    {'2', {6,1,7,4,7}},
    {'3', {6,1,3,1,6}},
    {'4', {5,5,7,1,1}},
    {'5', {7,4,6,1,6}},
    {'6', {7,4,7,5,7}},
    {'7', {7,1,1,2,2}},
    {'8', {7,5,7,5,7}},
    {'9', {7,5,7,1,7}},

    {'<', {1,2,4,2,1}},
    {'>', {4,2,1,2,4}},
    {'!', {2,2,2,0,2}},
    {'-', {0,0,7,0,0}},

    {' ', {0,0,0,0,0}}
};
static void Pixel(int fila, int columna)
{
    if (fila >= 0 && fila < MATRIZ_FILAS &&
        columna >= 0 && columna < MATRIZ_COLUMNAS)
    {
        g_matriz.SetPixel(fila, columna);
    }
}

static void Texto(const char *texto, int fila, int columna,
                  int desde = 0, int hasta = 31)
{
    for (; *texto; texto++, columna += 4)
    {
        for (unsigned i = 0; i < sizeof(fuente)/sizeof(fuente[0]); i++)
        {
            if (fuente[i].c == *texto)
            {
                for (int f = 0; f < 5; f++)
                {
                    for (int c = 0; c < 3; c++)
                    {
                        if ((fuente[i].filas[f] & (4 >> c)) &&
                            columna+c >= desde &&
                            columna+c <= hasta)
                        {
                            Pixel(fila+f, columna+c);
                        }
                    }
                }
                break;
            }
        }
    }
}


static void Centrar(const char *texto, int fila,
                    int desde = 0, int hasta = 31)
{
    int largo = 0;

    for (const char *p = texto; *p; p++)
        largo++;

    int columna = (MATRIZ_COLUMNAS - (4*largo-1))/2;

    Texto(texto, fila, columna, desde, hasta);
}

void EscribirCentrado(const char *texto, int fila)
{
    Centrar(texto, fila);
}

static Timer_Callback dibujoActual = nullptr;

static uint8_t cuadro = 0;
static uint8_t cuadrosTotales = 0;  // como cuadro, pero no vuelve a 0 al repetir (tope 255)
static uint8_t brillo = 5;

static bool continua = false;
static bool finalizada = false;

static void EvAnimacion(void);

static bool DibujarCuadro(void)
{
    if (!AplicacionLista() || dibujoActual == nullptr)
        return false;

    g_matriz.Limpiar();

    brillo = 5;

    dibujoActual();

    if (!g_matriz.SetIntensidad(brillo) ||
        !g_matriz.Actualizar())
    {
        g_matrizLista = false;
        t_Animacion.TimerStop();
        finalizada = true;
        return false;
    }

    return true;
}

static void IniciarAnimacion(Timer_Callback dibujo,
                             bool repetir = false)
{
    if (!AplicacionLista() || dibujoActual == dibujo)
        return;

    t_Animacion.TimerStop();

    dibujoActual = dibujo;
    cuadro = 0;
    cuadrosTotales = 0;
    continua = repetir;
    finalizada = false;

    if (DibujarCuadro())
        t_Animacion.TimerStart(1, EvAnimacion, Timer::DEC);
}

static void EvAnimacion(void)
{
    cuadro++;
    if (cuadrosTotales < 255)
        cuadrosTotales++;

    if (continua)
        cuadro %= 16;
    else if (cuadro >= 40)
    {
        finalizada = true;
        return;
    }

    if (DibujarCuadro())
        t_Animacion.TimerStart(1, EvAnimacion, Timer::DEC);
}

void DetenerAnimacion(void)
{
    t_Animacion.TimerStop();

    dibujoActual = nullptr;
    cuadro = 0;
    finalizada = false;
}

bool AnimacionFinalizada(void)
{
    return finalizada;
}

static uint8_t Respirar(uint8_t paso)
{
    uint8_t fase = paso % 16;

    if (fase <= 8)
        return (BRILLO_ALTO - 8) + fase;

    return (BRILLO_ALTO - 8) + (16 - fase);
}

static void DibujarPressToStart(void)
{
    Centrar("PRESS", 1);
    Centrar("TO START", 10);

    brillo = Respirar(cuadro);
}

void PressToStart(void)
{
    IniciarAnimacion(DibujarPressToStart, true);
}

static void Fuego(int x, int y, uint8_t fase)
{
    switch (fase % 6)
    {
        case 0:
            Pixel(y+2, x);
            break;

        case 1:
            Pixel(y+1, x);
            Pixel(y+2, x);
            break;

        case 2:
            Pixel(y, x);
            Pixel(y-1, x);
            Pixel(y+1, x);
            Pixel(y, x-1);
            Pixel(y, x+1);
            break;

        case 3:
            Pixel(y-2, x);
            Pixel(y+2, x);
            Pixel(y, x-2);
            Pixel(y, x+2);

            Pixel(y-1, x-1);
            Pixel(y-1, x+1);
            Pixel(y+1, x-1);
            Pixel(y+1, x+1);
            break;

        case 4:
            Pixel(y-2, x-2);
            Pixel(y-2, x+2);
            Pixel(y+2, x-2);
            Pixel(y+2, x+2);

            Pixel(y, x-3);
            Pixel(y, x+3);
            break;

        case 5:
            break;
    }
}


static void Fuegos(uint8_t paso, int fila)
{
    Fuego(4, fila, paso/2);
    Fuego(15, fila, paso/2+2);
    Fuego(27, fila, paso/2+4);
}


static void DibujarPlayer1Wins(void)
{
    // Usa cuadrosTotales: el texto entra una sola vez y queda fijo aunque la animacion se repita
    int avance = 2 * (cuadrosTotales+1);

    if (avance > 32)
        avance = 32;

    Centrar("PLAYER 1", 0, 0, avance-1);
    Centrar("WINS", 6, 0, avance-1);

    Fuegos(cuadro, 13);

    brillo = 5;
}

void Player1Wins(void)
{
    // Se repite hasta que la maquina general la detenga (pantalla de resultado)
    IniciarAnimacion(DibujarPlayer1Wins, true);
}


static void DibujarPlayer2Wins(void)
{
    // Usa cuadrosTotales: el texto entra una sola vez y queda fijo aunque la animacion se repita
    int avance = 2 * (cuadrosTotales+1);

    if (avance > 32)
        avance = 32;

    Centrar("PLAYER 2", 0, 32-avance, 31);
    Centrar("WINS", 6, 32-avance, 31);

    Fuegos(cuadro, 13);

    brillo = 5;
}

void Player2Wins(void)
{
    // Se repite hasta que la maquina general la detenga (pantalla de resultado)
    IniciarAnimacion(DibujarPlayer2Wins, true);
}


static void DibujarYouWin(void)
{
    Centrar("YOU WIN", 1);

    Fuegos(cuadro, 12);

    brillo = Respirar(cuadro);
}

void YouWin(void)
{
    // Se repite hasta que la maquina general la detenga (la pantalla de resultado dura 10 s)
    IniciarAnimacion(DibujarYouWin, true);
}

static const uint8_t caraNeutra[7] =
{
    0b0011100,
    0b0100010,
    0b1010101,
    0b1000001,
    0b1011101,
    0b0100010,
    0b0011100
};

static const uint8_t caraTriste[7] =
{
    0b0011100,
    0b0100010,
    0b1010101,
    0b1000001,
    0b1001001,
    0b0110110,
    0b0011100
};

static const uint8_t caraFeliz[7] =
{
    0b0011100,
    0b0100010,
    0b1010101,
    0b1000001,
    0b1010101,
    0b0101010,
    0b0011100
};

static void Dibujo7(const uint8_t *dibujo,
                    int fila, int columna)
{
    for (int f = 0; f < 7; f++)
    {
        for (int c = 0; c < 7; c++)
        {
            if (dibujo[f] & (1U << (6-c)))
                Pixel(fila+f, columna+c);
        }
    }
}


static void DibujarYouLose(void)
{
    Centrar("YOU", 1);
    Centrar("LOSE", 10);

    if (cuadro < 8)
    {
        Dibujo7(caraNeutra, 5, 0);
        Dibujo7(caraNeutra, 5, 25);
    }
    else
    {
        Dibujo7(caraTriste, 5, 0);
        Dibujo7(caraTriste, 5, 25);
    }

    brillo = 5;
}

void YouLose(void)
{
    IniciarAnimacion(DibujarYouLose);
}
static void DibujarGameOver(void)
{
    Centrar("GAME", 1);
    Centrar("OVER", 9);

    // Arranca fuerte, baja al mínimo y vuelve a subir.
    static const uint8_t niveles[16] = {
        15, 15, 12, 8, 4, 2, 1, 0,
         0,  1,  2, 4, 8, 12, 15, 15
    };

    brillo = niveles[cuadro % 16];
}

void GameOver(void)
{
    // Se repite hasta que la maquina general la detenga (la pantalla de resultado dura 10 s)
    IniciarAnimacion(DibujarGameOver, true);
}


static void DibujarEmpate(void)
{
    Centrar("EMPATE", 5);

    brillo = Respirar(cuadro);
}

void Empate(void)
{
    // Se repite hasta que la maquina general la detenga (pantalla de resultado)
    IniciarAnimacion(DibujarEmpate, true);
}

static void DibujarNewRecord(void)
{
    Centrar("NEW", 1);
    Centrar("RECORD", 10);

    Dibujo7(caraFeliz, 0, 0);
    Dibujo7(caraFeliz, 0, 25);

    brillo = Respirar(cuadro);
}

void NewRecord(void)
{
    // Se repite hasta que la maquina general la detenga
    IniciarAnimacion(DibujarNewRecord, true);
}



// Selector: 4 cajitas por hoja (una por modulo de arriba). Con 14 juegos hay 4 hojas:
// 1-4, 5-8, 9-12 y 13-14 (las pruebas del servo y de los botones). Al pasar de una hoja
// a otra cambia sola.
#define JUEGOS_POR_HOJA     4

static uint8_t juegoQueRespira = 1;
static uint8_t pasoSelector = 0;

static void EvBrilloSelector(void)
{
    pasoSelector = (pasoSelector + 1) % 16;

    static const uint8_t niveles[16] = {
        0, 0, 1, 2, 4, 7, 10, 13,
        15, 15, 13, 10, 7, 4, 2, 1
    };

    // Respira solo el modulo de la cajita elegida (0 a 3 dentro de la hoja)
    if (!g_matriz.SetIntensidadModuloSuperior((juegoQueRespira - 1) % JUEGOS_POR_HOJA,
                                              niveles[pasoSelector]))
    {
        g_matrizLista = false;
        return;
    }

    t_Animacion.TimerStart(1, EvBrilloSelector, Timer::DEC);
}

void MostrarSelector(uint8_t juego)
{
    if (!AplicacionLista() || juego < 1 || juego > CANTIDAD_JUEGOS)
        return;

    DetenerAnimacion();
    juegoQueRespira = juego;
    pasoSelector = 0;

    g_matriz.Limpiar();

    uint8_t hoja = (juego - 1) / JUEGOS_POR_HOJA;

    for (uint8_t i = 0; i < JUEGOS_POR_HOJA; i++)
    {
        uint8_t numero = hoja * JUEGOS_POR_HOJA + i + 1;
        if (numero > CANTIDAD_JUEGOS)
            break;              // la ultima hoja puede tener menos de 4 cajitas

        int izquierda = 8 * i;
        int derecha = izquierda + 7;
        char cifra[] = {char('0' + numero % 10), '\0'};

        // Del 10 en adelante no entran dos cifras en la cajita: el "1" de adelante va finito
        if (numero < 10)
            Texto(cifra, 1, izquierda + 2);
        else
        {
            for (int f = 1; f <= 5; f++)
                Pixel(f, izquierda + 2);
            Texto(cifra, 1, izquierda + 4);
        }

        // Cada número tiene su propio marco de 8x8.
        for (int c = izquierda; c <= derecha; c++)
        {
            Pixel(0, c);
            Pixel(7, c);
        }

        for (int f = 1; f <= 6; f++)
        {
            Pixel(f, izquierda);
            Pixel(f, derecha);
        }
    }
    int columnaInicio = ((juego - 1) % JUEGOS_POR_HOJA) * 8 + 2;

    for (int c = columnaInicio; c < columnaInicio + 4; c++)
    {
        Pixel(8, c);
    }

    Centrar("GAME", 10);

    // Al mover la selección, el módulo anterior vuelve a brillo medio.
    if (!g_matriz.SetIntensidad(BRILLO_MEDIO) || !g_matriz.Actualizar())
    {
        g_matrizLista = false;
        return;
    }

    t_Animacion.TimerStart(1, EvBrilloSelector, Timer::DEC);
}

void SelectorJuego1(void)
{
	MostrarSelector(1);
}

void SelectorJuego2(void)
{
	MostrarSelector(2);
}

void SelectorJuego3(void)
{
	MostrarSelector(3);
}

void SelectorJuego4(void)
{
	MostrarSelector(4);
//cada periodo manda el menu hasta que se elija el juego o termine
}

