#include <QSerialPortInfo>
#include <QLabel>
#include <QPropertyAnimation>
#include <QGraphicsDropShadowEffect>
#include <QtMath>
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "animaciones.h"

// Estilos de los cuadros del menu: normal y el juego marcado (el borde se cambia en la animacion)
static const char *ESTILO_JUEGO =
    "font-size: 15pt; color: white; background: rgba(0,0,0,160); border: 2px solid #777777;"
    "border-radius: 10px; padding: 8px;";
static const QString ESTILO_JUEGO_MARCADO =
    "font-size: 17pt; font-weight: bold; color: #ffe080; background: rgba(90,60,0,200);"
    "border: 4px solid %1; border-radius: 10px; padding: 8px;";

// Estilo de las casillas del ta-te-ti (%1 = color de la letra)
static const QString ESTILO_CASILLA =
    "font-size: 44pt; font-weight: bold; color: %1; background: rgba(0,0,0,170);"
    "border: 3px solid #ff60b0; border-radius: 10px;";

// Cantidad de juegos del menu (igual que CANTIDAD_JUEGOS en la placa)
static const int CANTIDAD_JUEGOS = 14;      // el 13 y el 14 son pruebas (servo y botones)

// Animaciones: un cuadro cada 80 ms (12 cuadros por segundo)
static const int MS_POR_CUADRO = 80;

// Tamaño de la matriz del arcade (para el lienzo de Pintar)
static const int FILAS_MATRIZ = 16;
static const int COLUMNAS_MATRIZ = 32;

// La repeticion de un dibujo dura mas o menos 6 segundos, sin importar cuantos trazos tenga
static const int MS_REPETICION = 6000;


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Botones
    connect( ui->botonConectar , &QPushButton::clicked , this , &MainWindow::onBotonConectarClicked );
    connect( ui->botonActualizar , &QPushButton::clicked , this , &MainWindow::onBotonActualizarClicked );
    connect( ui->botonSimular , &QPushButton::clicked , this , &MainWindow::onBotonSimularClicked );
    connect( ui->lineaPrueba , &QLineEdit::returnPressed , this , &MainWindow::onBotonSimularClicked );

    // Puerto serie: cuando llegan datos y cuando hay un error (por ejemplo, se desenchufa la placa)
    connect( &m_puerto , &QSerialPort::readyRead , this , &MainWindow::LeerDatos );
    connect( &m_puerto , &QSerialPort::errorOccurred , this , &MainWindow::onErrorPuerto );

    // El registro de tramas guarda solo las ultimas 100 lineas (llegan 2 por segundo)
    ui->textoRecibido->setMaximumBlockCount( 100 );

    // El registro de tramas y el simulador se ven solo si se tilda "Depuracion"
    ui->grupoDepuracion->setVisible( false );
    connect( ui->checkDepuracion , &QCheckBox::toggled , ui->grupoDepuracion , &QWidget::setVisible );

    // Mini pantallas: color de los LEDs (el mismo que el titulo de su pantalla)
    ui->ledInicio->PonerColor( QColor( 255 , 70 , 40 ) );
    ui->ledCaritas->PonerColor( QColor( 255 , 150 , 30 ) );
    ui->ledCinchada->PonerColor( QColor( 120 , 220 , 80 ) );
    ui->ledDuelo->PonerColor( QColor( 255 , 200 , 60 ) );
    ui->ledDuelo->Configurar( FILAS_MATRIZ , COLUMNAS_MATRIZ );     // igual que el arcade

    // Animaciones flotantes (sin marco) encima del fondo
    ui->ledAnimViborita->ConfigurarFlotante( 14 , 48 );
    ui->ledAnimMuro->ConfigurarFlotante( 16 , 48 );
    ui->ledAnimTron->ConfigurarFlotante( 16 , 48 );

    ConfigurarMarcadores();
    ConfigurarFondos();
    PonerSombras();

    // El lienzo de Pintar es del tamaño de la matriz del arcade, y rojo como ella
    ui->ledLienzo->Configurar( FILAS_MATRIZ , COLUMNAS_MATRIZ );
    ui->ledLienzo->PonerColor( QColor( 255 , 50 , 40 ) );
    ui->botonRepetirDibujo->setVisible( false );
    connect( ui->botonRepetirDibujo , &QPushButton::clicked , this , &MainWindow::onBotonRepetirDibujoClicked );
    connect( &m_timerRepeticion , &QTimer::timeout , this , &MainWindow::onTimerRepeticion );

    // Timer de las animaciones: corre siempre, y cada vez anima solo la pantalla que se ve
    connect( &m_timerAnimacion , &QTimer::timeout , this , &MainWindow::onTimerAnimacion );
    m_timerAnimacion.start( MS_POR_CUADRO );

    LlenarPuertos();
    MostrarMenu( 1 );
    MostrarTateti( "X01000000000" );       // tablero vacio, para que las casillas tengan su estilo
    CambiarPantalla( SIN_DATOS );
}

MainWindow::~MainWindow()
{
    delete ui;
}

/***********************************************************************************************************************************
 *** CONEXION
 **********************************************************************************************************************************/

// Llena el combo con los puertos COM que ve Windows
void MainWindow::LlenarPuertos()
{
    ui->comboPuertos->clear();
    for ( const QSerialPortInfo &info : QSerialPortInfo::availablePorts() )
    {
        // Se muestra "COM5 - USB Serial Device" pero se guarda solo "COM5" para abrirlo
        ui->comboPuertos->addItem( info.portName() + " - " + info.description() , info.portName() );
    }
}

