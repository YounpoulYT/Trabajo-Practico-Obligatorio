#include "animaciones.h"
#include <QtMath>

// Las animaciones son para una matriz de 8 filas x 32 columnas (salvo el duelo, que es de 16 x 32)
static const int FILAS = 8;
static const int COLUMNAS = 32;

// Numero "al azar" pero que siempre da lo mismo para el mismo n (para que la animacion se repita igual)
static int Azar( int n , int maximo )
{
    unsigned int x = n * 2654435761u + 12345u;
    x ^= x >> 13;
    return x % maximo;
}

// Carita feliz de 7x7 (la misma que dibuja el juego de las caritas en la matriz)
static const unsigned char CARA[7] = { 0x1C , 0x22 , 0x55 , 0x41 , 0x55 , 0x2A , 0x1C };

/***********************************************************************************************************************************
 *** INICIO: una viborita que da vueltas por el borde
 **********************************************************************************************************************************/
// Convierte una posicion a lo largo del borde (0 a 75) en fila y columna
static void PosicionBorde( int p , int &fila , int &columna )
{
    int largo = 2 * ( COLUMNAS + FILAS ) - 4;
    p = ( ( p % largo ) + largo ) % largo;

    if ( p < COLUMNAS )                         { fila = 0;           columna = p; }
    else if ( p < COLUMNAS + FILAS - 1 )        { fila = p - COLUMNAS + 1; columna = COLUMNAS - 1; }
    else if ( p < 2 * COLUMNAS + FILAS - 2 )    { fila = FILAS - 1;   columna = COLUMNAS - 1 - ( p - ( COLUMNAS + FILAS - 1 ) ); }
    else                                        { fila = FILAS - 2 - ( p - ( 2 * COLUMNAS + FILAS - 2 ) ); columna = 0; }
}

void AnimarInicio( PantallaLed *led , int cuadro )
{
    led->Limpiar();

    // Viborita de 12 que da vueltas por el borde
    for ( int i = 0 ; i < 12 ; i++ )
    {
        int f , c;
        PosicionBorde( cuadro - i , f , c );
        led->Prender( f , c );
    }

    // Estrellitas que titilan en el medio
    for ( int k = 0 ; k < 6 ; k++ )
    {
        int vida = ( cuadro + k * 5 ) % 30;
        if ( vida < 8 )
            led->Prender( 2 + Azar( k + ( cuadro + k * 5 ) / 30 * 7 , 4 ) , 3 + Azar( k * 31 + ( cuadro + k * 5 ) / 30 , 26 ) );
    }
    led->Mostrar();
}

/***********************************************************************************************************************************
 *** CARITAS: las dos caritas se completan segun el porcentaje de cada jugador
 **********************************************************************************************************************************/
static void DibujarCarita( PantallaLed *led , int columna , int porcentaje , int cuadro )
{
    int total = 21;                                 // pixeles que tiene la carita
    int prendidos = porcentaje * total / 100;
    int n = 0;

    for ( int f = 0 ; f < 7 ; f++ )
        for ( int c = 0 ; c < 7 ; c++ )
            if ( CARA[f] & ( 0x40 >> c ) )
            {
                // Los que faltan titilan apenas, para que se vea la carita a completar
                if ( n < prendidos || ( porcentaje == 0 && cuadro % 10 < 2 ) )
                    led->Prender( f , columna + c );
                n++;
            }
}

void AnimarCaritas( PantallaLed *led , int cuadro , int porcentaje1 , int porcentaje2 )
{
    led->Limpiar();
    DibujarCarita( led , 4 , porcentaje1 , cuadro );
    DibujarCarita( led , 21 , porcentaje2 , cuadro );

    // Separador en el medio
    for ( int f = 0 ; f < FILAS ; f += 2 )
        led->Prender( f , COLUMNAS / 2 );
    led->Mostrar();
}

/***********************************************************************************************************************************
 *** DUELO: los MISMOS dibujos que la placa (maquinaDuelo.cpp), en una matriz de 16 x 32
 **********************************************************************************************************************************/
