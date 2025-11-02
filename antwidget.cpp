#include "antwidget.h"
#include <QPainter>
#include <QWheelEvent>
#include <QResizeEvent>
#include <QElapsedTimer>
#include <cmath>
#include <algorithm>

AntWidget::AntWidget(QWidget *parent)
    : QWidget(parent), cellSize(4), totalCells(0),
      minX(1000), maxX(1000), minY(1000), maxY(1000),
      computationFinished(false)
{
    exploreTimer = new QTimer(this);
    connect(exploreTimer, &QTimer::timeout, this, &AntWidget::exploreBatch);

    infoLabel = new QLabel(this);
    infoLabel->setStyleSheet("QLabel { "
                           "background-color: rgba(255,255,255,230); "
                           "padding: 10px; "
                           "border: 2px solid #2c3e50; "
                           "border-radius: 8px; "
                           "font-size: 11px; "
                           "font-weight: bold; "
                           "color: #2c3e50; "
                           "}");

    // Резервируем память
    visited.reserve(200000);
    visibleCells.reserve(200000);

    // Начальная позиция
    toVisit.push({1000, 1000});
    visited.insert({1000, 1000});
    totalCells = 1;

    offsetX = 1000;
    offsetY = 1000;

    exploreTimer->start(0);
}

AntWidget::~AntWidget()
{
    exploreTimer->stop();
}

void AntWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Красивый градиентный фон
    QLinearGradient gradient(0, 0, width(), height());
    gradient.setColorAt(0, QColor(44, 62, 80));   // Темно-синий
    gradient.setColorAt(1, QColor(52, 73, 94));   // Чуть светлее
    painter.fillRect(rect(), gradient);

    // Вычисляем оптимальный масштаб для полного отображения
    int rangeX = maxX - minX;
    int rangeY = maxY - minY;

    if (rangeX > 0 && rangeY > 0 && !computationFinished) {
        // Автоматический масштаб с отступами 10%
        int availableWidth = width() * 0.8;
        int availableHeight = height() * 0.8;
        int autoScaleX = availableWidth / rangeX;
        int autoScaleY = availableHeight / rangeY;
        cellSize = std::max(2, std::min(autoScaleX, autoScaleY));
    }

    // Центрируем
    offsetX = (minX + maxX) / 2;
    offsetY = (minY + maxY) / 2;

    // Рисуем сетку (только если клетки достаточно крупные)
    if (cellSize >= 4) {
        painter.setPen(QPen(QColor(255, 255, 255, 30), 1));

        // Вертикальные линии
        int startGridX = ((minX - offsetX) * cellSize + width() / 2) / cellSize * cellSize;
        for (int x = startGridX; x < width(); x += cellSize) {
            painter.drawLine(x, 0, x, height());
        }

        // Горизонтальные линии
        int startGridY = ((minY - offsetY) * cellSize + height() / 2) / cellSize * cellSize;
        for (int y = startGridY; y < height(); y += cellSize) {
            painter.drawLine(0, y, width(), y);
        }
    }

    // Рисуем посещенные клетки с градиентом
    QRadialGradient cellGradient(0, 0, cellSize);
    cellGradient.setColorAt(0, QColor(46, 204, 113));  // Ярко-зеленый
    cellGradient.setColorAt(1, QColor(39, 174, 96));   // Темно-зеленый

    painter.setPen(QPen(QColor(255, 255, 255, 150), 1));
    painter.setBrush(cellGradient);

    int cellsDrawn = 0;
    for (const auto& cell : visibleCells) {
        int x = (cell.first - offsetX) * cellSize + width() / 2;
        int y = (cell.second - offsetY) * cellSize + height() / 2;

        // Проверяем видимость и рисуем
        if (x >= -cellSize && x <= width() + cellSize &&
            y >= -cellSize && y <= height() + cellSize) {
            painter.drawRect(x, y, cellSize, cellSize);
            cellsDrawn++;
        }
    }

    // Рисуем начальную точку (красный ромб)
    painter.setPen(QPen(QColor(231, 76, 60), 2));
    painter.setBrush(QBrush(QColor(231, 76, 60)));

    int startX = (1000 - offsetX) * cellSize + width() / 2;
    int startY = (1000 - offsetY) * cellSize + height() / 2;

    // Рисуем ромб вместо квадрата для начальной точки
    QPolygon diamond;
    diamond << QPoint(startX + cellSize/2, startY)
            << QPoint(startX + cellSize, startY + cellSize/2)
            << QPoint(startX + cellSize/2, startY + cellSize)
            << QPoint(startX, startY + cellSize/2);
    painter.drawPolygon(diamond);

    // Тень для информационной панели
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 80));
    painter.drawRoundedRect(8, 8, 220, 85, 8, 8);

    // Информация с красивым форматированием
    QString status = computationFinished ?
        "🎯 ВЫЧИСЛЕНИЕ ЗАВЕРШЕНО" : "⚡ ВЫЧИСЛЕНИЕ...";

    QString infoText = QString(
        "%1\n"
        "📍 Посещено клеток: %2\n"
        "📐 Масштаб: %3px/клетка\n"
        "📊 Область: %4×%5\n"
        "🎨 Клеток на экране: %6"
    ).arg(status)
     .arg(totalCells)
     .arg(cellSize)
     .arg(rangeX + 1)
     .arg(rangeY + 1)
     .arg(cellsDrawn);

    infoLabel->setText(infoText);

    // Заголовок
    painter.setPen(QColor(255, 255, 255));
    painter.setFont(QFont("Arial", 16, QFont::Bold));
    painter.drawText(20, height() - 30, "Муравей Лэнгтона - Сумма цифр ≤ 25");
}

