#ifndef INICIALIZAR_H_
#define INICIALIZAR_H_

// INCLUDES GLOBALES

#include "tipos.h"
#include "LPC845.h"

#include "Timer.h"
#include "digital_inputs.h"
#include "digital_outputs.h"
#include "Adc.h"
#include "Uart.h"
#include "dr_pll.h"
#include "Gpio.h"
#include "systick.h"
#include "SPI.h"
#include "Joystick.h"
#include "MAX7219.h"
#include "QTcreator.h"
#include "Servo.h"

constexpr uint8_t BRILLO_ALTO = 15;
constexpr uint8_t BRILLO_MEDIO = 7;

// DEFINES GLOBALES

#define SP      g_in0
#define SA      g_in1
// #define SC      g_in2      (P0_31 ahora es del joystick 1)

#define MA      g_out0
#define MC      g_out1

// ENTRADAS DIGITALES

extern Gpio g_in0;
extern Gpio g_in1;
// extern Gpio g_in2;        (P0_31 ahora es del joystick 1)

// SALIDAS DIGITALES

extern Gpio g_out0;
extern Gpio g_out1;
extern Gpio g_out2;

// MATRIZ LED 16x32

extern Gpio g_loadMatriz;
extern Spi g_spiMatriz;
extern Max7219 g_matriz;

extern bool g_matrizLista;

// JOYSTICK 1

extern Adc g_adcJoy1X;
extern Adc g_adcJoy1Y;
extern Joystick g_joy1;

extern DigitalInputs g_swJoy1;
extern DigitalInputs g_derJoy1;
extern DigitalInputs g_izqJoy1;

// JOYSTICK 2

extern Adc g_adcJoy2X;
extern Adc g_adcJoy2Y;
extern Joystick g_joy2;

extern DigitalInputs g_swJoy2;
extern DigitalInputs g_derJoy2;
extern DigitalInputs g_izqJoy2;

// SERVO (el premio: abre la tapa de los caramelos)

extern Servo g_servo;

// UART

extern Uart uart0;

// QT

extern QTcreator g_pc;

// PROTOTIPOS GLOBALES

void InicializarInfotronic(void);

#endif /* INICIALIZAR_H_ */
