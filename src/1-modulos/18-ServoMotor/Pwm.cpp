#include "pwm.h"
#include "LPC845.h"
#include "swm.h"

namespace
{
    // UM11029, capitulo 20. El LPC845.h del TPO no declara CTIMER0.
    struct RegistrosCTimer
    {
        volatile uint32_t IR, TCR, TC, PR, PC, MCR;
        volatile uint32_t MR[4];
        volatile uint32_t CCR, CR[4], EMR;
        uint32_t reservado[12];
        volatile uint32_t CTCR, PWMC;
    };
    static_assert(__builtin_offsetof(RegistrosCTimer, PWMC) == 0x74, "Offset PWMC");

    RegistrosCTimer* const timer = reinterpret_cast<RegistrosCTimer*>(0x40038000UL);
    constexpr uint32_t relojCTimer = 1UL << 25;
    constexpr uint32_t eventoMR3 = 1UL << 3;
    constexpr uint32_t interrumpirYReiniciarEnMR3 = (1UL << 9) | (1UL << 10);
    bool reservado = false;
    volatile uint16_t pulsosRestantes = 0;
}

Pwm::Pwm(uint8_t puerto, uint8_t pin)
    : m_puerto(puerto), m_pin(pin), m_listo(false)
{
}

bool Pwm::inicializar(uint32_t relojHz)
{
    if (m_listo)
        return true;
    if (reservado || m_puerto > 1 || m_pin > 31 ||
        (m_puerto == 1 && m_pin > 21) ||
        relojHz < 1000000UL || relojHz % 1000000UL != 0)
        return false;

    SYSCON->SYSAHBCLKCTRL0 |= relojCTimer | SYSCON_SYSAHBCLKCTRL0_SWM_MASK;
    SYSCON->PRESETCTRL0 &= ~relojCTimer;
    SYSCON->PRESETCTRL0 |= relojCTimer;

    timer->TCR = 2;                        // Contador en reset
    timer->PR = relojHz / 1000000UL - 1;   // Un tick por microsegundo
    timer->EMR = 0;                        // MAT0 en bajo mientras espera
    timer->MCR = interrumpirYReiniciarEnMR3;
    timer->IR = 0xFF;
    PINASSIGN_Config(PA_T0_MAT0, m_puerto, m_pin);
    NVIC->ISER[0] = 1UL << CTIMER0_IRQn;
    reservado = true;
    m_listo = true;
    return true;
}

bool Pwm::activo() const
{
    return m_listo && pulsosRestantes != 0;
}

bool Pwm::emitir(uint16_t periodoUs, uint16_t anchoUs, uint16_t cantidad)
{
    if (!m_listo || activo() || anchoUs == 0 || anchoUs >= periodoUs || cantidad == 0)
        return false;

    timer->TCR = 2;
    // En este CTIMER el pulso alto ocupa el FINAL del periodo.
    timer->MR[3] = periodoUs;
    timer->MR[0] = periodoUs - anchoUs;
    timer->IR = eventoMR3;
    pulsosRestantes = cantidad;
    timer->PWMC = 1;
    timer->TCR = 1;
    return true;
}

extern "C" void CTIMER0_IRQHandler(void)
{
    if ((timer->IR & eventoMR3) == 0)
        return;
    timer->IR = eventoMR3;

    if (pulsosRestantes > 0 && --pulsosRestantes == 0)
    {
        timer->TCR = 2;
        timer->EMR = 0;
        timer->PWMC = 0;
    }
}