void MainWindow::onBotonActualizarClicked()
{
    LlenarPuertos();
}

void MainWindow::onBotonConectarClicked()
{
    // Si ya estaba conectado, el boton sirve para desconectar
    if ( m_puerto.isOpen() )
    {
        m_puerto.close();
        ui->botonConectar->setText( "Conectar" );
        ui->labelConexion->setText( "Desconectado" );
        CambiarPantalla( SIN_DATOS );
        return;
    }

    // Configurar el puerto igual que la UART de la placa: 9600, 8, N, 1
    m_puerto.setPortName( ui->comboPuertos->currentData().toString() );   // el COM elegido en el combo
    m_puerto.setBaudRate( QSerialPort::Baud9600 );
    m_puerto.setDataBits( QSerialPort::Data8 );
    m_puerto.setParity( QSerialPort::NoParity );
    m_puerto.setStopBits( QSerialPort::OneStop );

    // Abrir el puerto solo para leer
    if ( m_puerto.open( QIODevice::ReadOnly ) )
    {
        m_buffer.clear();
        ui->botonConectar->setText( "Desconectar" );
        ui->labelConexion->setText( "Conectado a " + m_puerto.portName() + ", esperando datos..." );
    }
    else
        ui->labelConexion->setText( "No se pudo abrir: " + m_puerto.errorString() );
}

// Si se desenchufa la placa con el puerto abierto, Qt avisa con un ResourceError
void MainWindow::onErrorPuerto( QSerialPort::SerialPortError error )
{
    if ( error == QSerialPort::ResourceError && m_puerto.isOpen() )
    {
        m_puerto.close();
        ui->botonConectar->setText( "Conectar" );
        ui->labelConexion->setText( "Se perdió la conexión con la placa" );
        CambiarPantalla( SIN_DATOS );
    }
}

/***********************************************************************************************************************************
 *** RECEPCION DE TRAMAS
 **********************************************************************************************************************************/

void MainWindow::LeerDatos()
{

    //Agregamos al buffer
    m_buffer.append( m_puerto.readAll() );

    while ( true )
    {
        int fin = m_buffer.indexOf( '$' );              // buscar el primer $
        if ( fin < 0 )
            break;                                      // no hay $: la trama no termino de llegar, esperar

        int inicio = m_buffer.lastIndexOf( '#' , fin ); // el # mas cercano ANTES de ese $
        if ( inicio < 0 )
        {
            m_buffer.remove( 0 , fin + 1 );             // hay $ pero ningún # entonces no esta completa
            continue;
        }

        // Lo que está entre # y $ (sin incluirlos)
        QByteArray trama = m_buffer.mid( inicio + 1 , fin - inicio - 1 );

        m_buffer.remove( 0 , fin + 1 );                 // sacar del buffer todo hasta el $ inclusive
        ProcesarTrama( trama );
    }

    // Si se acumula basura sin ningun $ (por ejemplo, otra velocidad), se descarta
    if ( m_buffer.size() > 200 )
        m_buffer.clear();
}

// Devuelve true si todos los caracteres son del '0' al '9'
bool MainWindow::SonDigitos( QByteArray texto )
{
    for ( char c : texto )
    {
        if ( c < '0' || c > '9' )
            return false;
    }
    return true;
}

// Lee "cantidad" digitos de la trama a partir de la posicion "desde" y los pasa a numero
int MainWindow::Numero( const QByteArray &trama , int desde , int cantidad )
{
    return trama.mid( desde , cantidad ).toInt();
}

