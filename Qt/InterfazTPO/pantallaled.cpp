#include "pantallaled.h"
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QLinearGradient>

// Fuente de 5x7 para el marcador: cada fila es un numero de 5 bits (el bit 4 es la columna de la izquierda)
struct LetraLed
{
    QChar letra;
    unsigned char filas[7];
};

static const LetraLed FUENTE[] =
{
    { '0' , { 0x0E , 0x11 , 0x13 , 0x15 , 0x19 , 0x11 , 0x0E } },
    { '1' , { 0x04 , 0x0C , 0x04 , 0x04 , 0x04 , 0x04 , 0x0E } },
    { '2' , { 0x0E , 0x11 , 0x01 , 0x02 , 0x04 , 0x08 , 0x1F } },
    { '3' , { 0x1F , 0x02 , 0x04 , 0x02 , 0x01 , 0x11 , 0x0E } },
    { '4' , { 0x02 , 0x06 , 0x0A , 0x12 , 0x1F , 0x02 , 0x02 } },
    { '5' , { 0x1F , 0x10 , 0x1E , 0x01 , 0x01 , 0x11 , 0x0E } },
    { '6' , { 0x06 , 0x08 , 0x10 , 0x1E , 0x11 , 0x11 , 0x0E } },
    { '7' , { 0x1F , 0x01 , 0x02 , 0x04 , 0x08 , 0x08 , 0x08 } },
    { '8' , { 0x0E , 0x11 , 0x11 , 0x0E , 0x11 , 0x11 , 0x0E } },
    { '9' , { 0x0E , 0x11 , 0x11 , 0x0F , 0x01 , 0x02 , 0x0C } },
    { ':' , { 0x00 , 0x0C , 0x0C , 0x00 , 0x0C , 0x0C , 0x00 } },
    { '-' , { 0x00 , 0x00 , 0x00 , 0x1F , 0x00 , 0x00 , 0x00 } },
    { QChar( 0x2665 ) , { 0x00 , 0x0A , 0x1F , 0x1F , 0x0E , 0x04 , 0x00 } },     // corazon ♥
};

static const int ANCHO_LETRA = 6;          // 5 columnas de la letra + 1 de espacio

PantallaLed::PantallaLed( QWidget *parent )
    : QWidget( parent )
{
    m_leds.fill( 0 , m_filas * m_columnas );
}

void PantallaLed::Configurar( int filas , int columnas )
{
    m_filas = filas;
    m_columnas = columnas;
    m_leds.fill( 0 , m_filas * m_columnas );
    m_filaCursor = -1;
    updateGeometry();
    update();
}

void PantallaLed::PonerColor( const QColor &color )
{
    m_color = color;
    update();
}

void PantallaLed::Limpiar()
{
    m_leds.fill( 0 );
}

void PantallaLed::Prender( int fila , int columna , bool encendido )
{
    // Si esta fuera de la matriz no se hace nada (asi las animaciones no tienen que chequear)
    if ( fila < 0 || fila >= m_filas || columna < 0 || columna >= m_columnas )
        return;
    m_leds[ fila * m_columnas + columna ] = encendido ? m_color.rgba() : 0;
}

void PantallaLed::Prender( int fila , int columna , const QColor &color )
{
    if ( fila < 0 || fila >= m_filas || columna < 0 || columna >= m_columnas )
        return;
    m_leds[ fila * m_columnas + columna ] = color.rgba();
}

bool PantallaLed::Prendido( int fila , int columna ) const
{
    if ( fila < 0 || fila >= m_filas || columna < 0 || columna >= m_columnas )
        return false;
    return m_leds[ fila * m_columnas + columna ] != 0;
}

void PantallaLed::PonerCursor( int fila , int columna )
{
    m_filaCursor = fila;
    m_columnaCursor = columna;
}

void PantallaLed::Mostrar()
{
    update();       // Qt llama a paintEvent cuando puede
}

/***********************************************************************************************************************************
 *** MARCADOR
 **********************************************************************************************************************************/

void PantallaLed::ConfigurarMarcador( int caracteres )
{
    m_marcador = true;
    Configurar( 7 , caracteres * ANCHO_LETRA - 1 );
}

void PantallaLed::DibujarLetra( QChar letra , int columna )
{
    for ( const LetraLed &l : FUENTE )
    {
        if ( l.letra == letra )
        {
            for ( int f = 0 ; f < 7 ; f++ )
                for ( int c = 0 ; c < 5 ; c++ )
                    if ( l.filas[f] & ( 0x10 >> c ) )
                        Prender( f , columna + c );
            return;
        }
    }
    // Si no esta en la fuente (por ejemplo un espacio) queda vacia
}

