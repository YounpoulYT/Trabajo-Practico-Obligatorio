#ifndef MAQUINA_FLAPPY_H_
#define MAQUINA_FLAPPY_H_

#include "tipos.h"

// Flappy, de a uno: el pajaro se cae solo y sube cada vez que se aprieta un boton.
// Hay que pasar por los huecos de los tubos. Empieza con la primera apretada.
enum EstadoFlappy
{
    FLAPPY_ESPERANDO,   // el pajaro quieto hasta que se aprieta por primera vez
    FLAPPY_EN_CURSO,
    FLAPPY_PERDIDA,
    FLAPPY_ERROR_MATRIZ
};

// Llamar una vez al confirmar el juego.
void IniciarFlappy();

// Llamar en cada vuelta de JUGANDO.
EstadoFlappy MaquinaFlappy();

// Tubos pasados.
uint16_t PuntajeFlappy();

#endif
