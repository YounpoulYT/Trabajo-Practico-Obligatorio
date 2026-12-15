#include "pantallasconfondo.h"
#include <QPainter>
#include <QLinearGradient>

// Cuanto se oscurece la imagen (0 = nada, 255 = negro) para que se lean bien los textos
static const int OSCURECER = 70;

PantallasConFondo::PantallasConFondo( QWidget *parent )
    : QStackedWidget( parent )
{
    // Al cambiar de pagina hay que redibujar el fondo
    connect( this , &QStackedWidget::currentChanged , this , [this]() { update(); } );
}

void PantallasConFondo::PonerFondo( int pagina , const QString &archivo )
{
    if ( pagina >= m_archivos.size() )
        m_archivos.resize( pagina + 1 );
    m_archivos[ pagina ] = archivo;
    m_paginaCargada = -1;       // para que se vuelva a cargar
    update();
}

void PantallasConFondo::paintEvent( QPaintEvent * )
{
    QPainter pintor( this );
    int pagina = currentIndex();

    // Si cambio la pagina, se carga su imagen
    if ( pagina != m_paginaCargada )
    {
        m_paginaCargada = pagina;
        m_original = QPixmap();
        m_escalada = QPixmap();
        if ( pagina >= 0 && pagina < m_archivos.size() && !m_archivos[ pagina ].isEmpty() )
            m_original.load( m_archivos[ pagina ] );
    }

    if ( m_original.isNull() )
    {
        // Sin imagen: un degradado oscuro
        QLinearGradient degradado( 0 , 0 , 0 , height() );
        degradado.setColorAt( 0 , QColor( 25 , 22 , 45 ) );
        degradado.setColorAt( 1 , QColor( 5 , 5 , 12 ) );
        pintor.fillRect( rect() , degradado );
        return;
    }

    // Si cambio el tamaño de la ventana, se vuelve a escalar.
    // KeepAspectRatioByExpanding: la imagen tapa todo sin deformarse (lo que sobra se recorta).
    if ( m_escalada.size() != size() )
    {
        QPixmap grande = m_original.scaled( size() , Qt::KeepAspectRatioByExpanding , Qt::SmoothTransformation );
        m_escalada = grande.copy( ( grande.width() - width() ) / 2 , ( grande.height() - height() ) / 2 , width() , height() );
    }

    pintor.drawPixmap( 0 , 0 , m_escalada );
    pintor.fillRect( rect() , QColor( 0 , 0 , 0 , OSCURECER ) );
}
