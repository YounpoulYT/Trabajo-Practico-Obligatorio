#include "Servo.h"
#include "LPC845.h"

// Inicializar_PLL() del TPO usa el FRO de arranque normal de 12 MHz.
// UM11029, 8.7.3.4.1: Fout = Fin * (MSEL + 1). PSEL ajusta el CCO.
bool Servo::inicializarConPllDelProyecto()
{
    if ((SYSCON->MAINCLKPLLSEL & 3u) != 1u ||
        (SYSCON->SYSPLLCLKSEL & 3u) != 0u ||
        (SYSCON->FROOSCCTRL & (1u << 17)) != 0u ||
        (SYSCON->SYSPLLSTAT & 1u) == 0u)
        return false;

    const uint32_t divisor = SYSCON->SYSAHBCLKDIV & 0xffu;
    const uint32_t multiplicador = (SYSCON->SYSPLLCTRL & 0x1fu) + 1u;
    const uint32_t pllHz = 12000000UL * multiplicador;
    if (divisor == 0 || pllHz % divisor != 0)
        return false;

    return Pwm::inicializar(pllHz / divisor);
}

Servo::Servo(uint8_t puerto, uint8_t pin, uint16_t pulsoMinUs,
             uint16_t pulsoMaxUs, uint16_t recorridoGrados)
    : Pwm(puerto, pin), m_minUs(pulsoMinUs), m_maxUs(pulsoMaxUs),
      m_recorrido(recorridoGrados)
{
}

bool Servo::setPosicion(uint16_t grados, uint16_t duracionMs)
{
    constexpr uint16_t periodoUs = 20000;
    if (m_recorrido == 0 || grados > m_recorrido || duracionMs == 0 ||
        m_minUs == 0 || m_minUs >= m_maxUs || m_maxUs >= periodoUs)
        return false;

    // Regla de tres: 0 grados -> pulso minimo, recorrido -> pulso maximo
    uint32_t amplitud = m_maxUs - m_minUs;
    uint16_t pulso = m_minUs + (amplitud * grados + m_recorrido / 2u) / m_recorrido;
    uint16_t cantidad = (duracionMs + 19u) / 20u;
    return emitir(periodoUs, pulso, cantidad);
}
