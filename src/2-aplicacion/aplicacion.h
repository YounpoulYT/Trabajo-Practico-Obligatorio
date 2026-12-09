#ifndef APLICACION_H_
#define APLICACION_H_

#include "inicializarInfotronic.h"
#include "MdeGeneral.h"


void Sheduller(void);
void InicializarAplicacion(void);
void Aplicacion(void);


// Animaciones
void PressToStart(void);
void Player1Wins(void);
void Player2Wins(void);
void YouWin(void);
void YouLose(void);
void GameOver(void);
void NewRecord(void);

// Control de animaciones
void DetenerAnimacion(void);
bool AnimacionFinalizada(void);

// Selector de juegos
void MostrarSelector(uint8_t juego);
void SelectorJuego1(void);
void SelectorJuego2(void);
void SelectorJuego3(void);
void SelectorJuego4(void);

#endif
