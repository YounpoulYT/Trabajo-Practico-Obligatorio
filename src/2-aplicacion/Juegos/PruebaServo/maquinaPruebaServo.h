#ifndef MAQUINA_PRUEBA_SERVO_H_
#define MAQUINA_PRUEBA_SERVO_H_
#include "tipos.h"

// Cada periodo de PWM dura 20 ms. Usar multiplos de 20.
constexpr int CIERRE_SERVO = 0;
constexpr int PASO_SERVO_GRADOS = 1;
constexpr int INTERVALO_SERVO_MS = 100;

// JUEGO 13: PRUEBA DEL SERVO (solo para probar el motor, no es un juego de verdad)
// - Derecha aumenta el angulo mostrado. El cierre se muestra como cero.
// - Izquierda reduce el angulo mostrado.
// - Palanca del joystick 1: sale y vuelve al selector.
// En la matriz se ve la posicion relativa al cierre y una barra.

enum EstadoPruebaServo
{
    PRUEBA_SERVO_EN_CURSO,
    PRUEBA_SERVO_SALIR,
    PRUEBA_SERVO_ERROR_MATRIZ
};

int PosicionPruebaServo(void);
void IniciarPruebaServo(uint16_t posicionActual = CIERRE_SERVO);
EstadoPruebaServo MaquinaPruebaServo(void);

#endif
