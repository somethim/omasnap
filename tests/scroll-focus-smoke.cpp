/** @fileoverview The scroll panel cannot reclaim focus after handing it back. */
#include "scroll-focus-smoke.hpp"
#include "scroll-capture.hpp"

#include <LayerShellQt/Window>
#include <QApplication>
#include <QEnterEvent>
#include <QEvent>
#include <QMouseEvent>
#include <QRegion>
#include <QWindow>
#include <QPointF>
#include <QRect>
#include <QString>
#include <QWidget>

bool runScrollFocusSmoke(QString &error) {
  QWidget host;
  host.resize(800, 600);
  static_cast<void>(host.winId());
  auto *layer = LayerShellQt::Window::get(host.windowHandle());
  if (!layer) {
    error = QStringLiteral("Could not create the scroll focus fixture");
    return false;
  }
  layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
  MonitorInfo monitor;
  monitor.geometry = QRect(0, 0, 800, 600);
  ScrollCapturePanel panel(monitor, layer, &host);
  panel.begin(QRect(100, 100, 400, 300));
  // The pointer leaving for the live page must not hand it the keyboard:
  // with follow_mouse, an on-demand layer loses Esc to the window under the
  // hole. Hyprland no longer pins the pointer to an exclusive-keyboard layer,
  // so the wheel still reaches the page through the input hole.
  const QPointF point(20, 20);
  QEnterEvent enter(point, point, point);
  QApplication::sendEvent(&panel, &enter);
  QEvent pageLeave(QEvent::Leave);
  QApplication::sendEvent(&panel, &pageLeave);
  if (layer->keyboardInteractivity() != LayerShellQt::Window::KeyboardInteractivityExclusive) {
    error = QStringLiteral("The live page took the keyboard, so Esc misses the overlay");
    return false;
  }
  panel.release();
  // Hiding a hovered child can deliver Leave after the editor has already
  // reclaimed its surface. That old event must not release the editor's grab.
  QEvent leave(QEvent::Leave);
  QApplication::sendEvent(&panel, &leave);
  if (layer->keyboardInteractivity() != LayerShellQt::Window::KeyboardInteractivityExclusive) {
    error = QStringLiteral("A released scroll panel stole the editor's keyboard grab");
    return false;
  }
  return true;
}

bool runScrollGripSmoke(QString &error) {
  QWidget host;
  host.resize(800, 600);
  static_cast<void>(host.winId());
  QWindow *window = host.windowHandle();
  MonitorInfo monitor;
  monitor.geometry = QRect(0, 0, 800, 600);
  ScrollCapturePanel panel(monitor, LayerShellQt::Window::get(window), &host);
  panel.resize(800, 600);
  panel.begin(QRect(100, 100, 400, 300));
  const auto send = [&panel](QEvent::Type type, const QPointF &point,
                             Qt::MouseButtons buttons) {
    QMouseEvent event(type, point, point, Qt::LeftButton, buttons,
                      Qt::NoModifier);
    QApplication::sendEvent(&panel, &event);
  };
  // The left bar grip sits in the band outside the region, 10 px off its edge.
  const QPointF grip(90, 249);
  send(QEvent::MouseButtonPress, grip, Qt::LeftButton);
  if (!window->mask().isEmpty()) {
    error = QStringLiteral("A grip drag left the page's input hole open");
    return false;
  }
  send(QEvent::MouseMove, grip - QPointF(1, 0), Qt::LeftButton);
  send(QEvent::MouseButtonRelease, grip - QPointF(1, 0), Qt::NoButton);
  // One pixel of travel moves the left edge one pixel, not onto the pointer.
  const QRegion mask = window->mask();
  if (mask.contains(QPoint(99, 150)) || !mask.contains(QPoint(98, 150))) {
    error = QStringLiteral("The region's edge jumped to the pointer on grab");
    return false;
  }
  // The plain border, away from the drawn bars, widens the region: the right
  // edge stays put instead of the whole region moving.
  const QPointF border(90, 150);
  send(QEvent::MouseButtonPress, border, Qt::LeftButton);
  send(QEvent::MouseMove, border - QPointF(20, 0), Qt::LeftButton);
  send(QEvent::MouseButtonRelease, border - QPointF(20, 0), Qt::NoButton);
  const QRegion widened = window->mask();
  if (widened.contains(QPoint(495, 150)) || widened.contains(QPoint(80, 150))) {
    error = QStringLiteral("Dragging the region's border moved it instead of "
                           "resizing it");
    return false;
  }
  return true;
}
