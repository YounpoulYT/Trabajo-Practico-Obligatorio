#ifndef MAQUINA_PRUEBA_SERVO_H_
#define MAQUINA_PRUEBA_SERVO_H_

// JUEGO 13: PRUEBA MANUAL DEL SERVO (para ver hasta donde llega la compuerta)
// - Arranca en 90 grados = compuerta cerrada.
// - Joystick 1 a la derecha / izquierda: sube / baja de a 5 grados (rapido).
// - Boton derecho / izquierdo del joystick 1: sube / baja de a 1 grado (ajuste fino).
// - Va de 0 a 180. En la matriz se ve el numero que se le manda al servo.
// - Palanca del joystick 1: el servo vuelve solo a 90 (de a poco) y recien ahi sale.
// Con los numeros donde la compuerta hace tope se ajustan GIRO_ANTIHORARIO y
// GIRO_HORARIO en Premio/maquinaPremio.cpp.
// (La prueba de la secuencia completa del premio quedo comentada en el .cpp.)

enum EstadoPruebaServo
{
    PRUEBA_SERVO_EN_CURSO,
    PRUEBA_SERVO_SALIR,
    PRUEBA_SERVO_ERROR_MATRIZ
};

void IniciarPruebaServo(void);
EstadoPruebaServo MaquinaPruebaServo(void);

#endif