static const int FILAS_DUELO = 16;
static const int ALTO_VAQUERO = 14;

static const char *const VAQUERO_PARADO[ALTO_VAQUERO] =
{
    "..###..",
    "..###..",
    "#######",
    "..###..",
    "..###..",
    "...#...",
    ".#####.",
    "#.###.#",
    "#.###.#",
    "#.###.#",
    "..#.#.#",
    "..#.#..",
    "..#.#..",
    ".##.##."
};

static const char *const VAQUERO_DISPARANDO[ALTO_VAQUERO] =
{
    "..###....",
    "..###....",
    "#######..",
    "..###....",
    "..###....",
    "...#.....",
    ".#####...",
    "#.#######",
    "#.###..#.",
    "#.###....",
    "..#.#....",
    "..#.#....",
    "..#.#....",
    ".##.##..."
};

static const int ALTO_CAIDO = 3;
static const char *const VAQUERO_CAIDO[ALTO_CAIDO] =
{
    "###.........",
    ".##..#...#..",
    ".##########."
};

static const int ALTO_CACTUS = 7;
static const char *const CACTUS[ALTO_CACTUS] =
{
    "..#..",
    "..#.#",
    "#.#.#",
    "#.###",
    "###..",
    "..#..",
    "..#.."
};

// "YA!" con la letra de 3x5 de la placa
static const int ALTO_YA = 5;
static const char *const TEXTO_YA[ALTO_YA] =
{
    "#.#..#...#.",
    "#.#.#.#..#.",
    ".#..###..#.",
    ".#..#.#....",
    ".#..#.#..#."
};

static const int COLUMNA_J1 = 2;
static const int COLUMNA_J2 = COLUMNAS - 1 - 2;
static const int FILA_VAQUERO = 1;
static const int FILA_PISO = FILAS_DUELO - 1;

// Igual que DibujarSprite() de la placa: si espejado, "columna" es el borde derecho
static void DibujarSprite( PantallaLed *led , const char *const sprite[] , int alto , int fila , int columna , bool espejado )
{
    for ( int f = 0 ; f < alto ; f++ )
        for ( int c = 0 ; sprite[f][c] != '\0' ; c++ )
            if ( sprite[f][c] == '#' )
                led->Prender( fila + f , espejado ? columna - c : columna + c );
}

void AnimarDuelo( PantallaLed *led , int cuadro , FaseDuelo fase , int ganador )
{
    led->Limpiar();

    for ( int c = 0 ; c < COLUMNAS ; c++ )
        led->Prender( FILA_PISO , c );

    if ( fase == DUELO_DISPARO )
    {
        // El ganador apunta, el otro esta tirado y la bala deja una linea punteada.
        // En la PC la bala avanza (en la placa se ve la linea entera).
        int filaBala = FILA_VAQUERO + 7;
        int avance = ( cuadro % 30 ) * 2;
        if ( ganador == 1 )
        {
            DibujarSprite( led , VAQUERO_DISPARANDO , ALTO_VAQUERO , FILA_VAQUERO , COLUMNA_J1 , false );
            DibujarSprite( led , VAQUERO_CAIDO , ALTO_CAIDO , FILA_PISO - ALTO_CAIDO , COLUMNA_J2 , true );
            for ( int c = COLUMNA_J1 + 10 ; c < COLUMNA_J2 - 4 && c < COLUMNA_J1 + 10 + avance ; c += 2 )
                led->Prender( filaBala , c );
        }
        else
        {
            DibujarSprite( led , VAQUERO_DISPARANDO , ALTO_VAQUERO , FILA_VAQUERO , COLUMNA_J2 , true );
            DibujarSprite( led , VAQUERO_CAIDO , ALTO_CAIDO , FILA_PISO - ALTO_CAIDO , COLUMNA_J1 , false );
            for ( int c = COLUMNA_J2 - 10 ; c > COLUMNA_J1 + 4 && c > COLUMNA_J2 - 10 - avance ; c -= 2 )
                led->Prender( filaBala , c );
        }
    }
    else
    {
        DibujarSprite( led , VAQUERO_PARADO , ALTO_VAQUERO , FILA_VAQUERO , COLUMNA_J1 , false );
        DibujarSprite( led , VAQUERO_PARADO , ALTO_VAQUERO , FILA_VAQUERO , COLUMNA_J2 , true );

        if ( fase == DUELO_ESPERANDO )
            DibujarSprite( led , CACTUS , ALTO_CACTUS , FILA_PISO - ALTO_CACTUS , COLUMNAS / 2 - 2 , false );
        else
        {
            // La senal: marco y "YA!" (como la placa)
            for ( int c = 0 ; c < COLUMNAS ; c++ )
                led->Prender( 0 , c );
            for ( int f = 0 ; f < FILAS_DUELO ; f++ )
            {
                led->Prender( f , 0 );
                led->Prender( f , COLUMNAS - 1 );
            }
            DibujarSprite( led , TEXTO_YA , ALTO_YA , 4 , 10 , false );
        }
    }
    led->Mostrar();
}

