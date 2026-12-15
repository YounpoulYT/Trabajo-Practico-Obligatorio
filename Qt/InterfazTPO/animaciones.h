#ifndef ANIMACIONES_H
#define ANIMACIONES_H

#include "pantallaled.h"

// Animaciones de las mini pantallas. Cada funcion dibuja UN cuadro en una PantallaLed.
// "cuadro" es un contador que MainWindow sube cada 80 ms: con el mismo cuadro se dibuja
// siempre lo mismo, y al subir el cuadro se mueve.
// Los juegos de puntos no tienen mini pantalla (distrae del arcade); algunos tienen
// una animacion flotante de decoracion encima del fondo.

// Matrices de 8 x 32
void AnimarInicio( PantallaLed *led , int cuadro );
void AnimarCaritas( PantallaLed *led , int cuadro , int porcentaje1 , int porcentaje2 );
void AnimarCinchada( PantallaLed *led , int cuadro , int posicion );        // posicion de -12 a 12
void AnimarFuegos( PantallaLed *led , int cuadro );                          // festejo del resultado
void AnimarTriste( PantallaLed *led , int cuadro );                          // cuando se pierde

// Animaciones "flotantes" (sin marco) que pasan por encima del fondo de algunos juegos de puntos
void AnimarViboritaFlotante( PantallaLed *led , int cuadro );                // 14 x 48
void AnimarDemoledor( PantallaLed *led , int cuadro );                       // 16 x 48: tira una piedra al muro
void AnimarMotos( PantallaLed *led , int cuadro );                           // 16 x 48: las dos motos del tron

// Resultado del tron (16 x 32): el que perdio choca y explota. ganador: 1, 2 o 0 si fue empate
void AnimarTronResultado( PantallaLed *led , int cuadro , int ganador );

// Matriz de 16 x 32: lo mismo que se ve en el arcade
enum FaseDuelo { DUELO_ESPERANDO , DUELO_YA , DUELO_DISPARO };
void AnimarDuelo( PantallaLed *led , int cuadro , FaseDuelo fase , int ganador );   // ganador: 1 o 2

#endif // ANIMACIONES_H
