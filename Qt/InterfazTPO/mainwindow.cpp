#include <QSerialPortInfo>
#include "mainwindow.h"
#include "ui_mainwindow.h"



MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    connect(ui->botonConectar, &QPushButton::clicked, this, &MainWindow::onBotonConectarClicked);
    for ( const QSerialPortInfo &info : QSerialPortInfo::availablePorts() )
    {
        ui->comboPuertos->addItem( info.portName() );
    }
    connect( &m_puerto , &QSerialPort::readyRead , this , &MainWindow::LeerDatos );
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onBotonConectarClicked()
{

    // Configurar el puerto igual que la UART de la placa: 9600, 8, N, 1
    m_puerto.setPortName( ui->comboPuertos->currentText() );   // el COM elegido en el combo
    m_puerto.setBaudRate( QSerialPort::Baud9600 );
    m_puerto.setDataBits( QSerialPort::Data8 );
    m_puerto.setParity( QSerialPort::NoParity );
    m_puerto.setStopBits( QSerialPort::OneStop );

    // Abrir el puerto solo para leer
    if ( m_puerto.open( QIODevice::ReadOnly ) )
        ui->textoRecibido->appendPlainText( "Conectado" );
    else
        ui->textoRecibido->appendPlainText( "No se pudo abrir el puerto" );

}

void MainWindow::LeerDatos()
{

    //Agregamos al buffer
    m_buffer.append( m_puerto.readAll() );

    while ( true )
    {
        int fin = m_buffer.indexOf( '$' );              // buscar el primer $
        if ( fin < 0 )
            return;                                     // no hay $: la trama no termino de llegar, esperar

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

}


void MainWindow::ProcesarTrama( QByteArray trama )
{
    if ( trama.size() < 1 )
        return;                         // trama vacía: ignorar

    char tipo = trama[0];

    if ( tipo == 'M' && trama.size() == 2 )
    {
        int opcion = trama[1] - '0';    // lo contrario de la placa: allá se sumaba '0', acá se resta
        ui->textoRecibido->appendPlainText( QString( "Menu -> opcion %1" ).arg( opcion ) );
    }

    else if ( tipo == 'S' && trama.size() == 11 )
    {
        int estado   = trama[1] - '0';              // 1 dígito, igual que la opción del menú
        int puntaje  = trama.mid( 2 , 3 ).toInt();  // posiciones 2, 3 y 4
        int manzanas = trama.mid( 5 , 3 ).toInt();  // posiciones 5, 6 y 7
        int tiempo   = trama.mid( 8 , 3 ).toInt();  // posiciones 8, 9 y 10

        ui->textoRecibido->appendPlainText(
            QString( "Serpiente -> estado %1, puntaje %2, manzanas %3, tiempo %4" )
                .arg( estado ).arg( puntaje ).arg( manzanas ).arg( tiempo ) );
    }
    // Si no coincide ningún tipo, o el largo está mal, no se hace nada: trama descartada
}
