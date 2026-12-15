#ifndef MAQUINA_PRUEBA_SERVO_H_
#define MAQUINA_PRUEBA_SERVO_H_

// JUEGO 13: PRUEBA DEL SERVO (solo para probar el motor, no es un juego de verdad)
// - Joystick 1 a la derecha: el servo gira en sentido horario.
// - Joystick 1 a la izquierda: gira en sentido antihorario.
// - Palanca del joystick 1: sale y vuelve al selector.
// En la matriz se ve la posicion (0 a 180) y una barra.

enum EstadoPruebaServo
{
    PRUEBA_SERVO_EN_CURSO,
    PRUEBA_SERVO_SALIR,
    PRUEBA_SERVO_ERROR_MATRIZ
};

void IniciarPruebaServo(void);
EstadoPruebaServo MaquinaPruebaServo(void);

#endif
