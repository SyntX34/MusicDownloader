#include "metricgraph.hpp"

#include <QPainter>
#include <QPainterPath>
#include <algorithm>

namespace musicdl {

MetricGraphWidget::MetricGraphWidget(
    const QString& title,
    const QString& unit,
    const QColor& line_color,
    QWidget* parent)
    : QWidget(parent),
      title_(title),
      unit_(unit),
      line_color_(line_color) {
    setMinimumHeight(130);
}

void MetricGraphWidget::AddSample(double value) {
    if (samples_.size() >= kMaxSamples) {
        samples_.pop_front();
    }
    samples_.push_back(std::max(0.0, value));
    update();
}

void MetricGraphWidget::SetCeiling(double min_ceiling) {
    min_ceiling_ = std::max(1.0, min_ceiling);
}

void MetricGraphWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = rect().adjusted(1, 1, -1, -1);
    p.setPen(QPen(QColor("#334155"), 1.0));
    p.setBrush(QColor("#1e293b"));
    p.drawRoundedRect(r, 10, 10);

    double max_val = min_ceiling_;
    for (double v : samples_) {
        if (v > max_val) {
            max_val = v * 1.2;
        }
    }

    /* Header text: title on left, scale ceiling on right */
    p.setPen(QColor("#94a3b8"));
    QFont f = font();
    f.setPointSize(9);
    p.setFont(f);
    p.drawText(QRectF(r.left() + 12, r.top() + 8, r.width() * 0.65, 20), Qt::AlignLeft | Qt::AlignVCenter, title_);

    QString max_label = QString::number(max_val, 'f', 0) + " " + unit_;
    p.drawText(QRectF(r.left() + 12, r.top() + 8, r.width() - 24, 20), Qt::AlignRight | Qt::AlignVCenter, max_label);

    /* Plot area */
    const QRectF plot(r.left() + 12, r.top() + 34, r.width() - 24, r.height() - 46);
    p.setPen(QPen(QColor("#334155"), 1.0));
    p.drawLine(plot.bottomLeft(), plot.bottomRight());

    if (samples_.size() < 2) {
        return;
    }

    QPainterPath line_path;
    QPainterPath fill_path;

    const double step_x = plot.width() / static_cast<double>(kMaxSamples - 1);
    const size_t offset = kMaxSamples - samples_.size();

    for (size_t i = 0; i < samples_.size(); ++i) {
        double x = plot.left() + static_cast<double>(offset + i) * step_x;
        double ratio = std::clamp(samples_[i] / max_val, 0.0, 1.0);
        double y = plot.bottom() - ratio * plot.height();

        if (i == 0) {
            line_path.moveTo(x, y);
            fill_path.moveTo(x, plot.bottom());
            fill_path.lineTo(x, y);
        } else {
            line_path.lineTo(x, y);
            fill_path.lineTo(x, y);
        }
    }

    double last_x = plot.left() + static_cast<double>(kMaxSamples - 1) * step_x;
    fill_path.lineTo(last_x, plot.bottom());
    fill_path.closeSubpath();

    QColor fill_color = line_color_;
    fill_color.setAlpha(45);
    p.fillPath(fill_path, fill_color);

    p.setPen(QPen(line_color_, 2.0));
    p.drawPath(line_path);
}

} /* namespace musicdl */
