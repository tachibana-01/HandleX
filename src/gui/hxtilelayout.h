// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX 004 | 2026-12-12
#pragma once
#include <QMap>
#include <QRect>
#include <QString>

namespace HX {
using TilePlan = QMap<QString,QRect>;

// Positions are logical cells. Never persist QWidget pointers, profile paths or translated captions.
class TileLayout {
public:
    static constexpr int Columns=13, Rows=24;
    static bool isStickPress(const QString &id);
    static TilePlan defaults();
    static TilePlan compact(TilePlan plan);
    static bool move(TilePlan &plan,const QString &id,QPoint topLeft);
    static bool valid(const TilePlan &plan);
    static bool save(const QString &path,const TilePlan &plan);
    static TilePlan load(const QString &path);
    static bool append(TilePlan &plan,const QString &id,QSize size);
};
}
