
#ifndef APLICACION_MAQUINADIBUJO_CPP_
#define APLICACION_MAQUINADIBUJO_CPP_
#include "inicializarInfotronic.h"

/*
extern Adc g_adcJoy1X;
extern Adc g_adcJoy1Y;
extern Joystick g_joy1;

extern DigitalInputs g_swJoy1;
extern DigitalInputs g_derJoy1;
extern DigitalInputs g_izqJoy1;
 */

uint8_t fila = 0;
uint8_t columna = 0;
bool iniciarDibujo(void){

	if(g_swJoy1 && g_derJoy1 )
		return false;
	else{
		switch (g_joy1.GetDireccion())
		{
			case Joystick::ARRIBA:    fila--;    break;
			case Joystick::ABAJO:     fila++;    break;
			case Joystick::IZQUIERDA: columna--; break;
			case Joystick::DERECHA:   columna++; break;
			case Joystick::CENTRO:               break;
		}
		if(g_izqJoy1){
			g_matriz.SetPixel(fila, columna);
		}
		if(g_izqJoy2){
			g_matriz.SetPixel(fila, columna, false);
		}
		if(g_swJoy1){
			g_matriz.Limpiar();
		}
		g_matriz.Actualizar();
		return true;
	}

}


#endif /* 2_APLICACION_MAQUINADIBUJO_CPP_ */
