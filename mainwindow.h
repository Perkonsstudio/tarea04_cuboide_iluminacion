#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector3D>
#include <QVector4D>
#include <QColor>
#include <vector>

//estructura para crear cubo
struct Cara {
    QVector3D vertices[4]; // 4 esquinas de la cara
    QVector3D normal;      //normales :v
    QColor colorBase;      //color random
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    std::vector<Cara> cubo;

    //controles escena
    bool perspectivaActiva;
    int camaraActual;
    bool luzBlancaActiva;
    bool luzRojaActiva;

    //función matemática del modelo de iluminación
    QVector3D calcularIluminacionVertice(const QVector3D& vertice, const QVector3D& normal, const QVector3D& posCamara);
};

#endif // MAINWINDOW_H
