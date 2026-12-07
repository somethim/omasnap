/** @fileoverview Pure geometry and parsing for the editor's custom color
 *  picker: the hue/saturation wheel, the brightness slider, and hex input. */
#pragma once

#include <QColor>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>

#include <optional>

/// Where each control of the custom color panel sits, from the panel's rect.
struct ColorPickerLayout {
  QRectF wheel;  ///< The square the hue/saturation wheel is inscribed in.
  QRectF value;  ///< The vertical brightness slider beside the wheel.
  QRectF swatch; ///< The current color, left of the hex field.
  QRectF hex;    ///< The `#RRGGBB` field along the bottom.
};

/// The panel's fixed size: a wheel, its slider, and the hex row below.
[[nodiscard]] QSizeF colorPickerPanelSize();
[[nodiscard]] ColorPickerLayout colorPickerLayout(const QRectF &panel);

/// Hue and saturation, both 0–1, under `point` on the wheel inscribed in
/// `wheel`. Hue runs counter-clockwise from 3 o'clock, matching
/// QConicalGradient; saturation grows from the center to the rim. A point
/// past the rim clamps to the rim, so a drag may leave the wheel and keep
/// steering it.
struct WheelPick {
  qreal hue = 0.0;
  qreal saturation = 0.0;
};
[[nodiscard]] WheelPick wheelPickAt(const QRectF &wheel, const QPointF &point);
/// The inverse: where a hue/saturation pair sits on the wheel.
[[nodiscard]] QPointF wheelPointFor(const QRectF &wheel, qreal hue,
                                    qreal saturation);
/// Brightness 0–1 under `point` on the slider: 1 at the top, 0 at the bottom,
/// clamped outside it.
[[nodiscard]] qreal sliderValueAt(const QRectF &slider, const QPointF &point);

/// Parses `#RRGGBB` or `RRGGBB` (surrounding spaces ignored, any case).
/// Anything else, `#RGB` and alpha forms included, is not a color here.
[[nodiscard]] std::optional<QColor> parseHexColor(const QString &text);
