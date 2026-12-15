#ifndef PANTALLALED_H
#define PANTALLALED_H

#include <QWidget>
#include <QVector>
#include <QColor>
#include <QString>

class QPainter;

// Widget que dibuja una matriz de LEDs (como la del arcade). Se usa de dos formas:
//  - Mini pantalla: una matriz con marco de pantalla de arcade, para las animaciones
//    de algunos juegos y para repetir los dibujos de Pintar.
//  - Marcador: numeros hechos con LEDs (como el puntaje arriba en los arcades viejos).
//  - Flotante: sin marco y sin LEDs apagados, los dibujos "flotan" sobre el fondo.
// Cada LED puede tener su propio color (por ejemplo, las dos motos del tron).
// En el diseñador es un QWidget "promovido" a PantallaLed.
class PantallaLed : public QWidget
{
    Q_OBJECT

public:
    explicit PantallaLed( QWidget *parent = nullptr );

    // Mini pantalla
    void Configurar( int filas , int columnas );        // tamaño de la matriz (borra todo)
    void PonerColor( const QColor &color );             // color de los LEDs prendidos
    void Limpiar();
    void Prender( int fila , int columna , bool encendido = true );     // con el color de PonerColor
    void Prender( int fila , int columna , const QColor &color );        // con otro color
    bool Prendido( int fila , int columna ) const;
    void PonerCursor( int fila , int columna );         // un LED blanco (con fila -1 no hay)
    void Mostrar();                                      // redibuja el widget

    // Marcador: queda de 7 filas y lugar para "caracteres" letras, sin marco
    void ConfigurarMarcador( int caracteres );
    void MostrarTexto( const QString &texto );           // numeros, ':' , '-' y corazones

    // Flotante: para las animaciones que pasan por encima del fondo
    void ConfigurarFlotante( int filas , int columnas );

    int Filas() const { return m_filas; }
    int Columnas() const { return m_columnas; }

    QSize sizeHint() const override;

protected:
    void paintEvent( QPaintEvent *evento ) override;

private:
    int m_filas = 8;
    int m_columnas = 32;
    QVector<QRgb> m_leds;                    // color de cada LED (0 = apagado), fila por fila
    QColor m_color = QColor( 255 , 70 , 40 );
    int m_filaCursor = -1;
    int m_columnaCursor = -1;
    bool m_marcador = false;                 // true: sin marco, LEDs apagados casi invisibles
    bool m_flotante = false;                 // true: sin marco y sin LEDs apagados

    void DibujarMarco( QPainter &pintor , const QRectF &pantalla );
    void DibujarLetra( QChar letra , int columna );
};

#endif // PANTALLALED_H
