/** @fileoverview Tests hex parsing, wheel and slider mapping, and where
 *  toolbar tooltips land (above, flipped at the screen edge, past popovers). */
#include "color-picker-smoke.hpp"

#include "color-picker.hpp"
#include "overlay-chrome.hpp"

#include <cmath>

namespace {
bool near(qreal actual, qreal expected, qreal slack = 0.002) {
  return std::abs(actual - expected) <= slack;
}

bool checkHex(QString &error) {
  const struct {
    const char *text;
    const char *expected; // nullptr: rejected
  } cases[] = {
      {"#0A84FF", "#0a84ff"}, {"0a84ff", "#0a84ff"},  {"  #Ff375F ", "#ff375f"},
      {"000000", "#000000"},  {"#ffffff", "#ffffff"}, {"#fff", nullptr},
      {"#12345", nullptr},    {"#1234567", nullptr},  {"#GG0000", nullptr},
      {"", nullptr},          {"#", nullptr},         {"12 345", nullptr},
      {"##0a84ff", nullptr},  {"0x0a84f", nullptr},   {"#0a84ff80", nullptr},
  };
  for (const auto &test : cases) {
    const std::optional<QColor> color =
        parseHexColor(QString::fromLatin1(test.text));
    if (test.expected == nullptr) {
      if (color) {
        error = QStringLiteral("hex '%1' was accepted as %2")
                    .arg(QString::fromLatin1(test.text), color->name());
        return false;
      }
      continue;
    }
    if (!color || color->name() != QString::fromLatin1(test.expected) ||
        color->alpha() != 255) {
      error = QStringLiteral("hex '%1' did not parse to %2")
                  .arg(QString::fromLatin1(test.text),
                       QString::fromLatin1(test.expected));
      return false;
    }
  }
  // Non-Latin digits are not hex, even where Qt's number parsing might say so.
  if (parseHexColor(QStringLiteral("#٠١٢٣٤٥"))) {
    error = QStringLiteral("non-ASCII digits were accepted as hex");
    return false;
  }
  return true;
}

bool checkWheel(QString &error) {
  const QRectF wheel(100, 50, 140, 140); // center (170, 120), radius 70
  const struct {
    QPointF point;
    qreal hue;
    qreal saturation;
  } cases[] = {
      {{240, 120}, 0.0, 1.0},   // 3 o'clock: red at the rim
      {{170, 50}, 0.25, 1.0},   // 12 o'clock
      {{100, 120}, 0.5, 1.0},   // 9 o'clock
      {{170, 190}, 0.75, 1.0},  // 6 o'clock
      {{205, 120}, 0.0, 0.5},   // halfway out
      {{400, 120}, 0.0, 1.0},   // past the rim clamps to it
      {{170, -500}, 0.25, 1.0}, // far above, still steering
  };
  for (const auto &test : cases) {
    const WheelPick pick = wheelPickAt(wheel, test.point);
    if (!near(pick.hue, test.hue) || !near(pick.saturation, test.saturation)) {
      error = QStringLiteral("wheel at (%1, %2) picked hue %3 sat %4, not "
                             "%5 / %6")
                  .arg(test.point.x())
                  .arg(test.point.y())
                  .arg(pick.hue)
                  .arg(pick.saturation)
                  .arg(test.hue)
                  .arg(test.saturation);
      return false;
    }
  }
  const WheelPick center = wheelPickAt(wheel, wheel.center());
  if (!near(center.saturation, 0.0)) {
    error = QStringLiteral("the wheel's center is not gray");
    return false;
  }
  for (const qreal hue : {0.0, 0.1, 0.33, 0.5, 0.77, 0.99}) {
    for (const qreal saturation : {0.2, 0.6, 1.0}) {
      const WheelPick back =
          wheelPickAt(wheel, wheelPointFor(wheel, hue, saturation));
      if (!near(back.hue, hue) || !near(back.saturation, saturation)) {
        error = QStringLiteral("wheel round trip of %1 / %2 came back %3 / %4")
                    .arg(hue)
                    .arg(saturation)
                    .arg(back.hue)
                    .arg(back.saturation);
        return false;
      }
    }
  }
  const QRectF slider(250, 50, 14, 140);
  if (!near(sliderValueAt(slider, {257, 50}), 1.0) ||
      !near(sliderValueAt(slider, {257, 190}), 0.0) ||
      !near(sliderValueAt(slider, {257, 120}), 0.5) ||
      !near(sliderValueAt(slider, {400, -40}), 1.0) ||
      !near(sliderValueAt(slider, {0, 900}), 0.0)) {
    error = QStringLiteral("brightness slider does not run 1 at the top to 0 "
                           "at the bottom, clamped");
    return false;
  }
  const QRectF panel(QPointF(20, 30), colorPickerPanelSize());
  const ColorPickerLayout layout = colorPickerLayout(panel);
  for (const QRectF &part :
       {layout.wheel, layout.value, layout.swatch, layout.hex}) {
    if (!panel.contains(part)) {
      error = QStringLiteral("a picker control sticks out of its panel");
      return false;
    }
  }
  if (layout.wheel.intersects(layout.value) ||
      layout.wheel.intersects(layout.hex) ||
      layout.swatch.intersects(layout.hex) || layout.hex.width() < 90) {
    error = QStringLiteral("picker controls overlap or the hex field is too "
                           "narrow for #RRGGBB");
    return false;
  }
  return true;
}

bool checkTooltips(QString &error) {
  const QRectF screen(0, 0, 1536, 960);
  const QSizeF tip(160, 28);
  // The overlay's toolbar sits 39 px down: its tips must still fit above.
  const QRectF button(400, 39, 36, 36);
  const QRectF palette(380, 79, 288, 36);
  const QRectF panel(380, 121, 196, 200);
  const QRectF above = instantTooltipRect(screen, button, tip, {palette, panel});
  if (above.bottom() > button.top() || above.top() < screen.top() ||
      above.intersects(palette) || above.intersects(panel) ||
      !near(above.center().x(), button.center().x())) {
    error = QStringLiteral("a toolbar tip was not centered above its button "
                           "(%1, %2)")
                .arg(above.x())
                .arg(above.y());
    return false;
  }
  // No room above: below, but past every open popover, not over them.
  const QRectF topButton(400, 10, 36, 36);
  const QRectF topPalette(380, 50, 288, 36);
  const QRectF topPanel(380, 92, 196, 200);
  const QRectF flipped =
      instantTooltipRect(screen, topButton, tip, {topPalette, topPanel});
  if (flipped.top() < topButton.bottom() || flipped.intersects(topPalette) ||
      flipped.intersects(topPanel)) {
    error = QStringLiteral("a flipped tip covers an open popover (y %1)")
                .arg(flipped.y());
    return false;
  }
  const QRectF plain = instantTooltipRect(screen, topButton, tip);
  if (plain.top() < topButton.bottom() || plain.top() > topButton.bottom() + 8) {
    error = QStringLiteral("a tip with no room above did not sit just below");
    return false;
  }
  // Edges: clamped inside the screen sideways.
  const QRectF left = instantTooltipRect(screen, {0, 100, 36, 36}, tip);
  const QRectF right = instantTooltipRect(screen, {1500, 100, 36, 36}, tip);
  if (left.left() < screen.left() || right.right() > screen.right()) {
    error = QStringLiteral("a tip at the screen edge left the screen");
    return false;
  }
  // Above blocked by a popover: below instead.
  const QRectF swatch(400, 300, 24, 28);
  const QRectF overhead(300, 250, 300, 40);
  const QRectF dodged = instantTooltipRect(screen, swatch, tip, {overhead});
  if (dodged.intersects(overhead) || dodged.top() < swatch.bottom()) {
    error = QStringLiteral("a tip covered the popover above its control");
    return false;
  }
  return true;
}
} // namespace

bool runColorPickerSmoke(QString &error) {
  return checkHex(error) && checkWheel(error) && checkTooltips(error);
}
