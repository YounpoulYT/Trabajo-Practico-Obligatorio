#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QTimer>
#include <QVector>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onBotonConectarClicked();
    void onBotonActualizarClicked();
    void onBotonSimularClicked();
    void onErrorPuerto( QSerialPort::SerialPortError error );
    void onTimerAnimacion();                  // dibuja el siguiente cuadro de la animacion de la pantalla
    void onTimerRepeticion();                 // dibuja el siguiente trazo al repetir un dibujo
    void onBotonRepetirDibujoClicked();

private:
    // Pantallas de la interfaz: MISMO ORDEN que las paginas del QStackedWidget "pantallas"
    enum Pantalla { SIN_DATOS , INICIO , MENU , VIBORITA , RESULTADO ,
                    PONG , CARITAS , PINTAR , TRON , DUELO , CINCHADA ,
                    TATETI , MURO , FLAPPY , DINO , SIMON };

    // Estado de la partida que manda la placa (primer digito de la trama de cada juego).
    // De a uno: 1 gano, 2 perdio, 3 abandono, 4 record. De a dos: 1 gano J1, 2 gano J2, 3 empate.
    enum EstadoPartida { JUGANDO = 0 , GANO = 1 , PERDIO = 2 , ABANDONO = 3 , RECORD = 4 , PREPARANDO = 5 };
    enum EstadoDeADos  { GANO_J1 = 1 , GANO_J2 = 2 , EMPATE = 3 };

    Ui::MainWindow *ui;
    QSerialPort m_puerto;                     // el puerto serie, como uart0 en la placa
    QByteArray m_buffer;                      // lo que pide el profe para que no haya quilombo de comunicacion
    Pantalla m_pantalla = SIN_DATOS;          // estado de la maquina de Qt: la pantalla que se ve

    // Animaciones: un timer que cada 80 ms dibuja un cuadro nuevo en la pantalla que se ve
    QTimer m_timerAnimacion;
    int m_cuadro = 0;                         // contador de cuadros (las animaciones se calculan con esto)
    int m_opcionMenu = 1;                     // juego marcado en el menu (titila)
    int m_porcentaje1 = 0 , m_porcentaje2 = 0;
    int m_posicionCinchada = 0;
    bool m_dueloYa = false;                   // ya aparecio la senal del duelo
    bool m_festejo = false;                   // en el resultado: fuegos artificiales o carita triste
    // Animacion del resultado: el duelo y el tron muestran como termino (en una pantalla de 16 x 32)
    enum AnimacionResultado { FESTEJO_COMUN , DISPARO_DUELO , CHOQUE_TRON };
    AnimacionResultado m_animacionResultado = FESTEJO_COMUN;
    int m_ganador = 0;                        // 1, 2 o 0 (empate) para el duelo y el tron

    // Pintar: cada trazo que manda la placa (#L a ff cc$) se guarda para despues repetir el dibujo
    struct TrazoDibujo
    {
        bool pintar;                          // true pinto, false borro
        int fila;
        int columna;
    };
    QVector<TrazoDibujo> m_trazos;
    QTimer m_timerRepeticion;
    int m_pasoRepeticion = 0;                 // proximo trazo a dibujar al repetir
    bool m_dibujoTerminado = false;

    void LeerDatos();                         // junta lo que llega y separa las tramas completas
    void ProcesarTrama( QByteArray trama );   // interpreta UNA trama (sin # ni $) y decide la pantalla

    // Maquina de estados de Qt
    void CambiarPantalla( Pantalla nueva );

    // Una funcion por juego: reciben la trama ya validada (letra + digitos)
    void MostrarMenu( int opcion );
    void MostrarViborita( int estado , int puntaje , int manzanas , int tiempo );
    void MostrarPong( const QByteArray &t );
    void MostrarCaritas( const QByteArray &t );
    void MostrarPintar( const QByteArray &t );
    void MostrarTron( const QByteArray &t );
    void MostrarDuelo( const QByteArray &t );
    void MostrarCinchada( const QByteArray &t );
    void MostrarTateti( const QByteArray &t );
    void MostrarMuro( const QByteArray &t );
    void MostrarFlappy( const QByteArray &t );
    void MostrarDino( const QByteArray &t );
    void MostrarSimon( const QByteArray &t );

    // Pintar
    void EmpezarDibujoNuevo();
    void AgregarTrazo( bool pintar , int fila , int columna );
    void RepetirDibujo();

    // Pantalla de resultado (comun a todos los juegos)
    void MostrarResultadoSolo( const QString &juego , int estado , const QString &resumen );
    void MostrarResultadoDeADos( const QString &juego , int estado , const QString &resumen );
    void PonerResultado( const QString &juego , const QString &titulo , const QString &color , const QString &resumen );

    // Auxiliares
    void LlenarPuertos();
    bool SonDigitos( QByteArray texto );
    int Numero( const QByteArray &trama , int desde , int cantidad );
    QString FormatoTiempo( int segundos );
    QString Ceros( int numero , int cifras );          // 45 con 3 cifras -> "045"
    QString TiempoMarcador( int segundos );             // 87 -> "01:27"
    void ConfigurarMarcadores();
    void ConfigurarFondos();
    void PonerSombras();
    void AnimarValor( QWidget *barra , int valor );    // mueve una barra o slider de a poco
};
#endif // MAINWINDOW_H
