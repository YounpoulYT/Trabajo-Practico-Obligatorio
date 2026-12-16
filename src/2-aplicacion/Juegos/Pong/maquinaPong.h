#ifndef MAQUINA_PONG_H_
#define MAQUINA_PONG_H_

enum EstadoPong { PONG_INACTIVO, PONG_EN_CURSO, PONG_FESTEJO,
                  PONG_GANO_1, PONG_GANO_2, PONG_ERROR_MATRIZ };

void IniciarPong();
EstadoPong MaquinaPong();

// Para mandar a Qt
int PuntosPong(int jugador);    // jugador 0 o 1
int NivelPong();                // velocidad de la pelota, de 1 a 8

#endif
