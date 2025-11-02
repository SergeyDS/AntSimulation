#ifndef ANTWIDGET_H
#define ANTWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QLabel>
#include <vector>
#include <utility>
#include <queue>
#include <unordered_set>

// Хеш-функция для пары целых чисел
struct PairHash {
    size_t operator()(const std::pair<int, int>& p) const {
        return ((size_t)p.first << 32) | (size_t)p.second;
    }
};

class AntWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AntWidget(QWidget *parent = nullptr);
    ~AntWidget();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private slots:
    void exploreBatch();

private:
    int sumOfDigits(int number);
    bool isAccessible(int x, int y);
    void updateBounds(int x, int y);

    std::unordered_set<std::pair<int, int>, PairHash> visited;
    std::queue<std::pair<int, int>> toVisit;
    QTimer *exploreTimer;
    int cellSize;
    int offsetX, offsetY;
    int totalCells;
    QLabel *infoLabel;

    int minX, maxX, minY, maxY;
    std::vector<std::pair<int, int>> visibleCells;
    bool computationFinished;
};

#endif // ANTWIDGET_H
