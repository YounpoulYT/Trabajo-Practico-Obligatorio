#ifndef MAQUINA_TRON_H_
#define MAQUINA_TRON_H_

// Juego de a dos: cada jugador maneja una moto que deja una estela.
// Pierde el que choca contra un borde o contra cualquier estela.
enum EstadoTron
{
    TRON_CUENTA_REGRESIVA,
    TRON_EN_CURSO,
    TRON_GANO_1,
    TRON_GANO_2,
    TRON_EMPATE,        // chocaron los dos en el mismo paso
    TRON_ERROR_MATRIZ
};

// Llamar una vez al confirmar el juego.
void IniciarTron();

// Llamar en cada vuelta de JUGANDO.
EstadoTron MaquinaTron();

#endif