void MainWindow::ProcesarTrama( QByteArray trama )
{
    if ( trama.size() < 1 )
        return;                         // trama vacía: ignorar

    char tipo = trama[0];
    QByteArray datos = trama.mid( 1 );  // todo lo que viene despues de la letra
    bool valida = true;                 // queda en true si la trama se pudo interpretar

    // Si los datos no son todos numeros, la trama esta mal formada: se descarta
    if ( !SonDigitos( datos ) )
        tipo = '?';

    // Cada tipo tiene un largo fijo (letra + digitos). Si no coincide, se descarta.
    // La tabla completa esta en CONEXIONES.txt
    switch ( tipo )
    {
        case 'M':   // menu: #M00$ = PRESS TO START, #M01$..#M14$ = juego marcado
            if ( trama.size() == 3 && Numero( trama , 1 , 2 ) <= CANTIDAD_JUEGOS )
            {
                int opcion = Numero( trama , 1 , 2 );
                if ( opcion == 0 )
                    CambiarPantalla( INICIO );
                else
                {
                    MostrarMenu( opcion );
                    CambiarPantalla( MENU );
                }
            }
            else
                valida = false;
            break;

        case 'S':   // viborita: #S e ppp mmm ttt $
            if ( trama.size() == 11 && trama[1] - '0' <= RECORD )
                MostrarViborita( trama[1] - '0' , Numero( trama , 2 , 3 ) , Numero( trama , 5 , 3 ) , Numero( trama , 8 , 3 ) );
            else
                valida = false;
            break;

        case 'P':   if ( trama.size() == 8 )  MostrarPong( trama );     else valida = false;   break;
        case 'C':   if ( trama.size() == 11 ) MostrarCaritas( trama );  else valida = false;   break;
        case 'D':   if ( trama.size() == 5 )  MostrarPintar( trama );   else valida = false;   break;
        case 'L':   // un trazo de Pintar: #L a ff cc$ (a: 1 pinto / 0 borro, fila, columna)
            if ( trama.size() == 6 && trama[1] <= '1' && Numero( trama , 2 , 2 ) < FILAS_MATRIZ && Numero( trama , 4 , 2 ) < COLUMNAS_MATRIZ )
                AgregarTrazo( trama[1] == '1' , Numero( trama , 2 , 2 ) , Numero( trama , 4 , 2 ) );
            else
                valida = false;
            break;
        case 'T':   if ( trama.size() == 5 )  MostrarTron( trama );     else valida = false;   break;
        case 'U':   if ( trama.size() == 3 )  MostrarDuelo( trama );    else valida = false;   break;
        case 'G':   if ( trama.size() == 7 )  MostrarCinchada( trama ); else valida = false;   break;
        case 'X':   if ( trama.size() == 12 ) MostrarTateti( trama );   else valida = false;   break;
        case 'R':   if ( trama.size() == 12 ) MostrarMuro( trama );     else valida = false;   break;
        case 'F':   if ( trama.size() == 11 ) MostrarFlappy( trama );   else valida = false;   break;
        case 'N':   if ( trama.size() == 11 ) MostrarDino( trama );     else valida = false;   break;
        case 'I':   if ( trama.size() == 9 )  MostrarSimon( trama );    else valida = false;   break;

        default:    // tipo desconocido o datos que no son numeros
            valida = false;
            break;
    }

    // Registro de depuracion: se anota cada trama y si se descarto
    if ( valida )
    {
        ui->textoRecibido->appendPlainText( "#" + QString( trama ) + "$" );
        if ( m_puerto.isOpen() )
            ui->labelConexion->setText( "Conectado a " + m_puerto.portName() );
    }
    else
        ui->textoRecibido->appendPlainText( "#" + QString( trama ) + "$   <- descartada" );
}

/***********************************************************************************************************************************
 *** MAQUINA DE ESTADOS DE QT
 * El estado es la pantalla que se ve. Qt no decide nada: sigue a la placa.
 *   #M00$                   -> INICIO
 *   #M01$ .. #M12$          -> MENU
 *   trama de un juego, jugando o preparando (estado 0 o 5) -> la pantalla de ese juego
 *   trama de un juego que termino (otro estado)            -> RESULTADO
 *   desconectado            -> SIN_DATOS
 **********************************************************************************************************************************/

void MainWindow::CambiarPantalla( Pantalla nueva )
{
    // Si se sale de Pintar mientras se repetia el dibujo, se corta la repeticion
    if ( nueva != PINTAR )
        m_timerRepeticion.stop();

    m_pantalla = nueva;
    ui->pantallas->setCurrentIndex( nueva );   // el enum tiene el mismo orden que las paginas
}

// Resalta el juego marcado en el menu
void MainWindow::MostrarMenu( int opcion )
{
    QLabel *juegos[CANTIDAD_JUEGOS] = { ui->labelJuego1 , ui->labelJuego2 , ui->labelJuego3 , ui->labelJuego4 ,
                                        ui->labelJuego5 , ui->labelJuego6 , ui->labelJuego7 , ui->labelJuego8 ,
                                        ui->labelJuego9 , ui->labelJuego10 , ui->labelJuego11 , ui->labelJuego12 ,
                                        ui->labelJuego13 , ui->labelJuego14 };

    m_opcionMenu = opcion;

    for ( int i = 0 ; i < CANTIDAD_JUEGOS ; i++ )
    {
        if ( i == opcion - 1 )
            juegos[i]->setStyleSheet( ESTILO_JUEGO_MARCADO.arg( "#ffc000" ) );
        else
            juegos[i]->setStyleSheet( ESTILO_JUEGO );
    }
}

// ---- 1 VIBORITA ----
void MainWindow::MostrarViborita( int estado , int puntaje , int manzanas , int tiempo )
{
    ui->ledVivPuntaje->MostrarTexto( Ceros( puntaje , 3 ) );
    ui->ledVivManzanas->MostrarTexto( Ceros( manzanas , 3 ) );
    ui->ledVivTiempo->MostrarTexto( TiempoMarcador( tiempo ) );

    if ( estado == JUGANDO )
        CambiarPantalla( VIBORITA );
    else
        MostrarResultadoSolo( "Viborita" , estado ,
                              QString( "Puntaje: %1     Manzanas: %2     Tiempo: %3" )
                                  .arg( puntaje ).arg( manzanas ).arg( FormatoTiempo( tiempo ) ) );
}

// ---- 2 PONG: #P e v a b ttt$ ----
void MainWindow::MostrarPong( const QByteArray &t )
{
    int estado = t[1] - '0';
    int nivel = t[2] - '0';
    int puntos1 = t[3] - '0';
    int puntos2 = t[4] - '0';
    int tiempo = Numero( t , 5 , 3 );

    ui->ledPongJ1->MostrarTexto( QString::number( puntos1 ) );
    ui->ledPongJ2->MostrarTexto( QString::number( puntos2 ) );
    ui->ledPongNivel->MostrarTexto( QString::number( nivel ) );
    ui->ledPongTiempo->MostrarTexto( TiempoMarcador( tiempo ) );

    if ( estado == JUGANDO )
        CambiarPantalla( PONG );
    else
        MostrarResultadoDeADos( "Pong" , estado ,
                                QString( "%1 a %2     Tiempo: %3" ).arg( puntos1 ).arg( puntos2 ).arg( FormatoTiempo( tiempo ) ) );
}

