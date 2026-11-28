#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>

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

private:
    Ui::MainWindow *ui;
    QSerialPort m_puerto;     // el puerto serie, como uart0 en la placa
    void LeerDatos();
    QByteArray m_buffer;                      // lo que pide el profe para que no haya quilombo de comunicacion
    void ProcesarTrama( QByteArray trama );   // sacar lo importante de ese buffer
};
#endif // MAINWINDOW_H