/***********************************************************************************************************************************
 *** CINCHADA: la soga se mueve un poco y el nudo va hacia el que gana
 **********************************************************************************************************************************/
void AnimarCinchada( PantallaLed *led , int cuadro , int posicion )
{
    int centro = COLUMNAS / 2 + posicion;   // la soga mide 32: el nudo va de la columna 4 a la 28

    led->Limpiar();

    // Soga ondulada (la onda avanza con el cuadro)
    for ( int c = 0 ; c < COLUMNAS ; c++ )
    {
        int onda = ( ( c + cuadro ) / 3 ) % 2;
        led->Prender( 4 - onda , c );
    }

    // Lineas de cada lado
    for ( int f = 1 ; f < FILAS - 1 ; f++ )
    {
        led->Prender( f , 2 );
        led->Prender( f , COLUMNAS - 3 );
    }

    // Nudo de 3x3
    for ( int f = 2 ; f <= 4 ; f++ )
        for ( int c = centro - 1 ; c <= centro + 1 ; c++ )
            led->Prender( f , c );
    led->Mostrar();
}

/***********************************************************************************************************************************
 *** FUEGOS ARTIFICIALES (para festejar en la pantalla de resultado)
 **********************************************************************************************************************************/
void AnimarFuegos( PantallaLed *led , int cuadro )
{
    led->Limpiar();

    for ( int k = 0 ; k < 3 ; k++ )
    {
        int t = cuadro + k * 8;
        int numero = t / 24;                // cada fuego dura 24 cuadros
        int vida = t % 24;
        int cx = 4 + Azar( numero * 3 + k , COLUMNAS - 8 );
        int cy = 2 + Azar( numero * 7 + k , FILAS - 4 );

        if ( vida < 4 )
        {
            // Sube desde abajo
            led->Prender( FILAS - 1 - vida * ( FILAS - 1 - cy ) / 4 , cx );
        }
        else if ( vida < 16 )
        {
            // Explota: un anillo que se agranda
            int radio = ( vida - 4 ) / 3 + 1;
            for ( int a = 0 ; a < 8 ; a++ )
            {
                double angulo = a * M_PI / 4;
                led->Prender( cy + qRound( radio * qSin( angulo ) * 0.6 ) , cx + qRound( radio * qCos( angulo ) ) );
            }
        }
    }
    led->Mostrar();
}

/***********************************************************************************************************************************
 *** CARITA TRISTE (cuando se pierde): una lagrima que cae
 **********************************************************************************************************************************/
void AnimarTriste( PantallaLed *led , int cuadro )
{
    led->Limpiar();

    // Ojos
    led->Prender( 1 , 12 );  led->Prender( 2 , 12 );
    led->Prender( 1 , 19 );  led->Prender( 2 , 19 );

    // Boca para abajo
    for ( int c = 14 ; c <= 17 ; c++ )
        led->Prender( 5 , c );
    led->Prender( 6 , 13 );  led->Prender( 6 , 18 );
    led->Prender( 7 , 12 );  led->Prender( 7 , 19 );

    // La lagrima sale del ojo izquierdo, baja 3 lugares y vuelve a empezar
    int caida = ( cuadro / 3 ) % 5;
    if ( caida < 3 )
        led->Prender( 3 + caida , 12 );
    led->Mostrar();
}

