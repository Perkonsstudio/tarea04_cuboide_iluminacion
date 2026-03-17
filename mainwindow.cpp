#include "mainwindow.h"
#include <QPainter>
#include <QKeyEvent>
#include <QMatrix4x4>
#include <cmath>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), perspectivaActiva(true), camaraActual(0),
    luzBlancaActiva(true), luzRojaActiva(true)
{
    resize(400, 400);

    float x = 7.5f, y = 5.0f, z = 10.0f; //dimensiones del cubo 15x10x20

    //creación del cubo
    cubo = {
        { {QVector3D(-x,-y,z), QVector3D(x,-y,z), QVector3D(x,y,z), QVector3D(-x,y,z)}, QVector3D(0,0,1), Qt::white },
        { {QVector3D(x,-y,-z), QVector3D(-x,-y,-z), QVector3D(-x,y,-z), QVector3D(x,y,-z)}, QVector3D(0,0,-1), Qt::magenta },
        { {QVector3D(-x,y,z), QVector3D(x,y,z), QVector3D(x,y,-z), QVector3D(-x,y,-z)}, QVector3D(0,1,0), Qt::yellow },
        { {QVector3D(-x,-y,-z), QVector3D(x,-y,-z), QVector3D(x,-y,z), QVector3D(-x,-y,z)}, QVector3D(0,-1,0), Qt::darkGray },
        { {QVector3D(x,-y,z), QVector3D(x,-y,-z), QVector3D(x,y,-z), QVector3D(x,y,z)}, QVector3D(1,0,0), Qt::lightGray },
        { {QVector3D(-x,-y,-z), QVector3D(-x,-y,z), QVector3D(-x,y,z), QVector3D(-x,y,-z)}, QVector3D(-1,0,0), Qt::blue }
    };
}

MainWindow::~MainWindow() {}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    //tipos de proyeccion
    if (event->key() == Qt::Key_P) perspectivaActiva = true;
    else if (event->key() == Qt::Key_O) perspectivaActiva = false;
    //orientacion de camara
    else if (event->key() == Qt::Key_C) camaraActual = (camaraActual == 0) ? 1 : 0;
    //activar/desactivar luces
    else if (event->key() == Qt::Key_1) luzBlancaActiva = !luzBlancaActiva;
    else if (event->key() == Qt::Key_2) luzRojaActiva = !luzRojaActiva;

    update(); //redibujar el canvas
}

//calculo iluminacion
QVector3D MainWindow::calcularIluminacionVertice(const QVector3D& vertice, const QVector3D& normal, const QVector3D& posCamara)
{
    //coeficientes solicitados
    QVector3D Ka(0.3f, 0.3f, 0.3f);
    QVector3D Kd(0.07568f, 0.61424f, 0.07568f);
    QVector3D Ks(0.633f, 0.727811f, 0.633f);
    float shininess = 76.8f;

    QVector3D N = normal.normalized();
    QVector3D V = (posCamara - vertice).normalized();

    QVector3D colorFinal = Ka; //componente ambiental

    // LUZ BLANCA
    if (luzBlancaActiva) {
        QVector3D luzBlancaPos(30, 50, 40);
        QVector3D luzBlancaColor(0.8f, 0.8f, 0.8f); //valores solicitados

        QVector3D L = (luzBlancaPos - vertice).normalized();
        QVector3D R = (2.0f * QVector3D::dotProduct(N, L) * N - L).normalized();

        float diff = std::max(QVector3D::dotProduct(N, L), 0.0f);
        float spec = std::pow(std::max(QVector3D::dotProduct(R, V), 0.0f), shininess);

        colorFinal += luzBlancaColor * Kd * diff;
        colorFinal += luzBlancaColor * Ks * spec;
    }

    // LUZ ROJA
    if (luzRojaActiva) {
        QVector3D luzRojaPos(-30, 0, 40);
        QVector3D luzRojaColor(0.8f, 0.0f, 0.0f); //valores solicitados

        QVector3D L = (luzRojaPos - vertice).normalized();
        QVector3D R = (2.0f * QVector3D::dotProduct(N, L) * N - L).normalized();

        float diff = std::max(QVector3D::dotProduct(N, L), 0.0f);
        float spec = std::pow(std::max(QVector3D::dotProduct(R, V), 0.0f), shininess);

        colorFinal += luzRojaColor * Kd * diff;
        colorFinal += luzRojaColor * Ks * spec;
    }

    return QVector3D(std::min(colorFinal.x(), 1.0f), std::min(colorFinal.y(), 1.0f), std::min(colorFinal.z(), 1.0f));
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.fillRect(rect(), Qt::black);

    //matrices
    QVector3D posCamara = (camaraActual == 0) ? QVector3D(30, 30, 50) : QVector3D(-40, -10, 50);
    QMatrix4x4 matrizVista;
    matrizVista.lookAt(posCamara, QVector3D(0, 0, 0), QVector3D(0, 1, 0));

    QMatrix4x4 matrizProyeccion;
    if (perspectivaActiva) matrizProyeccion.perspective(45.0f, 1.0f, 0.1f, 100.0f);
    else matrizProyeccion.ortho(-20.0f, 20.0f, -20.0f, 20.0f, 0.1f, 100.0f);

    QMatrix4x4 pipeline = matrizProyeccion * matrizVista;

    //dibujar el cuboide
    for (const auto& cara : cubo) {
        //Culling: evita dibujar las caras que apuntan hacia atrás
        QVector3D vectorVistaCara = (posCamara - cara.vertices[0]).normalized();
        if (QVector3D::dotProduct(cara.normal, vectorVistaCara) <= 0) continue;

        QPolygonF poligonoPantalla;
        QVector3D iluminacionPromedio(0, 0, 0);

        //procesa los 4 vértices de la cara actual
        for (int i = 0; i < 4; ++i) {
            //calcula la luz en el vértice (Sombreado Gouraud paso 1)
            iluminacionPromedio += calcularIluminacionVertice(cara.vertices[i], cara.normal, posCamara);

            //transforma al espacio de pantalla
            QVector4D vTransformado = pipeline * QVector4D(cara.vertices[i], 1.0f);
            if (vTransformado.w() != 0.0f) vTransformado /= vTransformado.w();

            float xPantalla = (vTransformado.x() + 1.0f) * 200.0f;
            float yPantalla = (1.0f - vTransformado.y()) * 200.0f;
            poligonoPantalla << QPointF(xPantalla, yPantalla);
        }

        //promedia la luz para rellenar el polígono de Qt
        iluminacionPromedio /= 4.0f;

        //aplica la luz calculada al color de la cara
        int r = std::min(255, int(cara.colorBase.red() * iluminacionPromedio.x()));
        int g = std::min(255, int(cara.colorBase.green() * iluminacionPromedio.y()));
        int b = std::min(255, int(cara.colorBase.blue() * iluminacionPromedio.z()));

        painter.setBrush(QColor(r, g, b));
        painter.setPen(Qt::NoPen);
        painter.drawPolygon(poligonoPantalla);
    }
}
