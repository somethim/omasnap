/** @fileoverview Pure geometry and parsing for the custom color picker. */
#include "color-picker.hpp"

#include <QtMath>

#include <algorithm>
#include <cctype>
#include <cmath>

namespace {
constexpr qreal kPadding = 12.0;
constexpr qreal kWheelSize = 140.0;
constexpr qreal kSliderGap = 14.0;
constexpr qreal kSliderWidth = 14.0;
constexpr qreal kRowGap = 10.0;
constexpr qreal kRowHeight = 28.0;
} // namespace

QSizeF colorPickerPanelSize() {
  return {kPadding + kWheelSize + kSliderGap + kSliderWidth + kPadding,
          kPadding + kWheelSize + kRowGap + kRowHeight + kPadding};
}

ColorPickerLayout colorPickerLayout(const QRectF &panel) {
  const QPointF origin = panel.topLeft() + QPointF(kPadding, kPadding);
  ColorPickerLayout layout;
  layout.wheel = QRectF(origin, QSizeF(kWheelSize, kWheelSize));
  layout.value = QRectF(layout.wheel.right() + kSliderGap, origin.y(),
                        kSliderWidth, kWheelSize);
  const qreal rowTop = layout.wheel.bottom() + kRowGap;
  layout.swatch = QRectF(origin.x(), rowTop, kRowHeight, kRowHeight);
  layout.hex = QRectF(layout.swatch.right() + 8, rowTop,
                      layout.value.right() - layout.swatch.right() - 8,
                      kRowHeight);
  return layout;
}

WheelPick wheelPickAt(const QRectF &wheel, const QPointF &point) {
  const qreal radius = std::min(wheel.width(), wheel.height()) / 2.0;
  if (radius <= 0.0)
    return {};
  const QPointF offset = point - wheel.center();
  const qreal distance = std::hypot(offset.x(), offset.y());
  // Screen y grows downward; the wheel's angles grow counter-clockwise.
  qreal turns = std::atan2(-offset.y(), offset.x()) / (2.0 * M_PI);
  if (turns < 0.0)
    turns += 1.0;
  return {distance > 0.0 ? std::clamp(turns, 0.0, 1.0) : 0.0,
          std::clamp(distance / radius, 0.0, 1.0)};
}

QPointF wheelPointFor(const QRectF &wheel, qreal hue, qreal saturation) {
  const qreal radius = std::min(wheel.width(), wheel.height()) / 2.0 *
                       std::clamp(saturation, 0.0, 1.0);
  const qreal angle = std::clamp(hue, 0.0, 1.0) * 2.0 * M_PI;
  return wheel.center() +
         QPointF(radius * std::cos(angle), -radius * std::sin(angle));
}

qreal sliderValueAt(const QRectF &slider, const QPointF &point) {
  if (slider.height() <= 0.0)
    return 0.0;
  return 1.0 -
         std::clamp((point.y() - slider.top()) / slider.height(), 0.0, 1.0);
}

std::optional<QColor> parseHexColor(const QString &text) {
  QString digits = text.trimmed();
  if (digits.startsWith(QLatin1Char('#')))
    digits.remove(0, 1);
  if (digits.size() != 6)
    return std::nullopt;
  for (const QChar character : std::as_const(digits)) {
    if (character.unicode() > 0x7f ||
        std::isxdigit(static_cast<unsigned char>(character.toLatin1())) == 0)
      return std::nullopt;
  }
  bool ok = false;
  const uint rgb = digits.toUInt(&ok, 16);
  if (!ok)
    return std::nullopt;
  return QColor::fromRgb(static_cast<QRgb>(0xff000000U | rgb));
}