/***********************************************************************************************************************************
 *** ANIMACIONES FLOTANTES (sin marco, encima del fondo)
 **********************************************************************************************************************************/

// Dibuja un sprite de colores: cada letra es un color (ver la tabla de cada animacion), '.' es vacio.
// Si espejado es true, "columna" es el borde derecho y se dibuja dado vuelta.
struct ColorLetra
{
    char letra;
    QColor color;
};

static void DibujarSpriteColor( PantallaLed *led , const char *const sprite[] , int alto , int fila , int columna ,
                                bool espejado , const ColorLetra colores[] , int cantidadColores )
{
    for ( int f = 0 ; f < alto ; f++ )
        for ( int c = 0 ; sprite[f][c] != '\0' ; c++ )
            for ( int k = 0 ; k < cantidadColores ; k++ )
                if ( sprite[f][c] == colores[k].letra )
                    led->Prender( fila + f , espejado ? columna - c : columna + c , colores[k].color );
}

// ---- VIBORITA: una viborita que cruza la pantalla ondulando, de un lado y despues del otro ----
void AnimarViboritaFlotante( PantallaLed *led , int cuadro )
{
    const int largo = 14;
    const int columnas = led->Columnas();
    const int recorrido = columnas + 2 * largo + 12;        // cruzar la pantalla + una pausa afuera
    const int pasada = cuadro / recorrido;
    const int avance = cuadro % recorrido;
    const bool haciaLaDerecha = ( pasada % 2 == 0 );
    const int centro = led->Filas() / 2;

    led->Limpiar();

    // La manzana aparece en el camino; desaparece cuando la cabeza llega
    int columnaManzana = columnas / 2 + ( haciaLaDerecha ? 8 : -8 );
    int cabeza = avance - largo;                            // en "pasos" desde el borde de entrada
    int xCabeza = haciaLaDerecha ? cabeza : columnas - 1 - cabeza;
    bool comida = haciaLaDerecha ? ( xCabeza >= columnaManzana ) : ( xCabeza <= columnaManzana );
    if ( !comida )
    {
        int filaManzana = centro + qRound( 4 * qSin( ( haciaLaDerecha ? columnaManzana : columnas - 1 - columnaManzana ) * 0.35 ) );
        led->Prender( filaManzana , columnaManzana , QColor( 255 , 50 , 40 ) );
        led->Prender( filaManzana - 1 , columnaManzana + 1 , QColor( 80 , 200 , 60 ) );    // la hojita
    }

    // Cuerpo: cada parte sigue la onda. Entre una y otra se rellena para que no quede cortado.
    int filaAnterior = -100;
    for ( int i = largo - 1 ; i >= 0 ; i-- )
    {
        int paso = cabeza - i;
        int x = haciaLaDerecha ? paso : columnas - 1 - paso;
        int f = centro + qRound( 4 * qSin( paso * 0.35 ) );
        QColor color = ( i == 0 ) ? QColor( 190 , 255 , 140 ) : QColor( 60 , 230 - i * 6 , 60 );

        led->Prender( f , x , color );
        if ( filaAnterior != -100 )
            for ( int r = qMin( f , filaAnterior ) + 1 ; r < qMax( f , filaAnterior ) ; r++ )
                led->Prender( r , x , color );
        filaAnterior = f;
    }
    led->Mostrar();
}

