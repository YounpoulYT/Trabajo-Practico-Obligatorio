#ifndef MAQUINA_CINCHADA_H_
#define MAQUINA_CINCHADA_H_

// Cinchada, de a dos: cada apretada tira de la soga hacia su lado.
// Gana el que lleva el nudo hasta su linea.
enum EstadoCinchada
{
    CINCHADA_CUENTA_REGRESIVA,
    CINCHADA_EN_CURSO,
    CINCHADA_GANO_1,
    CINCHADA_GANO_2,
    CINCHADA_ERROR_MATRIZ
};

// Llamar una vez al confirmar el juego.
void IniciarCinchada();

// Llamar en cada vuelta de JUGANDO.
EstadoCinchada MaquinaCinchada();

// Donde esta el nudo, de -12 (lado del jugador 1) a 12 (lado del jugador 2). Para Qt.
int PosicionCinchada();

#endif
