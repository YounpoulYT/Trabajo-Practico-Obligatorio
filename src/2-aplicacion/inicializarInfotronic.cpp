#include "inicializarInfotronic.h"
#include "aplicacion.h"

// MATRIZ LED 16x32

Gpio g_loadMatriz(
    Gpio::PORT0, 17,
    Gpio::PUSHPULL,
    Gpio::OUTPUT,
    Gpio::LOW
);

Spi g_spiMatriz(
    0,                  // SPI0
    Gpio::PORT0, 16,    // CLK
    Gpio::PORT0, 18     // MOSI - DIN
);

Max7219 g_matriz(&g_spiMatriz, &g_loadMatriz);

bool g_matrizLista = false;

// JOYSTICK 1

Adc g_adcJoy1X(3, Adc::PROMEDIO);
Adc g_adcJoy1Y(4, Adc::PROMEDIO);

Joystick g_joy1(&g_adcJoy1X, &g_adcJoy1Y, true, false);

DigitalInputs g_swJoy1(
    Gpio::PORT0, 28, Gpio::PULLUP, Gpio::LOW, 20
);

// El boton derecho estaba en P0_30 (medido con el tester), pero ese pin parecia andar mal
// y se paso el cable al de abajo, P0_31. El izquierdo sigue en P0_29.
DigitalInputs g_derJoy1(
    Gpio::PORT0, 31, Gpio::PULLUP, Gpio::LOW, 20
);

DigitalInputs g_izqJoy1(
    Gpio::PORT0, 29, Gpio::PULLUP, Gpio::LOW, 20
);

// JOYSTICK 2

Adc g_adcJoy2X(5, Adc::PROMEDIO);
Adc g_adcJoy2Y(6, Adc::PROMEDIO);

// El horizontal de este joystick NO se invierte (estaba al reves que el del jugador 1)
Joystick g_joy2(&g_adcJoy2X, &g_adcJoy2Y, false, true);

DigitalInputs g_swJoy2(
    Gpio::PORT0, 19, Gpio::PULLUP, Gpio::LOW, 20
);

DigitalInputs g_derJoy2(
    Gpio::PORT0, 26, Gpio::PULLUP, Gpio::LOW, 20
);

DigitalInputs g_izqJoy2(
    Gpio::PORT0, 27, Gpio::PULLUP, Gpio::LOW, 20
);

// ENTRADAS DIGITALES INFOTRONIC

Gpio g_in0(Gpio::PORT0, 4, Gpio::PULLUP,
           Gpio::INPUT, Gpio::LOW);

Gpio g_in1(Gpio::PORT0, 7, Gpio::PULLUP,
           Gpio::INPUT, Gpio::LOW);

// P0_31 ahora es el boton derecho del joystick 1 (g_derJoy1). g_in2 (SC) no se usaba.
// Gpio g_in2(Gpio::PORT0, 31, Gpio::PULLUP,
//            Gpio::INPUT, Gpio::LOW);

// SALIDAS DIGITALES INFOTRONIC

Gpio g_out0(Gpio::PORT1, 0, Gpio::PUSHPULL,
            Gpio::OUTPUT, Gpio::HIGH);

Gpio g_out1(Gpio::PORT1, 1, Gpio::PUSHPULL,
            Gpio::OUTPUT, Gpio::HIGH);

Gpio g_out2(Gpio::PORT1, 2, Gpio::PUSHPULL,
            Gpio::OUTPUT, Gpio::HIGH);

// SERVO
// Senal en P0_9 (la salida MAT0 del CTIMER0 se pone en ese pin con la matriz de conmutacion).
// El servo se alimenta con la fuente de 5 V; al micro solo va la senal (y el GND comun).

// Puerto, pin, pulso minimo (us), pulso maximo (us), recorrido (grados).
// 536 us = 0 grados, 1500 us = 90 grados (el medio), 2464 us = 180 grados.
// Si los 90 grados del premio no quedan justos, se calibra cambiando estos dos pulsos.
Servo g_servo(0, 9, 536, 2464, 180);

// UART

Uart uart0(
    0,                  // Puerto TX
    25,                 // Pin TX
    0,                  // Puerto RX
    24,                 // Pin RX
    0,                  // UART0
    9600,               // Baudrate
    Uart::ocho_bits,
    Uart::NoParidad,
    64,                 // Buffer RX
    64                  // Buffer TX
);

// QT

QTcreator g_pc(&uart0);

// INICIALIZACION GENERAL

void InicializarInfotronic(void)
{
    // Inicializacion del clock
    Inicializar_PLL();

    // Apagar salidas digitales
    g_out0 = Gpio::OFF;
    g_out1 = Gpio::OFF;
    g_out2 = Gpio::OFF;

    // Instalar el scheduler
    SysTick_InstalarCallBack(Sheduller);
    SysTick_Inicializar(1);

    // Inicializar SPI y MAX7219
    g_matrizLista =
        g_spiMatriz.Inicializar(24000000UL, 500000UL, 0)
        && g_matriz.Inicializar(BRILLO_MEDIO);

    // Servo: el CTIMER0 cuenta con el reloj del micro. Inicializar_PLL() lo deja en
    // 48 MHz (FRO de 12 MHz x 4), el mismo valor que usa la Uart para el baudrate.
    // (Antes se le pasaba 24 MHz y los pulsos salian de la mitad del ancho.)
    g_servo.inicializar(48000000UL);
}