// ---- ROMPE MURO: un obrero tira una piedra, rompe el muro y sale corriendo ----
static const int ALTO_OBRERO = 10;
static const char *const OBRERO_PARADO[ALTO_OBRERO] =
{
    "..YYY..",
    ".YYYYY.",      // casco
    "..SSS..",
    "..SSS..",
    ".OOOOO.",      // chaleco
    "S.OOO.S",
    "S.OOO.S",
    "..GGG..",
    "..G.G..",
    ".KK.KK."
};
static const char *const OBRERO_PREPARA[ALTO_OBRERO] =
{
    "..YYY..",
    "SYYYYY.",
    "S.SSS..",      // brazo para atras con la piedra
    "S.SSS..",
    ".OOOOO.",
    "..OOO.S",
    "..OOO.S",
    "..GGG..",
    "..G.G..",
    ".KK.KK."
};
static const char *const OBRERO_TIRA[ALTO_OBRERO] =
{
    "..YYY..",
    ".YYYYY.",
    "..SSS..",
    "..SSS.S",      // brazo estirado para adelante
    ".OOOOOS",
    "S.OOO..",
    "S.OOO..",
    "..GGG..",
    "..G.G..",
    ".KK.KK."
};
static const char *const OBRERO_CORRE1[ALTO_OBRERO] =
{
    "..YYY..",
    ".YYYYY.",
    "..SSS..",
    "..SSS..",
    ".OOOOO.",
    "S.OOO.S",
    "..OOO..",
    "..GGG..",
    ".G...G.",
    "K.....K"
};
static const char *const OBRERO_CORRE2[ALTO_OBRERO] =
{
    "..YYY..",
    ".YYYYY.",
    "..SSS..",
    "..SSS..",
    ".OOOOO.",
    "..OOO..",
    "S.OOO.S",
    "..GGG..",
    "..G.G..",
    "..KKK.."
};
static const ColorLetra COLORES_OBRERO[] =
{
    { 'Y' , QColor( 255 , 220 , 30 ) } ,     // casco amarillo
    { 'S' , QColor( 255 , 190 , 140 ) } ,    // piel
    { 'O' , QColor( 255 , 120 , 20 ) } ,     // chaleco naranja
    { 'G' , QColor( 120 , 130 , 160 ) } ,    // pantalon
    { 'K' , QColor( 90 , 70 , 50 ) } ,       // botines
};