// ---- 3 CARITAS: #C e aaa bbb ttt$ ----
void MainWindow::MostrarCaritas( const QByteArray &t )
{
    int estado = t[1] - '0';
    int porcentaje1 = Numero( t , 2 , 3 );
    int porcentaje2 = Numero( t , 5 , 3 );
    int tiempo = Numero( t , 8 , 3 );

    AnimarValor( ui->barraCaritas1 , porcentaje1 );
    AnimarValor( ui->barraCaritas2 , porcentaje2 );
    m_porcentaje1 = porcentaje1;
    m_porcentaje2 = porcentaje2;
    ui->labelCaritasTiempo->setText( "Tiempo " + FormatoTiempo( tiempo ) );

    if ( estado == PREPARANDO || estado == JUGANDO )
    {
        ui->labelCaritasEstado->setText( estado == PREPARANDO ? "¡Preparados! 3, 2, 1..." : "¡A apretar lo más rápido posible!" );
        CambiarPantalla( CARITAS );
    }
    else
        MostrarResultadoDeADos( "Caritas" , estado ,
                                QString( "Jugador 1: %1%     Jugador 2: %2%     Tiempo: %3" )
                                    .arg( porcentaje1 ).arg( porcentaje2 ).arg( FormatoTiempo( tiempo ) ) );
}

// ---- 4 PINTAR: #D e ttt$  (e: 0 dibujando, 1 termino) ----
// Mientras se dibuja, cada trazo llega aparte en una trama #L$ (ver AgregarTrazo).
// Cuando la placa avisa que termino, Qt repite el dibujo trazo por trazo.
void MainWindow::MostrarPintar( const QByteArray &t )
{
    int estado = t[1] - '0';

    // Si se viene de otra pantalla es un dibujo nuevo
    if ( m_pantalla != PINTAR )
        EmpezarDibujoNuevo();

    ui->labelPintarTiempo->setText( "Tiempo " + FormatoTiempo( Numero( t , 2 , 3 ) ) );

    // La placa manda "termino" varias veces (2 por segundo): se repite solo con la primera
    if ( estado == GANO && !m_dibujoTerminado )
    {
        m_dibujoTerminado = true;
        RepetirDibujo();
    }

    CambiarPantalla( PINTAR );
}

// Borra el lienzo y la lista de trazos
void MainWindow::EmpezarDibujoNuevo()
{
    m_timerRepeticion.stop();
    m_trazos.clear();
    m_dibujoTerminado = false;
    ui->ledLienzo->Limpiar();
    ui->ledLienzo->PonerCursor( -1 , -1 );
    ui->ledLienzo->Mostrar();
    ui->botonRepetirDibujo->setVisible( false );
    ui->labelPintarEstado->setText( "Dibujá en la matriz" );
}

// Llega un trazo: se dibuja en el lienzo en el momento y se guarda para la repeticion
void MainWindow::AgregarTrazo( bool pintar , int fila , int columna )
{
    if ( m_pantalla != PINTAR )
    {
        EmpezarDibujoNuevo();
        CambiarPantalla( PINTAR );
    }

    m_trazos.append( { pintar , fila , columna } );
    ui->ledLienzo->Prender( fila , columna , pintar );
    ui->ledLienzo->Mostrar();
}

// Arranca la repeticion del dibujo desde el lienzo vacio
void MainWindow::RepetirDibujo()
{
    if ( m_trazos.isEmpty() )
    {
        ui->labelPintarEstado->setText( "No dibujaste nada :(" );
        return;
    }

    ui->labelPintarEstado->setText( "Así lo dibujaste..." );
    ui->botonRepetirDibujo->setVisible( false );
    ui->ledLienzo->Limpiar();
    ui->ledLienzo->Mostrar();

    // Cuantos mas trazos, mas rapido, para que siempre dure mas o menos lo mismo
    m_pasoRepeticion = 0;
    m_timerRepeticion.start( qBound( 25 , MS_REPETICION / int( m_trazos.size() ) , 200 ) );
}

// Cada vez que vence el timer se dibuja un trazo mas, con el lapiz (cursor blanco) encima
void MainWindow::onTimerRepeticion()
{
    if ( m_pasoRepeticion >= m_trazos.size() )
    {
        // Termino: se saca el lapiz y aparece el boton para verlo de nuevo
        m_timerRepeticion.stop();
        ui->ledLienzo->PonerCursor( -1 , -1 );
        ui->ledLienzo->Mostrar();
        ui->labelPintarEstado->setText( "¡Listo! Este es tu dibujo" );
        ui->botonRepetirDibujo->setVisible( true );
        return;
    }

    const TrazoDibujo &trazo = m_trazos[ m_pasoRepeticion ];
    ui->ledLienzo->Prender( trazo.fila , trazo.columna , trazo.pintar );
    ui->ledLienzo->PonerCursor( trazo.fila , trazo.columna );
    ui->ledLienzo->Mostrar();
    m_pasoRepeticion++;
}

