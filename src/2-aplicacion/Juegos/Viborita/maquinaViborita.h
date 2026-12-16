#ifndef MAQUINA_VIBORITA_H_
#define MAQUINA_VIBORITA_H_

#include "tipos.h"

enum EstadoViborita
{
    VIBORITA_EN_CURSO,
    VIBORITA_PERDIDA,
    VIBORITA_GANADA,
    VIBORITA_ERROR_MATRIZ
};



// Llamar una vez al confirmar el juego.
void IniciarViborita();

// Llamar en cada vuelta de JUGANDO.
EstadoViborita MaquinaViborita();
uint8_t viboritaScore(void);

// Conserva el puntaje final hasta el comienzo de otra partida.
uint16_t PuntajeViborita();

#endif