void AnimarDemoledor( PantallaLed *led , int cuadro )
{
    const int CICLO = 110;
    const int t = cuadro % CICLO;
    const int abajo = led->Filas() - ALTO_OBRERO;           // fila de arriba del obrero
    const int COL_MURO = 34 , ANCHO_MURO = 12 , FILA_MURO = 3;
    const int FILA_GOLPE = 9;
    const QColor ladrillo( 210 , 70 , 50 ) , piedra( 170 , 170 , 180 );
    const int GOLPE = 36;                                   // cuadro en que la piedra pega

    led->Limpiar();

    // Tamaño del agujero: aparece con el golpe y se va tapando al final (el muro "se arregla")
    double agujero = 0;
    if ( t >= GOLPE && t < 85 )
        agujero = 3.2;
    else if ( t >= 85 && t < 100 )
        agujero = 3.2 * ( 100 - t ) / 15.0;

    // Muro de ladrillos: las juntas se corren una fila si y una no
    for ( int f = FILA_MURO ; f < led->Filas() ; f++ )
        for ( int c = COL_MURO ; c < COL_MURO + ANCHO_MURO ; c++ )
        {
            bool junta = ( ( c - COL_MURO + ( f % 2 ) * 2 ) % 4 == 3 );
            double distancia = qSqrt( ( f - FILA_GOLPE ) * ( f - FILA_GOLPE ) + ( c - COL_MURO ) * ( c - COL_MURO ) * 0.5 );
            if ( !junta && distancia > agujero )
                led->Prender( f , c , ladrillo );
        }

    // Obrero
    if ( t < 10 )               // entra caminando
        DibujarSpriteColor( led , ( t % 2 ) ? OBRERO_CORRE1 : OBRERO_CORRE2 , ALTO_OBRERO , abajo , -7 + t * 1.5 , false , COLORES_OBRERO , 5 );
    else if ( t < 16 )
        DibujarSpriteColor( led , OBRERO_PARADO , ALTO_OBRERO , abajo , 8 , false , COLORES_OBRERO , 5 );
    else if ( t < 21 )
    {
        DibujarSpriteColor( led , OBRERO_PREPARA , ALTO_OBRERO , abajo , 8 , false , COLORES_OBRERO , 5 );
        led->Prender( abajo + 1 , 7 , piedra );         // la piedra en la mano, atras
    }
    else if ( t < 26 )
        DibujarSpriteColor( led , OBRERO_TIRA , ALTO_OBRERO , abajo , 8 , false , COLORES_OBRERO , 5 );
    else if ( t < 40 )
        DibujarSpriteColor( led , OBRERO_PARADO , ALTO_OBRERO , abajo , 8 , false , COLORES_OBRERO , 5 );
    else if ( t < 62 )          // sale corriendo para la izquierda (mirando para alla)
        DibujarSpriteColor( led , ( t % 2 ) ? OBRERO_CORRE1 : OBRERO_CORRE2 , ALTO_OBRERO , abajo , 14 - ( t - 40 ) , true , COLORES_OBRERO , 5 );

    // La piedra vuela en curva desde la mano hasta el muro
    if ( t >= 21 && t < GOLPE )
    {
        double s = ( t - 21 ) / double( GOLPE - 21 );
        int x = qRound( 15 + s * ( COL_MURO - 1 - 15 ) );
        int y = qRound( ( abajo + 3 ) * ( 1 - s ) + FILA_GOLPE * s - 14 * s * ( 1 - s ) );
        led->Prender( y , x , piedra );
        led->Prender( y , x + 1 , piedra );
        led->Prender( y + 1 , x , piedra );
        led->Prender( y + 1 , x + 1 , piedra );
    }

    // Pedazos de ladrillo que saltan con el golpe y caen
    if ( t >= GOLPE && t < GOLPE + 18 )
    {
        double dt = t - GOLPE;
        for ( int k = 0 ; k < 8 ; k++ )
        {
            double vx = -0.4 - 0.15 * ( k % 4 );
            double vy = -1.1 + 0.25 * ( k / 2 );
            int x = qRound( COL_MURO + vx * dt );
            int y = qRound( FILA_GOLPE + vy * dt + 0.12 * dt * dt );
            if ( y < led->Filas() )
                led->Prender( y , x , ladrillo.lighter( 120 ) );
        }
    }
    led->Mostrar();
}

// ---- TRON: dos motos que aceleran y tratan de cortarse el camino (decoracion mientras se juega) ----
static const QColor COLOR_MOTO1( 255 , 140 , 30 );     // jugador 1: naranja
static const QColor COLOR_MOTO2( 40 , 220 , 255 );     // jugador 2: celeste

// Moto: la cabeza blanca y la estela detras, que se va apagando
static void DibujarMoto( PantallaLed *led , const int filas[] , const int columnas[] , int cantidad , const QColor &color )
{
    for ( int i = 0 ; i < cantidad ; i++ )
    {
        QColor c = color;
        if ( i == cantidad - 1 )
            c = QColor( 255 , 255 , 255 );
        else
            c.setAlpha( 255 * ( i + 1 ) / cantidad );
        led->Prender( filas[i] , columnas[i] , c );
    }
}

// Lugar de cada moto despues de recorrer "s" casilleros
static void LugarMoto1( int s , int &fila , int &columna )
{
    if ( s <= 32 ) { fila = 5;            columna = -2 + s; }   // va a la derecha
    else           { fila = 5 + s - 32;   columna = 30; }       // dobla para abajo
}
static void LugarMoto2( int s , int &fila , int &columna )
{
    if ( s <= 32 ) { fila = 10;           columna = 49 - s; }   // va a la izquierda
    else           { fila = 10 - s + 32;  columna = 17; }       // dobla para arriba
}