void MainWindow::onBotonRepetirDibujoClicked()
{
    RepetirDibujo();
}

// ---- 5 TRON: #T e ttt$ ----
void MainWindow::MostrarTron( const QByteArray &t )
{
    int estado = t[1] - '0';
    int tiempo = Numero( t , 2 , 3 );

    ui->ledTronTiempo->MostrarTexto( TiempoMarcador( tiempo ) );

    if ( estado == PREPARANDO || estado == JUGANDO )
    {
        ui->labelTronEstado->setText( estado == PREPARANDO ? "¡Preparados! 3, 2, 1..." : "¡A correr!" );
        CambiarPantalla( TRON );
    }
    else
    {
        m_animacionResultado = CHOQUE_TRON;        // el que perdio explota en el resultado
        m_ganador = ( estado == EMPATE ) ? 0 : estado;
        MostrarResultadoDeADos( "Tron" , estado , "Duraron " + FormatoTiempo( tiempo ) );
    }
}

// ---- 6 DUELO: #U e f$ ----
void MainWindow::MostrarDuelo( const QByteArray &t )
{
    int estado = t[1] - '0';
    bool salidaEnFalso = ( t[2] == '1' );

    m_dueloYa = ( estado == JUGANDO );

    if ( estado == PREPARANDO )
    {
        ui->labelDueloEstado->setText( "Esperá la señal..." );
        ui->labelDueloEstado->setStyleSheet( "font-size: 34pt; font-weight: bold; color: #cccccc;" );
        CambiarPantalla( DUELO );
    }
    else if ( estado == JUGANDO )
    {
        ui->labelDueloEstado->setText( "¡YA! ¡Apretá!" );
        ui->labelDueloEstado->setStyleSheet( "font-size: 40pt; font-weight: bold; color: #ff4040;" );
        CambiarPantalla( DUELO );
    }
    else
    {
        // Si hubo salida en falso, el que perdio es el otro
        QString resumen;
        if ( salidaEnFalso )
            resumen = QString( "El jugador %1 apretó antes de la señal" ).arg( estado == GANO_J1 ? 2 : 1 );
        else
            resumen = "¡Fue el más rápido!";
        m_animacionResultado = DISPARO_DUELO;      // para dibujar el disparo en el resultado
        m_ganador = estado;
        MostrarResultadoDeADos( "Duelo" , estado , resumen );
    }
}

// ---- 7 CINCHADA: #G e pp ttt$  (pp = posicion del nudo + 12) ----
void MainWindow::MostrarCinchada( const QByteArray &t )
{
    int estado = t[1] - '0';
    int posicion = Numero( t , 2 , 2 ) - 12;
    int tiempo = Numero( t , 4 , 3 );

    m_posicionCinchada = posicion;      // la soga se dibuja en la animacion
    ui->labelCinchadaTiempo->setText( "Tiempo " + FormatoTiempo( tiempo ) );

    if ( estado == PREPARANDO || estado == JUGANDO )
    {
        ui->labelCinchadaEstado->setText( estado == PREPARANDO ? "¡Preparados! 3, 2, 1..." : "¡Tiren!" );
        CambiarPantalla( CINCHADA );
    }
    else
        MostrarResultadoDeADos( "Cinchada" , estado , "Tiempo: " + FormatoTiempo( tiempo ) );
}

// ---- 8 TA-TE-TI: #X e j ccccccccc$ ----
void MainWindow::MostrarTateti( const QByteArray &t )
{
    int estado = t[1] - '0';
    int turno = t[2] - '0';

    QLabel *casillas[9] = { ui->labelCasilla0 , ui->labelCasilla1 , ui->labelCasilla2 ,
                            ui->labelCasilla3 , ui->labelCasilla4 , ui->labelCasilla5 ,
                            ui->labelCasilla6 , ui->labelCasilla7 , ui->labelCasilla8 };

    for ( int i = 0 ; i < 9 ; i++ )
    {
        char casilla = t[3 + i];
        if ( casilla == '1' )
        {
            casillas[i]->setText( "X" );
            casillas[i]->setStyleSheet( ESTILO_CASILLA.arg( "#ff5050" ) );
        }
        else if ( casilla == '2' )
        {
            casillas[i]->setText( "O" );
            casillas[i]->setStyleSheet( ESTILO_CASILLA.arg( "#50a0ff" ) );
        }
        else
        {
            casillas[i]->setText( "" );
            casillas[i]->setStyleSheet( ESTILO_CASILLA.arg( "white" ) );
        }
    }

    if ( estado == JUGANDO )
    {
        ui->labelTatetiTurno->setText( turno == 1 ? "Turno: Jugador 1 (X)" : "Turno: Jugador 2 (O)" );
        CambiarPantalla( TATETI );
    }
    else
        MostrarResultadoDeADos( "Ta-te-ti" , estado , estado == EMPATE ? "Se llenó el tablero" : "¡Tres en línea!" );
}

