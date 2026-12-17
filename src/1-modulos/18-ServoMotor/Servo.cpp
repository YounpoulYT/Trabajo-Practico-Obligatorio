#include "Servo.h"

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
    uint16_t pulso = m_minUs + (amplitud * grados) / m_recorrido;
    uint16_t cantidad = (duracionMs + 19u) / 20u;      // un pulso cada 20 ms
    return emitir(periodoUs, pulso, cantidad);
}
