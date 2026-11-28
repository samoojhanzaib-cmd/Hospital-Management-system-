#include "mainwindow.h"
#include "ui_mainwindow.h"
#include"patientform.h"
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setCentralWidget(new PatientForm(this));
}

MainWindow::~MainWindow()
{
    delete ui;
}