// ---- 9 ROMPE MURO: #R e lll v rrr ttt$ ----
void MainWindow::MostrarMuro( const QByteArray &t )
{
    int estado = t[1] - '0';
    int ladrillos = Numero( t , 2 , 3 );
    int vidas = t[5] - '0';
    int record = Numero( t , 6 , 3 );
    int tiempo = Numero( t , 9 , 3 );

    ui->ledMuroLadrillos->MostrarTexto( Ceros( ladrillos , 3 ) );
    ui->ledMuroVidas->MostrarTexto( QString( QChar( 0x2665 ) ).repeated( qMin( vidas , 3 ) ) );    // corazones
    ui->ledMuroRecord->MostrarTexto( Ceros( record , 3 ) );
    ui->ledMuroTiempo->MostrarTexto( TiempoMarcador( tiempo ) );

    if ( estado == JUGANDO )
        CambiarPantalla( MURO );
    else
        MostrarResultadoSolo( "Rompe muro" , estado ,
                              QString( "Ladrillos: %1     Récord: %2     Tiempo: %3" )
                                  .arg( ladrillos ).arg( record ).arg( FormatoTiempo( tiempo ) ) );
}

// ---- 10 FLAPPY: #F e ppp rrr ttt$ ----
void MainWindow::MostrarFlappy( const QByteArray &t )
{
    int estado = t[1] - '0';
    int puntos = Numero( t , 2 , 3 );
    int record = Numero( t , 5 , 3 );
    int tiempo = Numero( t , 8 , 3 );

    ui->ledFlappyPuntos->MostrarTexto( Ceros( puntos , 3 ) );
    ui->ledFlappyRecord->MostrarTexto( Ceros( record , 3 ) );
    ui->ledFlappyTiempo->MostrarTexto( TiempoMarcador( tiempo ) );

    if ( estado == PREPARANDO || estado == JUGANDO )
    {
        ui->labelFlappyEstado->setText( estado == PREPARANDO ? "Apretá un botón para empezar" : "¡Aleteá con los botones!" );
        CambiarPantalla( FLAPPY );
    }
    else
        MostrarResultadoSolo( "Flappy" , estado ,
                              QString( "Tubos: %1     Récord: %2     Tiempo: %3" )
                                  .arg( puntos ).arg( record ).arg( FormatoTiempo( tiempo ) ) );
}

// ---- 11 DINO: #N e ppp rrr ttt$ ----
void MainWindow::MostrarDino( const QByteArray &t )
{
    int estado = t[1] - '0';
    int puntos = Numero( t , 2 , 3 );
    int record = Numero( t , 5 , 3 );
    int tiempo = Numero( t , 8 , 3 );

    ui->ledDinoPuntos->MostrarTexto( Ceros( puntos , 3 ) );
    ui->ledDinoRecord->MostrarTexto( Ceros( record , 3 ) );
    ui->ledDinoTiempo->MostrarTexto( TiempoMarcador( tiempo ) );

    if ( estado == JUGANDO )
        CambiarPantalla( DINO );
    else
        MostrarResultadoSolo( "Dino" , estado ,
                              QString( "Cactus: %1     Récord: %2     Tiempo: %3" )
                                  .arg( puntos ).arg( record ).arg( FormatoTiempo( tiempo ) ) );
}

// ---- 12 SIMON DICE: #I e f ppp rrr$ ----
void MainWindow::MostrarSimon( const QByteArray &t )
{
    int estado = t[1] - '0';
    bool turnoJugador = ( t[2] == '1' );
    int puntos = Numero( t , 3 , 3 );
    int record = Numero( t , 6 , 3 );

    ui->ledSimonPuntos->MostrarTexto( Ceros( puntos , 2 ) );
    ui->ledSimonRecord->MostrarTexto( Ceros( record , 2 ) );

    if ( estado == JUGANDO )
    {
        if ( turnoJugador )
        {
            ui->labelSimonFase->setText( "¡Tu turno! Repetí con el joystick" );
            ui->labelSimonFase->setStyleSheet( "font-size: 30pt; font-weight: bold; color: #60ff60;" );
        }
        else
        {
            ui->labelSimonFase->setText( "Mirá la secuencia..." );
            ui->labelSimonFase->setStyleSheet( "font-size: 30pt; font-weight: bold; color: #b080ff;" );
        }
        CambiarPantalla( SIMON );
    }
    else
        MostrarResultadoSolo( "Simón dice" , estado ,
                              QString( "Nivel: %1     Récord: %2" ).arg( puntos ).arg( record ) );
}

/***********************************************************************************************************************************
 *** PANTALLA DE RESULTADO (comun a todos los juegos)
 **********************************************************************************************************************************/

void MainWindow::PonerResultado( const QString &juego , const QString &titulo , const QString &color , const QString &resumen )
{
    // Fuegos artificiales si se gano (de a dos siempre gana alguien), carita triste si no
    m_festejo = ( titulo != "Perdiste" && titulo != "Partida abandonada" && titulo != "¡Empate!" );
    ui->ledResultado->PonerColor( m_festejo ? QColor( 255 , 200 , 40 ) : QColor( 120 , 160 , 255 ) );

    // El duelo y el tron muestran como termino en una pantalla como la del arcade (16 x 32);
    // los demas, fuegos artificiales o la carita triste en una de 8 x 32
    if ( juego != "Duelo" && juego != "Tron" )
        m_animacionResultado = FESTEJO_COMUN;
    int filas = ( m_animacionResultado != FESTEJO_COMUN ) ? FILAS_MATRIZ : 8;
    if ( ui->ledResultado->Filas() != filas )
        ui->ledResultado->Configurar( filas , COLUMNAS_MATRIZ );

    ui->labelJuegoResultado->setText( juego );
    ui->labelResultado->setText( titulo );
    ui->labelResultado->setStyleSheet( "font-size: 44pt; font-weight: bold; color: " + color + ";" );
    ui->labelResumen->setText( resumen );
    CambiarPantalla( RESULTADO );
}