void AnimarMotos( PantallaLed *led , int cuadro )
{
    const int CICLO = 84;           // cuando las dos ya salieron de la pantalla, vuelven a empezar
    const int ESTELA = 12;
    int t = cuadro % CICLO;

    // Aceleran: el recorrido crece cada vez mas rapido
    int s = int( 0.006 * t * t + 0.25 * t );

    led->Limpiar();

    int filas[ESTELA] , columnas[ESTELA];
    for ( int i = 0 ; i < ESTELA ; i++ )
        LugarMoto1( s - ESTELA + 1 + i , filas[i] , columnas[i] );
    DibujarMoto( led , filas , columnas , ESTELA , COLOR_MOTO1 );

    for ( int i = 0 ; i < ESTELA ; i++ )
        LugarMoto2( s - ESTELA + 1 + i , filas[i] , columnas[i] );
    DibujarMoto( led , filas , columnas , ESTELA , COLOR_MOTO2 );

    led->Mostrar();
}

// Explosion: un anillo que crece y despues chispas que caen
static void Explosion( PantallaLed *led , int fila , int columna , int dt )
{
    if ( dt < 0 )
        return;

    if ( dt < 8 )
    {
        double radio = dt * 0.7;
        QColor color = ( dt < 3 ) ? QColor( 255 , 255 , 200 ) : ( dt < 6 ? QColor( 255 , 180 , 40 ) : QColor( 255 , 70 , 30 ) );
        for ( int a = 0 ; a < 16 ; a++ )
        {
            double angulo = a * M_PI / 8;
            led->Prender( fila + qRound( radio * qSin( angulo ) ) , columna + qRound( radio * qCos( angulo ) ) , color );
        }
        led->Prender( fila , columna , QColor( 255 , 255 , 255 ) );
    }
    else if ( dt < 22 )
    {
        double d = dt - 8;
        for ( int k = 0 ; k < 10 ; k++ )
        {
            double angulo = k * M_PI / 5 + 0.3;
            int f = qRound( fila + ( 5 + d * 0.3 ) * qSin( angulo ) * 0.8 + 0.06 * d * d );
            int c = qRound( columna + ( 5 + d * 0.3 ) * qCos( angulo ) );
            QColor color( 255 , 120 , 30 );
            color.setAlpha( 255 - int( d * 15 ) );
            led->Prender( f , c , color );
        }
    }
}

void AnimarTronResultado( PantallaLed *led , int cuadro , int ganador )
{
    const int CICLO = 45;
    const int FILA = 8;
    int t = cuadro % CICLO;

    led->Limpiar();

    if ( ganador == 0 )
    {
        // Empate: chocan de frente en el medio y explotan los dos
        int x = qMin( t , 15 );
        if ( t < 15 )
        {
            for ( int c = 0 ; c <= x ; c++ )
            {
                led->Prender( FILA , c , c == x ? QColor( 255 , 255 , 255 ) : COLOR_MOTO1 );
                led->Prender( FILA , 31 - c , c == x ? QColor( 255 , 255 , 255 ) : COLOR_MOTO2 );
            }
        }
        Explosion( led , FILA , 15 , t - 15 );
        Explosion( led , FILA , 16 , t - 17 );
    }
    else
    {
        // El ganador cruza dejando su estela. El que perdio baja y choca contra la estela.
        QColor colorGanador = ( ganador == 1 ) ? COLOR_MOTO1 : COLOR_MOTO2;
        QColor colorPerdedor = ( ganador == 1 ) ? COLOR_MOTO2 : COLOR_MOTO1;
        int recorrido = qMin( t * 2 , 40 );
        for ( int i = 0 ; i <= recorrido && i < 32 ; i++ )
        {
            int c = ( ganador == 1 ) ? i : 31 - i;
            led->Prender( FILA , c , i == recorrido ? QColor( 255 , 255 , 255 ) : colorGanador );
        }

        const int CHOQUE = 14;              // cuadro en que llega a la estela
        if ( t < CHOQUE )
        {
            int filaPerdedor = FILA - CHOQUE + t;
            for ( int f = 0 ; f <= filaPerdedor ; f++ )
                led->Prender( f , 16 , f == filaPerdedor ? QColor( 255 , 255 , 255 ) : colorPerdedor );
        }
        Explosion( led , FILA - 1 , 16 , t - CHOQUE );
    }
    led->Mostrar();
}
