#ifndef MAQUINA_PRUEBA_BOTONES_H_
#define MAQUINA_PRUEBA_BOTONES_H_

// JUEGO 14: PRUEBA DE JOYSTICKS Y BOTONES (solo para probar el hardware)
// La matriz se ve como los dos controles del arcade:
//   izquierda: jugador 1 -> palanca y a su derecha los botones izquierdo y derecho
//   derecha:   jugador 2 -> botones izquierdo y derecho y a su derecha la palanca
// - El punto dentro de cada cuadrado se mueve hacia donde se empuja la palanca.
// - Si se aprieta la palanca (SW), el cuadrado se llena.
// - Cada boton es un rectangulo: vacio suelto, lleno apretado.
// - Para salir: mantener apretada la palanca del jugador 1 durante 2 segundos
//   (abajo se ve una barra que se va llenando).

enum EstadoPruebaBotones
{
    PRUEBA_BOTONES_EN_CURSO,
    PRUEBA_BOTONES_SALIR,
    PRUEBA_BOTONES_ERROR_MATRIZ
};

void IniciarPruebaBotones(void);
EstadoPruebaBotones MaquinaPruebaBotones(void);

#endif