void AntWidget::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event)
    infoLabel->move(15, 15);
    infoLabel->resize(210, 80);
}

void AntWidget::wheelEvent(QWheelEvent *event)
{
    if (computationFinished) { // Масштабируем только после завершения
//        int oldCellSize = cellSize;

        if (event->angleDelta().y() > 0) {
            cellSize = std::min(cellSize + 1, 50);
        } else {
            cellSize = std::max(cellSize - 1, 1);
        }

        update();
    }
}

void AntWidget::exploreBatch()
{
    QElapsedTimer frameTimer;
    frameTimer.start();

    const int MAX_CELLS_PER_FRAME = 5000;
    const int MAX_TIME_MS = 30;

    int processed = 0;
    const int directions[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

    while (!toVisit.empty() && processed < MAX_CELLS_PER_FRAME && frameTimer.elapsed() < MAX_TIME_MS) {
        auto current = toVisit.front();
        toVisit.pop();
        processed++;

        for (int i = 0; i < 4; ++i) {
            int newX = current.first + directions[i][0];
            int newY = current.second + directions[i][1];

            if (isAccessible(newX, newY)) {
                auto pair = std::make_pair(newX, newY);
                if (visited.find(pair) == visited.end()) {
                    visited.insert(pair);
                    toVisit.push(pair);
                    totalCells++;
                    updateBounds(newX, newY);
                }
            }
        }
    }

    // Обновляем дисплей
    static int updateCounter = 0;
    updateCounter += processed;

    if (updateCounter >= 1000 || toVisit.empty()) {
        visibleCells.assign(visited.begin(), visited.end());
        update();
        updateCounter = 0;

        if (toVisit.empty() && !computationFinished) {
            exploreTimer->stop();
            computationFinished = true;

            // Форсируем пересчет масштаба для полного отображения
            update();
        }
    }
}

void AntWidget::updateBounds(int x, int y)
{
    if (x < minX) minX = x;
    if (x > maxX) maxX = x;
    if (y < minY) minY = y;
    if (y > maxY) maxY = y;
}

int AntWidget::sumOfDigits(int number)
{
    number = std::abs(number);
    int sum = 0;

    while (number >= 1000) {
        sum += number % 10; number /= 10;
        sum += number % 10; number /= 10;
        sum += number % 10; number /= 10;
        sum += number % 10; number /= 10;
    }

    while (number > 0) {
        sum += number % 10;
        number /= 10;
    }

    return sum;
}

bool AntWidget::isAccessible(int x, int y)
{
    return sumOfDigits(x) + sumOfDigits(y) <= 25;
}
