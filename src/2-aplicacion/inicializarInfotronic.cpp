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

Adc g_adcJoy1X(5, Adc::PROMEDIO);
Adc g_adcJoy1Y(6, Adc::PROMEDIO);

Joystick g_joy1(&g_adcJoy1X, &g_adcJoy1Y, false, true);

DigitalInputs g_swJoy1(
    Gpio::PORT0, 19, Gpio::PULLUP, Gpio::LOW, 20
);

DigitalInputs g_derJoy1(
    Gpio::PORT0, 26, Gpio::PULLUP, Gpio::LOW, 20
);

DigitalInputs g_izqJoy1(
    Gpio::PORT0, 27, Gpio::PULLUP, Gpio::LOW, 20
);

// JOYSTICK 2

Adc g_adcJoy2X(3, Adc::PROMEDIO);
Adc g_adcJoy2Y(4, Adc::PROMEDIO);

Joystick g_joy2(&g_adcJoy2X, &g_adcJoy2Y, false, true);

DigitalInputs g_swJoy2(
    Gpio::PORT0, 28, Gpio::PULLUP, Gpio::LOW, 20
);

DigitalInputs g_derJoy2(
    Gpio::PORT0, 29, Gpio::PULLUP, Gpio::LOW, 20
);

DigitalInputs g_izqJoy2(
    Gpio::PORT0, 30, Gpio::PULLUP, Gpio::LOW, 20
);

// ENTRADAS DIGITALES INFOTRONIC

Gpio g_in0(Gpio::PORT0, 4, Gpio::PULLUP,
           Gpio::INPUT, Gpio::LOW);

Gpio g_in1(Gpio::PORT0, 7, Gpio::PULLUP,
           Gpio::INPUT, Gpio::LOW);

Gpio g_in2(Gpio::PORT0, 31, Gpio::PULLUP,
           Gpio::INPUT, Gpio::LOW);

// SALIDAS DIGITALES INFOTRONIC

Gpio g_out0(Gpio::PORT1, 0, Gpio::PUSHPULL,
            Gpio::OUTPUT, Gpio::HIGH);

Gpio g_out1(Gpio::PORT1, 1, Gpio::PUSHPULL,
            Gpio::OUTPUT, Gpio::HIGH);

Gpio g_out2(Gpio::PORT1, 2, Gpio::PUSHPULL,
            Gpio::OUTPUT, Gpio::HIGH);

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
    bool spiOk = g_spiMatriz.Inicializar(
        24000000UL, 500000UL, 0
    );

    bool matrizOk = false;

    if (spiOk)
    {
        matrizOk = g_matriz.Inicializar(0);
    }

    g_matrizLista = spiOk && matrizOk;
}
