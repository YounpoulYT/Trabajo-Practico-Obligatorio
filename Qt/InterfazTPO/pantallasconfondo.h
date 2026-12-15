#ifndef PANTALLASCONFONDO_H
#define PANTALLASCONFONDO_H

#include <QStackedWidget>
#include <QPixmap>
#include <QVector>
#include <QString>

// Es el QStackedWidget de siempre (una pagina por pantalla), pero ademas dibuja
// una imagen de fondo distinta para cada pagina. Las paginas son transparentes,
// asi que lo que se dibuja aca se ve detras de los labels.
// En el diseñador es el QStackedWidget "pantallas" promovido a PantallasConFondo.
class PantallasConFondo : public QStackedWidget
{
    Q_OBJECT

public:
    explicit PantallasConFondo( QWidget *parent = nullptr );

    // Imagen de fondo de una pagina. Ej: PonerFondo( 3 , ":/fondos/viborita.jpg" )
    void PonerFondo( int pagina , const QString &archivo );

protected:
    void paintEvent( QPaintEvent *evento ) override;

private:
    QVector<QString> m_archivos;     // archivo de cada pagina ("" = sin imagen)

    // La imagen se achica UNA vez y se guarda, asi no se escala en cada dibujo
    int m_paginaCargada = -1;
    QPixmap m_original;
    QPixmap m_escalada;
};

#endif // PANTALLASCONFONDO_H