// El texto se alinea a la derecha, como en los marcadores de verdad
void PantallaLed::MostrarTexto( const QString &texto )
{
    Limpiar();
    int caracteres = ( m_columnas + 1 ) / ANCHO_LETRA;
    int primera = caracteres - texto.size();

    for ( int i = 0 ; i < texto.size() ; i++ )
        DibujarLetra( texto[i] , ( primera + i ) * ANCHO_LETRA );
    Mostrar();
}

void PantallaLed::ConfigurarFlotante( int filas , int columnas )
{
    m_flotante = true;
    Configurar( filas , columnas );
}

/***********************************************************************************************************************************
 *** DIBUJO
 **********************************************************************************************************************************/

QSize PantallaLed::sizeHint() const
{
    return QSize( m_columnas * 16 , m_filas * 16 );
}

// Marco de pantalla de arcade: un borde gris con brillo, la pantalla negra
// con un resplandor del color del juego y lineas horizontales (como los monitores viejos)
void PantallaLed::DibujarMarco( QPainter &pintor , const QRectF &pantalla )
{
    QRectF marco = pantalla.adjusted( -14 , -14 , 14 , 14 );

    // Borde de afuera (como plastico del gabinete)
    QLinearGradient plastico( marco.topLeft() , marco.bottomLeft() );
    plastico.setColorAt( 0 , QColor( 70 , 70 , 82 ) );
    plastico.setColorAt( 1 , QColor( 18 , 18 , 24 ) );
    pintor.setPen( QPen( QColor( 0 , 0 , 0 , 160 ) , 2 ) );
    pintor.setBrush( plastico );
    pintor.drawRoundedRect( marco , 18 , 18 );

    // Pantalla
    QColor resplandor = m_color;
    resplandor.setAlpha( 150 );
    pintor.setPen( QPen( resplandor , 2 ) );
    pintor.setBrush( QColor( 6 , 6 , 12 , 235 ) );
    pintor.drawRoundedRect( pantalla.adjusted( -6 , -6 , 6 , 6 ) , 10 , 10 );
}

void PantallaLed::paintEvent( QPaintEvent * )
{
    QPainter pintor( this );
    pintor.setRenderHint( QPainter::Antialiasing );

    // Lugar que se deja para el marco (el marcador y el flotante no tienen)
    bool conMarco = !m_marcador && !m_flotante;
    double margen = conMarco ? 22 : 0;

    // Tamaño de cada LED: el mas grande que entre, manteniendo la forma de la matriz
    double lado = qMin( ( width() - 2 * margen ) / m_columnas , ( height() - 2 * margen ) / m_filas );
    if ( lado < 1 )
        return;
    double anchoTotal = lado * m_columnas;
    double altoTotal = lado * m_filas;
    QRectF pantalla( ( width() - anchoTotal ) / 2 , ( height() - altoTotal ) / 2 , anchoTotal , altoTotal );

    if ( conMarco )
        DibujarMarco( pintor , pantalla );

    double radio = lado * 0.38;
    pintor.setPen( Qt::NoPen );

    for ( int f = 0 ; f < m_filas ; f++ )
    {
        for ( int c = 0 ; c < m_columnas ; c++ )
        {
            QPointF centro( pantalla.left() + ( c + 0.5 ) * lado , pantalla.top() + ( f + 0.5 ) * lado );
            bool esCursor = ( f == m_filaCursor && c == m_columnaCursor );

            QRgb valor = m_leds[ f * m_columnas + c ];

            if ( esCursor || valor != 0 )
            {
                // LED prendido: un brillo alrededor y el centro mas claro
                QColor color = esCursor ? QColor( 255 , 255 , 255 ) : QColor::fromRgba( valor );
                QRadialGradient brillo( centro , radio * 1.6 );
                QColor halo = color;
                halo.setAlpha( color.alpha() * 90 / 255 );
                brillo.setColorAt( 0.0 , color.lighter( 150 ) );
                brillo.setColorAt( 0.45 , color );
                brillo.setColorAt( 0.6 , halo );
                brillo.setColorAt( 1.0 , Qt::transparent );
                pintor.setBrush( brillo );
                pintor.drawEllipse( centro , radio * 1.6 , radio * 1.6 );
            }
            else if ( !m_flotante )
            {
                // LED apagado: en la mini pantalla gris oscuro, en el marcador casi invisible
                pintor.setBrush( m_marcador ? QColor( 255 , 255 , 255 , 22 ) : QColor( 38 , 38 , 46 ) );
                pintor.drawEllipse( centro , radio , radio );
            }
        }
    }

    // Lineas de barrido encima de la pantalla (solo en la mini pantalla)
    if ( conMarco )
    {
        pintor.setPen( QColor( 0 , 0 , 0 , 45 ) );
        for ( double y = pantalla.top() - 6 ; y < pantalla.bottom() + 6 ; y += 3 )
            pintor.drawLine( QPointF( pantalla.left() - 6 , y ) , QPointF( pantalla.right() + 6 , y ) );
    }
}
