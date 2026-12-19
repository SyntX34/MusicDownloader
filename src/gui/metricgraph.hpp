#pragma once

#include <QColor>
#include <QString>
#include <QWidget>
#include <deque>

namespace musicdl {

class MetricGraphWidget : public QWidget {
    Q_OBJECT

public:
    explicit MetricGraphWidget(const QString& title, const QString& unit, const QColor& line_color, QWidget* parent = nullptr);

    void AddSample(double value);
    void SetCeiling(double min_ceiling);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    static constexpr size_t kMaxSamples = 60;

    QString title_;
    QString unit_;
    QColor line_color_;
    double min_ceiling_ = 10.0;
    std::deque<double> samples_;
};

} /* namespace musicdl */
