#ifndef MAQUINA_MURO_H_
#define MAQUINA_MURO_H_

#include "tipos.h"

// Rompe muro (tipo Breakout), de a uno: con la paleta de abajo hay que hacer
// rebotar la pelota para romper los ladrillos de arriba. Hay 3 vidas.
enum EstadoMuro
{
    MURO_EN_CURSO,
    MURO_PERDIDA,       // se quedo sin vidas
    MURO_GANADA,        // rompio todos los ladrillos
    MURO_ERROR_MATRIZ
};

// Llamar una vez al confirmar el juego.
void IniciarMuro();

// Llamar en cada vuelta de JUGANDO.
EstadoMuro MaquinaMuro();

// Ladrillos rotos.
uint16_t PuntajeMuro();

// Vidas que le quedan (para Qt).
uint8_t VidasMuro();

#endif
