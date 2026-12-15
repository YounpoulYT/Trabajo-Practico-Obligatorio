#ifndef MAQUINA_CARITAS_H_
#define MAQUINA_CARITAS_H_

#include "tipos.h"

// Juego de a dos: cada jugador completa su carita apretando sus botones
// lo mas rapido posible. Gana el primero que la termina.
enum EstadoCaritas
{
    CARITAS_CUENTA_REGRESIVA,   // 3, 2, 1 antes de empezar
    CARITAS_EN_CURSO,
    CARITAS_GANO_1,
    CARITAS_GANO_2,
    CARITAS_ERROR_MATRIZ
};

// Llamar una vez al confirmar el juego.
void IniciarCaritas();

// Llamar en cada vuelta de JUGANDO.
EstadoCaritas MaquinaCaritas();

// Cuanto completo cada jugador, de 0 a 100 (para mandarlo a Qt mas adelante).
uint8_t PorcentajeCaritas(uint8_t jugador);

#endif
