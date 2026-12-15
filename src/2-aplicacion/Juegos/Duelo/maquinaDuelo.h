#ifndef MAQUINA_DUELO_H_
#define MAQUINA_DUELO_H_

// Duelo del lejano oeste, de a dos: hay que esperar la senal ("YA") y apretar
// antes que el otro. El que aprieta antes de la senal pierde.
enum EstadoDuelo
{
    DUELO_ESPERANDO,    // vaqueros parados: todavia no hay que apretar
    DUELO_YA,           // la senal esta en la matriz: gana el primero que aprieta
    DUELO_DISPARO,      // se ve el disparo un momento antes de avisar quien gano
    DUELO_GANO_1,
    DUELO_GANO_2,
    DUELO_ERROR_MATRIZ
};

// Llamar una vez al confirmar el juego.
void IniciarDuelo();

// Llamar en cada vuelta de JUGANDO.
EstadoDuelo MaquinaDuelo();

// true si la partida la perdio alguien que apreto antes de la senal (para Qt)
bool SalidaEnFalsoDuelo();

#endif
