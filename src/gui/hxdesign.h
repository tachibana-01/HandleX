// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX 002 | 2026-12-12
#pragma once
#include <QIcon>
#include <QColor>
class QDialog;
namespace HX {
enum Symbol { PadMark, Wave, Layers, Search, Crosshair, Pause, Play, Gear, More,
              Save, FilePlus, Copy, Rename, Folder, Reset, Keyboard, Mouse, Info,
              Trash, Hide, Power, Adjust, Check, Link, Back, Forward, Pen, SmallPlus, Minus };
QIcon icon(Symbol id, QColor color=QColor("#486185"));
void installAppearance();
void designDialog(QDialog *dialog);
}
