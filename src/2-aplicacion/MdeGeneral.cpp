/*
 * MdeGeneral.cpp
 *
 *  Created on: Nov 28, 2026
 *      Author: User
 */


#include "MdeGeneral.h"
#include "inicializarInfotronic.h"
#include "aplicacion.h"

enum estadosGeneral
{
    ESPERANDO,
    SELECCIONANDO,
    JUGANDO,
    RESULTADO
};

static estadosGeneral estado = ESPERANDO;


void MdeGeneral(void)
{
    switch (estado)
    {
        case ESPERANDO:
        	PressToStart();


            break;

        case SELECCIONANDO:

            break;

        case JUGANDO:

            break;

        case RESULTADO:

            break;
    }
}

