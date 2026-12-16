/*
 * maquinaDibujo.h
 *
 *  Created on: Dec 2, 2026
 *      Author: User
 */

#ifndef APLICACION_MAQUINADIBUJO_H_
#define APLICACION_MAQUINADIBUJO_H_
#include "tipos.h"

// Pintar, de a uno: con el joystick 1 se mueve un cursor que titila.
//   Boton izquierdo (mantenido): pinta
//   Boton derecho (mantenido):   borra
//   Palanca:                     termina el dibujo
enum EstadoDibujo
{
    DIBUJO_EN_CURSO,
    DIBUJO_TERMINADO,
    DIBUJO_ERROR_MATRIZ
};

// Cada pixel que se pinta o se borra es un "trazo". Se guardan en orden para
// mandarselos a Qt, que repite el dibujo paso a paso.
enum AccionTrazo { TRAZO_BORRAR = 0, TRAZO_PINTAR = 1 };

struct Trazo
{
    uint8_t accion;     // TRAZO_PINTAR o TRAZO_BORRAR
    uint8_t fila;
    uint8_t columna;
};

// Llamar una vez al confirmar el juego.
void IniciarDibujo();

// Llamar en cada vuelta de JUGANDO.
EstadoDibujo MaquinaDibujo();

// Saca el proximo trazo que todavia no se mando a Qt. Devuelve false si no hay.
bool SacarTrazo(Trazo &trazo);


#endif /* _APLICACION_MAQUINADIBUJO_H_ */
