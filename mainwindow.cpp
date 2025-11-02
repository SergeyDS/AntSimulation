#include "mainwindow.h"
#include "antwidget.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    AntWidget *antWidget = new AntWidget(this);
    setCentralWidget(antWidget);
    setWindowTitle("Муравей на координатной сетке");
    setGeometry(100, 100, 1000, 800);
}