// Juegos de a uno: gano, perdio, abandono o record
void MainWindow::MostrarResultadoSolo( const QString &juego , int estado , const QString &resumen )
{
    switch ( estado )
    {
        case GANO:      PonerResultado( juego , "¡Ganaste!" , "#50ff70" , resumen );              break;
        case PERDIO:    PonerResultado( juego , "Perdiste" , "#ff4848" , resumen );               break;
        case ABANDONO:  PonerResultado( juego , "Partida abandonada" , "#bbbbbb" , resumen );     break;
        case RECORD:    PonerResultado( juego , "¡Nuevo récord!" , "#ffd040" , resumen );         break;
        default:        break;
    }
}

// Juegos de a dos: gano el jugador 1, el 2, o empate
void MainWindow::MostrarResultadoDeADos( const QString &juego , int estado , const QString &resumen )
{
    switch ( estado )
    {
        case GANO_J1:   PonerResultado( juego , "¡Ganó el Jugador 1!" , "#ff9030" , resumen );   break;
        case GANO_J2:   PonerResultado( juego , "¡Ganó el Jugador 2!" , "#40b0ff" , resumen );   break;
        case EMPATE:    PonerResultado( juego , "¡Empate!" , "#bbbbbb" , resumen );              break;
        default:        break;
    }
}

// 87 segundos -> "1:27"
QString MainWindow::FormatoTiempo( int segundos )
{
    return QString( "%1:%2" ).arg( segundos / 60 ).arg( segundos % 60 , 2 , 10 , QChar( '0' ) );
}

// Para los marcadores: con ceros adelante, como los arcades. Ceros( 45 , 3 ) -> "045"
QString MainWindow::Ceros( int numero , int cifras )
{
    return QString( "%1" ).arg( numero , cifras , 10 , QChar( '0' ) );
}

// 87 segundos -> "01:27" (siempre 5 caracteres, asi el marcador no se mueve)
QString MainWindow::TiempoMarcador( int segundos )
{
    return Ceros( segundos / 60 , 2 ) + ":" + Ceros( segundos % 60 , 2 );
}

/***********************************************************************************************************************************
 *** DECORACION: marcadores, fondos y sombras
 **********************************************************************************************************************************/

// Cada marcador tiene lugar para una cantidad fija de caracteres y el color de su juego
void MainWindow::ConfigurarMarcadores()
{
    struct Marcador
    {
        PantallaLed *led;
        int caracteres;
        QColor color;
    };

    const QColor verde( 96 , 255 , 96 ) , azul( 96 , 160 , 255 ) , celeste( 64 , 240 , 255 ) , rojo( 255 , 96 , 80 ) ,
                 amarillo( 255 , 224 , 64 ) , verdeClaro( 160 , 240 , 96 ) , violeta( 176 , 128 , 255 );

    const Marcador marcadores[] =
    {
        { ui->ledVivPuntaje , 3 , verde } , { ui->ledVivManzanas , 3 , verde } , { ui->ledVivTiempo , 5 , verde } ,
        { ui->ledPongJ1 , 1 , azul } , { ui->ledPongNivel , 1 , azul } , { ui->ledPongTiempo , 5 , azul } , { ui->ledPongJ2 , 1 , azul } ,
        { ui->ledTronTiempo , 5 , celeste } ,
        { ui->ledMuroLadrillos , 3 , rojo } , { ui->ledMuroVidas , 3 , rojo } , { ui->ledMuroRecord , 3 , rojo } , { ui->ledMuroTiempo , 5 , rojo } ,
        { ui->ledFlappyPuntos , 3 , amarillo } , { ui->ledFlappyRecord , 3 , amarillo } , { ui->ledFlappyTiempo , 5 , amarillo } ,
        { ui->ledDinoPuntos , 3 , verdeClaro } , { ui->ledDinoRecord , 3 , verdeClaro } , { ui->ledDinoTiempo , 5 , verdeClaro } ,
        { ui->ledSimonPuntos , 2 , violeta } , { ui->ledSimonRecord , 2 , violeta } ,
    };

    for ( const Marcador &m : marcadores )
    {
        m.led->ConfigurarMarcador( m.caracteres );
        m.led->PonerColor( m.color );
        m.led->MostrarTexto( m.caracteres == 5 ? "00:00" : Ceros( 0 , m.caracteres ) );
    }
}

// Las imagenes estan en la carpeta "fondos" y se meten adentro del programa con fondos.qrc
// (por eso empiezan con ":/"). El orden es el del enum Pantalla.
void MainWindow::ConfigurarFondos()
{
    const char *archivos[] = { "inicio" , "inicio" , "menu" , "viborita" , "resultado" ,
                               "pong" , "caritas" , "pintar" , "tron" , "duelo" , "cinchada" ,
                               "tateti" , "muro" , "flappy" , "dino" , "simon" };

    for ( int i = 0 ; i <= SIMON ; i++ )
        ui->pantallas->PonerFondo( i , QString( ":/fondos/%1.jpg" ).arg( archivos[i] ) );
}

