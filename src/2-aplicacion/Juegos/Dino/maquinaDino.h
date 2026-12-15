#ifndef MAQUINA_DINO_H_
#define MAQUINA_DINO_H_

#include "tipos.h"

// Dino (como el de Chrome sin internet), de a uno: los cactus vienen desde la
// derecha y hay que saltarlos con un boton o con el joystick para arriba.
enum EstadoDino
{
    DINO_EN_CURSO,
    DINO_PERDIDA,
    DINO_ERROR_MATRIZ
};

// Llamar una vez al confirmar el juego.
void IniciarDino();

// Llamar en cada vuelta de JUGANDO.
EstadoDino MaquinaDino();

// Cactus saltados.
uint16_t PuntajeDino();

#endif
