#ifndef TPO_SERVO_H_
#define TPO_SERVO_H_

#include "Pwm.h"

class Servo : public Pwm
{
public:
    // Pulsos correspondientes a los dos extremos del recorrido calibrado.
    Servo(uint8_t puerto, uint8_t pin, uint16_t pulsoMinUs = 1000,
          uint16_t pulsoMaxUs = 2000, uint16_t recorridoGrados = 180);

    uint16_t recorrido() const { return m_recorrido; }
    bool inicializarConPllDelProyecto();

    // Manda una tanda de pulsos para llevarlo a "grados" (0 a recorrido).
    // Una llamada por movimiento. Duracion redondeada hacia arriba a 20 ms.
    bool setPosicion(uint16_t grados, uint16_t duracionMs = 700);

private:
    uint16_t m_minUs;
    uint16_t m_maxUs;
    uint16_t m_recorrido;
};

#endif
