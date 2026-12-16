#include "maquinaPong.h"
#include "inicializarInfotronic.h"
#include "aplicacion.h"

namespace {
constexpr int ancho = MATRIZ_COLUMNAS, alto = MATRIZ_FILAS;
constexpr int largoPaleta = 4, meta = 5;   // paleta de 4: ver el rebote en moverPelota()
Timer reloj;
EstadoPong estado = PONG_INACTIVO;
int paleta[2], puntos[2];
int x, y, dx, dy, espera, cuadro;
int paletaAnterior[2];
// paso() se ejecuta diez veces por segundo (Timer::DEC).
constexpr int pasosPorSegundo = 10;
constexpr int velocidadInicial = 8;
constexpr int velocidadMaxima = 15;
constexpr int toquesParaAcelerar = 5;
//static_assert(velocidadMaxima <= pasosPorSegundo, "Maximo una celda por cuadro");
int velocidadPelota, avanceAcumulado, toques;

void pixel(int fila, int columna)
{
    if (fila >= 0 && fila < alto && columna >= 0 && columna < ancho)
        g_matriz.SetPixel(fila, columna);
}

void sacar(int sentido)
{
    x = ancho / 2;
    y = alto / 2;
    dx = sentido;
    dy = (puntos[0] + puntos[1]) % 2 ? 1 : -1;
    espera = 7;
    velocidadPelota = velocidadInicial;
    toques = 0;
    avanceAcumulado = pasosPorSegundo - velocidadInicial;
}

void moverPaleta(int jugador, Joystick::direccion_t direccion)
{
    if (direccion == Joystick::ARRIBA && paleta[jugador] > 0)
        --paleta[jugador];
    if (direccion == Joystick::ABAJO && paleta[jugador] < alto - largoPaleta)
        ++paleta[jugador];
}

void moverPelota()
{
    if (y + dy < 0 || y + dy >= alto)
        dy = -dy;
    int siguienteX = x + dx;
    int siguienteY = y + dy;
    if (siguienteX < 0 || siguienteX >= ancho)
    {
        int ganador = siguienteX < 0 ? 1 : 0;
        if (++puntos[ganador] == meta)
        {
            estado = PONG_FESTEJO;
            cuadro = 0;
        }
        else
            sacar(dx);
        return;
    }
    if (siguienteX == 0 || siguienteX == ancho - 1)
    {
        int lado = siguienteX == 0 ? 0 : 1;
        int impacto = siguienteY - paleta[lado];
        // En diagonal, incluir la fila que se ve junto a la paleta.
        if (impacto < 0 || impacto >= largoPaleta)
        {
            siguienteY = y;
            impacto = y - paleta[lado];
            if (impacto < 0 || impacto >= largoPaleta)
                impacto = y - paletaAnterior[lado];
        }
        if (impacto < 0 || impacto >= largoPaleta)
        {
            x = siguienteX;
            y += dy; // Mostrar el paso por el borde antes de cobrar el punto.
            return;
        }
        ++toques;
        if (toques == toquesParaAcelerar)
        {
            toques = 0;
            if (velocidadPelota < velocidadMaxima)
                ++velocidadPelota;
        }
        dx = -dx;
        // Punta de arriba: sale hacia arriba. Punta de abajo: sale hacia abajo.
        // Las dos del centro rebotan como un espejo (conserva la direccion vertical),
        // asi la pelota nunca sale en linea recta.
        if (impacto == 0)
            dy = -1;
        else if (impacto == largoPaleta - 1)
            dy = 1;
        // Dibujar el contacto en el borde antes de salir rebotando.
    }
    x = siguienteX;
    y = siguienteY;
}

void cancha()
{
    for (int i = 0; i < largoPaleta; ++i)
    {
        pixel(paleta[0] + i, 0);
        pixel(paleta[1] + i, ancho - 1);
    }
    pixel(y, x);
    if (espera > 0)
        for (int lado = 0; lado < 2; ++lado)
            for (int i = 0; i < puntos[lado]; ++i)
                pixel(0, lado == 0 ? 3 + i : ancho - 4 - i);
}

// Letras de 3 x 5, filas de arriba hacia abajo.
struct Letra { char simbolo; unsigned char filas[5]; };
const Letra letras[] = {
    {'P',{6,5,6,4,4}}, {'L',{4,4,4,4,7}}, {'A',{2,5,7,5,5}},
    {'Y',{5,5,2,2,2}}, {'E',{7,4,6,4,7}}, {'R',{6,5,6,5,5}},
    {'1',{2,6,2,2,7}}, {'2',{6,1,2,4,7}}, {'W',{5,5,7,7,5}},
    {'I',{7,2,2,2,7}}, {'N',{5,7,7,5,5}}, {'S',{7,4,7,1,7}}
};

void texto(const char* frase, int columna)
{
    for (; *frase; ++frase, columna += 4)
        for (const auto& letra : letras)
            if (letra.simbolo == *frase)
                for (int f = 0; f < 5; ++f)
                    for (int c = 0; c < 3; ++c)
                        if (letra.filas[f] & (4 >> c))
                            pixel(1 + f, columna + c);
}

void fuego(int centro, int fase)
{
    if (fase < 3) { pixel(7 - fase * 2, centro); return; }
    int radio = fase - 2;
    if (radio > 3) return;
    for (int vertical = -1; vertical <= 1; ++vertical)
        for (int horizontal = -1; horizontal <= 1; ++horizontal)
            if (vertical || horizontal)
                pixel(3 + vertical * radio, centro + horizontal * radio);
}

void festejo()
{
    if (cuadro < 12)
        texto(puntos[0] == meta ? "PLAYER 1" : "PLAYER 2", (ancho - 31) / 2);
    else if (cuadro < 22)
        texto("WINS", (ancho - 15) / 2);
    else
    {
        int fase = cuadro - 22;
        fuego(5, fase % 8);
        fuego(16, (fase + 3) % 8);
        fuego(26, (fase + 5) % 8);
    }
}

void paso()
{
    g_matriz.Limpiar();
    if (estado == PONG_EN_CURSO)
    {
        paletaAnterior[0] = paleta[0];
        paletaAnterior[1] = paleta[1];
        moverPaleta(0, g_joy1.GetDireccion());
        moverPaleta(1, g_joy2.GetDireccion());
        if (espera > 0) --espera;
        else
        {
            avanceAcumulado += velocidadPelota;

            while (avanceAcumulado >= pasosPorSegundo)
            {
                avanceAcumulado -= pasosPorSegundo;
                moverPelota();

                // Si hubo un punto, termina el movimiento de este cuadro.
                if (espera > 0 || estado != PONG_EN_CURSO)
                    break;
            }
        }
    }
    if (estado == PONG_FESTEJO) festejo();
    else cancha();
    if (!g_matriz.Actualizar())
    {
        g_matrizLista = false;
        estado = PONG_ERROR_MATRIZ;
        return;
    }
    if (estado == PONG_FESTEJO && ++cuadro == 46)
    {
        estado = puntos[0] == meta ? PONG_GANO_1 : PONG_GANO_2;
        return;
    }
    reloj.TimerStart(1, paso, Timer::DEC);
}
}

void IniciarPong()
{
    reloj.TimerStop();
    DetenerAnimacion();
    if (!g_matrizLista || !g_matriz.SetIntensidad(5))
    {
        g_matrizLista = false;
        estado = PONG_ERROR_MATRIZ;
        return;
    }
    estado = PONG_EN_CURSO;
    puntos[0] = puntos[1] = 0;
    paleta[0] = paleta[1] = (alto - largoPaleta) / 2;
    sacar(1);
    paso();
}

EstadoPong MaquinaPong()
{
    if (estado == PONG_EN_CURSO || estado == PONG_FESTEJO)
        reloj.TmrEvent();
    return estado;
}

int PuntosPong(int jugador)
{
    if (jugador < 0 || jugador > 1)
        return 0;
    return puntos[jugador];
}

int NivelPong()
{
    return velocidadPelota - velocidadInicial + 1;
}
