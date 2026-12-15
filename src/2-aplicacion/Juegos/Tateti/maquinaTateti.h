#ifndef MAQUINA_TATETI_H_
#define MAQUINA_TATETI_H_

// Ta-te-ti, de a dos. Juega por turnos: cada uno mueve el cursor con SU joystick
// y marca con cualquiera de sus botones. Jugador 1 = X, jugador 2 = O.
enum EstadoTateti
{
    TATETI_EN_CURSO,
    TATETI_FINAL,       // se muestra el tablero terminado un momento
    TATETI_GANO_1,
    TATETI_GANO_2,
    TATETI_EMPATE,
    TATETI_ERROR_MATRIZ
};

// Llamar una vez al confirmar el juego.
void IniciarTateti();

// Llamar en cada vuelta de JUGANDO.
EstadoTateti MaquinaTateti();

// Para Qt
int TurnoTateti();                          // 1 o 2: a quien le toca
int CasillaTateti(int fila, int columna);   // 0 vacia, 1 X (jugador 1), 2 O (jugador 2)

#endif
