#include "mainwindow.hpp"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QHeaderView>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->tableCorrect->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableCorrect->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableCorrect->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableCorrect->setFocusPolicy(Qt::NoFocus);
    ui->tableCorrect->horizontalHeader()->setStretchLastSection(true);
    ui->tableCorrect->horizontalHeader()->setHighlightSections(false);

    ui->tableErrors->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableErrors->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableErrors->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableErrors->setFocusPolicy(Qt::NoFocus);
    ui->tableErrors->horizontalHeader()->setStretchLastSection(true);
    ui->tableErrors->horizontalHeader()->setHighlightSections(false);

    centralWidget()->installEventFilter(this);
}

MainWindow::~MainWindow()
{
    delete ui;
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
        QWidget *clickedWidget = childAt(mouseEvent->pos());

        if (clickedWidget != ui->tableCorrect && clickedWidget != ui->tableErrors) {
            ui->tableCorrect->clearSelection();
            ui->tableErrors->clearSelection();
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::on_loadJsonButton_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Открыть JSON", "", "JSON (*.json)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл.");
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) {
        QMessageBox::warning(this, "Ошибка", "Файл должен содержать массив объектов JSON.");
        return;
    }

    QJsonArray array = doc.array();

    ui->tableCorrect->setRowCount(0);
    ui->tableErrors->setRowCount(0);

    QList<Shield> correctList;
    QList<QPair<Shield, QString>> errorList;

    for (int i = 0; i < array.size(); ++i) {
        QJsonObject obj = array[i].toObject();
        Shield s = Shield::fromJson(obj);

        if (s.isValid()) {
            correctList.append(s);
        } else {
            QString err = s.errorMessage();
            errorList.append(qMakePair(s, err));
        }
    }

    std::sort(correctList.begin(), correctList.end(),
              [](const Shield& a, const Shield& b) {
                  return a.name > b.name;
              });

    for (const Shield& s : correctList) {
        addToCorrectTable(s);
    }

    for (const auto& pair : errorList) {
        addToErrorTable(pair.first, pair.second);
    }

    if (!errorList.isEmpty()) {
        saveErrorsToFile(errorList);
        QMessageBox::information(this, "Готово",
                                 QString("Загружено: %1 корректных, %2 с ошибками.\nБитые сохранены в errors.json")
                                     .arg(ui->tableCorrect->rowCount())
                                     .arg(ui->tableErrors->rowCount()));
    } else {
        QMessageBox::information(this, "Готово", "Все объекты корректны!");
    }
}

void MainWindow::addToCorrectTable(const Shield& s)
{
    int row = ui->tableCorrect->rowCount();
    ui->tableCorrect->insertRow(row);

    ui->tableCorrect->setItem(row, 0, new QTableWidgetItem(s.name));
    ui->tableCorrect->setItem(row, 1, new QTableWidgetItem(s.description));
    ui->tableCorrect->setItem(row, 2, new QTableWidgetItem(QString::number(s.defenseFactor)));
    ui->tableCorrect->setItem(row, 3, new QTableWidgetItem(s.defenseType));
}

void MainWindow::addToErrorTable(const Shield& s, const QString& error)
{
    int row = ui->tableErrors->rowCount();
    ui->tableErrors->insertRow(row);

    QColor redColor(255, 200, 200);

    QTableWidgetItem *item0 = new QTableWidgetItem(s.name);
    if (s.name.isEmpty()) item0->setBackground(redColor);
    ui->tableErrors->setItem(row, 0, item0);

    QTableWidgetItem *item1 = new QTableWidgetItem(s.description);
    if (s.description.isEmpty()) item1->setBackground(redColor);
    ui->tableErrors->setItem(row, 1, item1);

    // Показываем исходное значение
    QTableWidgetItem *item2 = new QTableWidgetItem(s.defenseFactorRaw);
    if (!s.factorIsNumber || s.defenseFactor < 0.0 || s.defenseFactor > 1.0)
        item2->setBackground(redColor);
    ui->tableErrors->setItem(row, 2, item2);

    QTableWidgetItem *item3 = new QTableWidgetItem(s.defenseType);
    if (s.defenseType.isEmpty()) item3->setBackground(redColor);
    ui->tableErrors->setItem(row, 3, item3);

    ui->tableErrors->setItem(row, 4, new QTableWidgetItem(error));
}

void MainWindow::saveErrorsToFile(const QList<QPair<Shield, QString>>& errors)
{
    QJsonArray array;
    for (const auto& pair : errors) {
        QJsonObject obj = pair.first.toJson();
        obj["error"] = pair.second;
        array.append(obj);
    }

    QFile file("errors.json");
    if (file.open(QIODevice::WriteOnly)) {
        QJsonDocument doc(array);
        file.write(doc.toJson());
        file.close();
    }
}