// Una sombra negra detras de los textos, para que se lean sobre cualquier fondo.
// No se les pone a los cuadros del menu ni a las casillas (ya tienen su fondo).
void MainWindow::PonerSombras()
{
    for ( QLabel *label : ui->pantallas->findChildren<QLabel *>() )
    {
        if ( label->objectName().startsWith( "labelJuego" ) || label->objectName().startsWith( "labelCasilla" ) )
            continue;

        QGraphicsDropShadowEffect *sombra = new QGraphicsDropShadowEffect( label );
        sombra->setBlurRadius( 12 );
        sombra->setOffset( 2 , 2 );
        sombra->setColor( QColor( 0 , 0 , 0 , 230 ) );
        label->setGraphicsEffect( sombra );
    }
}

// Mueve una barra (QProgressBar) o un slider hasta "valor" de a poco, en vez de saltar.
// QPropertyAnimation cambia la propiedad "value" del widget muchas veces en 400 ms.
void MainWindow::AnimarValor( QWidget *barra , int valor )
{
    if ( barra->property( "value" ).toInt() == valor )
        return;

    QPropertyAnimation *animacion = new QPropertyAnimation( barra , "value" , this );
    animacion->setDuration( 400 );
    animacion->setEndValue( valor );
    animacion->setEasingCurve( QEasingCurve::OutCubic );
    animacion->start( QAbstractAnimation::DeleteWhenStopped );     // se borra sola al terminar
}

/***********************************************************************************************************************************
 *** ANIMACIONES
 * Cada 80 ms se dibuja el siguiente cuadro, pero solo de la pantalla que se ve.
 * Las animaciones son decorativas: los datos de la partida siguen viniendo de la placa.
 **********************************************************************************************************************************/

void MainWindow::onTimerAnimacion()
{
    m_cuadro++;

    switch ( m_pantalla )
    {
        case INICIO:
        {
            // El titulo va cambiando de color (da la vuelta al arcoiris en unos 7 segundos)
            QColor color = QColor::fromHsv( ( m_cuadro * 4 ) % 360 , 220 , 230 );
            ui->labelTituloInicio->setStyleSheet( "font-size: 54pt; font-weight: bold; color: " + color.name() + ";" );
            ui->ledInicio->PonerColor( color );
            AnimarInicio( ui->ledInicio , m_cuadro );

            // "Apreta un boton" titila. No se oculta (setVisible) porque al desaparecer
            // el label los demas se acomodan y la matriz salta: se lo pone transparente.
            if ( m_cuadro % 12 < 8 )
                ui->labelPressStart->setStyleSheet( "font-size: 22pt; color: white;" );
            else
                ui->labelPressStart->setStyleSheet( "font-size: 22pt; color: transparent;" );
            break;
        }

        case MENU:
        {
            // El borde del juego marcado "respira" entre amarillo claro y oscuro
            QLabel *juegos[CANTIDAD_JUEGOS] = { ui->labelJuego1 , ui->labelJuego2 , ui->labelJuego3 , ui->labelJuego4 ,
                                                ui->labelJuego5 , ui->labelJuego6 , ui->labelJuego7 , ui->labelJuego8 ,
                                                ui->labelJuego9 , ui->labelJuego10 , ui->labelJuego11 , ui->labelJuego12 ,
                                        ui->labelJuego13 , ui->labelJuego14 };
            int brillo = 160 + int( 80 * qSin( m_cuadro * 0.4 ) );
            juegos[ m_opcionMenu - 1 ]->setStyleSheet( ESTILO_JUEGO_MARCADO.arg( QColor( 255 , brillo , 0 ).name() ) );
            break;
        }

        case CARITAS:   AnimarCaritas( ui->ledCaritas , m_cuadro , m_porcentaje1 , m_porcentaje2 );     break;
        case CINCHADA:  AnimarCinchada( ui->ledCinchada , m_cuadro , m_posicionCinchada );              break;
        case DUELO:     AnimarDuelo( ui->ledDuelo , m_cuadro , m_dueloYa ? DUELO_YA : DUELO_ESPERANDO , 0 );  break;
        case VIBORITA:  AnimarViboritaFlotante( ui->ledAnimViborita , m_cuadro );                       break;
        case MURO:      AnimarDemoledor( ui->ledAnimMuro , m_cuadro );                                  break;
        case TRON:      AnimarMotos( ui->ledAnimTron , m_cuadro );                                      break;

        case RESULTADO:
            if ( m_animacionResultado == DISPARO_DUELO )
                AnimarDuelo( ui->ledResultado , m_cuadro , DUELO_DISPARO , m_ganador );
            else if ( m_animacionResultado == CHOQUE_TRON )
                AnimarTronResultado( ui->ledResultado , m_cuadro , m_ganador );
            else if ( m_festejo )
                AnimarFuegos( ui->ledResultado , m_cuadro );
            else
                AnimarTriste( ui->ledResultado , m_cuadro );
            break;

        default:        // Juegos de puntos (solo marcador), PINTAR (lo dibujan las tramas), TATETI, SIN_DATOS
            break;
    }
}

/***********************************************************************************************************************************
 *** SIMULADOR (para probar sin la placa)
 **********************************************************************************************************************************/

void MainWindow::onBotonSimularClicked()
{
    // Lo escrito, sin # ni $, como lo recibe ProcesarTrama. Ej: M2 o S0045012087
    ProcesarTrama( ui->lineaPrueba->text().trimmed().toLatin1() );
}
