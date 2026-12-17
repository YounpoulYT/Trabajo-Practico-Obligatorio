#ifndef MAQUINA_PREMIO_H_
#define MAQUINA_PREMIO_H_

#include "tipos.h"

// EL PREMIO (servo de la tapa de los caramelos)
// El servo esta en el medio de la tapa circular. Cada vez que alguien gana:
//   1) gira 90 grados en sentido ANTIHORARIO  -> se abre una puertita
//   2) vuelve al medio
//   3) gira 90 grados en sentido HORARIO      -> se abre la otra puertita
//   4) vuelve al medio
// Se mueve de a poco para que la tapa no golpee. La velocidad, el tiempo que queda
// abierta y la secuencia se cambian con las constantes de maquinaPremio.cpp.

// Lleva el servo al medio. Llamar una sola vez al arrancar (lo hace InicializarMdeGeneral).
void InicializarPremio(void);

// Arranca la secuencia. Si ya esta andando no hace nada (no se acumulan premios).
void LanzarPremio(void);

// true mientras la secuencia no termino
bool PremioEnCurso(void);

// Donde esta el servo respecto del medio: positivo = antihorario, negativo = horario
int AnguloPremio(void);

// Avanza la secuencia. Llamar en cada vuelta del programa (lo hace MdeGeneral),
// asi el premio sigue aunque se cambie de pantalla o se empiece otro juego.
void MaquinaPremio(void);

#endif
