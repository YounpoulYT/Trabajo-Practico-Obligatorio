#ifndef UTIL_JUEGOS_H_
#define UTIL_JUEGOS_H_

// Funciones que usan varios juegos de la carpeta Juegos.

#include "tipos.h"
#include "inicializarInfotronic.h"

// Prende un pixel solo si esta dentro de la matriz (asi un juego no tiene que chequearlo)
void PixelJuego(int fila, int columna);

// Manda la imagen a la matriz. Devuelve false si fallo (y marca la matriz como no lista).
bool MostrarMatriz(void);

// Devuelve true si el boton se acaba de apretar (antes estaba suelto).
// "anterior" guarda como estaba el boton en la vuelta anterior.
bool SeApreto(DigitalInputs &boton, bool &anterior);

// Numero "al azar" entre 0 y maximo - 1.
// Para que no salga siempre igual, MdeGeneral llama a MezclarAzar() en cada vuelta:
// asi el resultado depende de cuanto tardan los jugadores en elegir y apretar.
uint16_t Azar(uint16_t maximo);
void MezclarAzar(void);

// Cuenta regresiva 3, 2, 1 en el centro de la matriz.
// IniciarCuentaRegresiva() dibuja el 3; CuentaRegresivaTerminada() se llama en cada
// vuelta y devuelve true cuando ya paso el 1.
void IniciarCuentaRegresiva(void);
bool CuentaRegresivaTerminada(void);

#endif
