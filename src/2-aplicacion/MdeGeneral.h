/*
 * MdeGeneral.h
 *
 *  Created on: Nov 28, 2026
 *      Author: User
 */

#ifndef MDEGENERAL_H_
#define MDEGENERAL_H_

#include "tipos.h"

// Juegos del menu, en el orden en que aparecen en el selector.
// Para agregar uno: sumarlo al final, cambiar CANTIDAD_JUEGOS y ponerle nombre en
// el selector (aplicacion.cpp) y en Qt.
enum juegos
{
    VIBORITA = 1,
    PONG,
    DIBUJAR_CARITAS,
    PINTAR,
    TRON,
    DUELO,
    CINCHADA,
    TATETI,
    MURO,
    FLAPPY,
    DINO,
    SIMON,
    PRUEBA_SERVO,       // 13: solo para probar el servo con el joystick 1
    PRUEBA_BOTONES      // 14: solo para probar los dos joysticks y sus botones
};

constexpr uint8_t CANTIDAD_JUEGOS = PRUEBA_BOTONES;

// Arranca los timers de la maquina general (envio a Qt y reloj de la partida).
// Llamar una sola vez, desde InicializarAplicacion.
void InicializarMdeGeneral(void);

void MdeGeneral(void);


#endif /* MDEGENERAL_H_ */
