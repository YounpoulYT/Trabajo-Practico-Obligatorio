/*
 * QTcreator.cpp
 *
 *  Created on: 27 nov. 2026
 *      Author: Juanp
 */

/**********************************************************************************************************************************/

/***********************************************************************************************************************************
 *** INCLUDES
 **********************************************************************************************************************************/
#include <17-QTcreator/QTcreator.h>
/***********************************************************************************************************************************
 *** FUNCIONES AUXILIARES
 **********************************************************************************************************************************/

void QTcreator::AgregarNumero( uint16_t valor , uint8_t posicion )
{
	//Si se pasa lo clavamos en 999
	if ( valor > 999 )
		valor = 999;

	//Separar en dígitos y pasarlos a carácter ASCll
	m_trama[ posicion ]     = ( valor / 100 ) + '0';			// centenas
	m_trama[ posicion + 1 ] = ( ( valor / 10 ) % 10 ) + '0';	// decenas
	m_trama[ posicion + 2 ] = ( valor % 10 ) + '0';				// unidades
}

// Escribe "valor" con "ancho" digitos (1, 2 o 3) a partir de "posicion"
void QTcreator::AgregarDigitos( uint16_t valor , uint8_t ancho , uint8_t posicion )
{
	uint16_t maximo = ( ancho == 1 ) ? 9 : ( ancho == 2 ) ? 99 : 999;

	//Si se pasa lo clavamos en el maximo
	if ( valor > maximo )
		valor = maximo;

	//Se escribe de atras para adelante: primero las unidades
	for ( int i = ancho - 1 ; i >= 0 ; i-- )
	{
		m_trama[ posicion + i ] = ( valor % 10 ) + '0';
		valor /= 10;
	}
}

/***********************************************************************************************************************************
 *** FUNCIONES MIEMBRO
 **********************************************************************************************************************************/

QTcreator::QTcreator (ComunicacionAsincronica *uart)
{
	m_uart = uart;
}

void QTcreator::EnviarMenu(uint8_t opcion)
{

	m_trama[0] = '#';

	m_trama[1] = 'M';

	// Dos digitos porque hay mas de 9 juegos (00 = PRESS TO START)
	m_trama[2] = ( opcion / 10 ) + '0';		// decenas

	m_trama[3] = ( opcion % 10 ) + '0';		// unidades

	m_trama[4] = '$';

	m_trama[5] = '\r';

	m_trama[6] = '\n';

	m_uart->Transmit( m_trama , 7 ); //manda los caracteres para que qtcreator los reciba

}

void QTcreator::EnviarSerpiente( uint8_t estado , uint16_t puntaje , uint16_t manzanas , uint16_t tiempo )
{

	m_trama[0] = '#';

	m_trama[1] = 'S';

	m_trama[2] = estado + '0';

	AgregarNumero(puntaje,3); //3 a 5

	AgregarNumero(manzanas,6); //6 a 8

	AgregarNumero(tiempo,9); //9 a 11

	m_trama[12] = '$';

	m_trama[13] = '\r';

	m_trama[14] = '\n';
	m_uart->Transmit( m_trama , 15 );

}

void QTcreator::EnviarJuego( char tipo , const uint16_t valores[] , const uint8_t anchos[] , uint8_t cantidad )
{
	uint8_t largo = 0;

	m_trama[ largo++ ] = '#';
	m_trama[ largo++ ] = tipo;

	for ( uint8_t i = 0 ; i < cantidad ; i++ )
	{
		// Si no entra en el vector (con lugar para $ \r \n) no se manda nada
		if ( (uint32_t)( largo + anchos[i] + 3 ) > sizeof( m_trama ) )
			return;

		AgregarDigitos( valores[i] , anchos[i] , largo );
		largo += anchos[i];
	}

	m_trama[ largo++ ] = '$';
	m_trama[ largo++ ] = '\r';
	m_trama[ largo++ ] = '\n';

	m_uart->Transmit( m_trama , largo );
}
