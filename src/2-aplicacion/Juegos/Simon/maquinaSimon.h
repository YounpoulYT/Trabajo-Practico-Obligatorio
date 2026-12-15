#ifndef MAQUINA_SIMON_H_
#define MAQUINA_SIMON_H_

#include "tipos.h"

// Simon dice, de a uno: la matriz muestra una secuencia de flechas (arriba, abajo,
// izquierda, derecha) y hay que repetirla con el joystick. Cada vez que se acierta,
// la secuencia suma una flecha mas.
enum EstadoSimon
{
    SIMON_EN_CURSO,
    SIMON_PERDIDA,
    SIMON_GANADA,       // completo la secuencia mas larga
    SIMON_ERROR_MATRIZ
};

// Llamar una vez al confirmar el juego.
void IniciarSimon();

// Llamar en cada vuelta de JUGANDO.
EstadoSimon MaquinaSimon();

// Secuencias completadas.
uint16_t PuntajeSimon();

// true cuando le toca repetir al jugador, false mientras se muestra la secuencia (para Qt).
bool TurnoJugadorSimon();

#endif
