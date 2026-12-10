#ifndef TPO_PWM_H_
#define TPO_PWM_H_

#include "tipos.h"

// LPC845: una salida T0_MAT0. Crear el objeto con vida global, como g_matriz.
class Pwm
{
public:
    Pwm(uint8_t puerto, uint8_t pin);
    bool inicializar(uint32_t relojHz);

    // Solicita una tanda de pulsos. Devuelve false si la salida esta ocupada.
    bool emitir(uint16_t periodoUs, uint16_t anchoUs, uint16_t cantidad);
    bool activo() const;

    Pwm(const Pwm&) = delete;
    Pwm& operator=(const Pwm&) = delete;

private:
    uint8_t m_puerto;
    uint8_t m_pin;
    bool m_listo;
};

#endif
