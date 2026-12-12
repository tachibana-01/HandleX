// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX addition to AntiMicroX 3.6.2, 2026-12-12.
#pragma once

#include <cmath>
#include <cstddef>
#include <QPointF>
#include <QVector>
#include <QString>

namespace HandleXRadial
{
// Positions in the active interval. For V1 this maps 12.5%..75% of
// physical travel to 0..1, keeping the original targets at 20%, 30%, etc.
inline constexpr double positions[] = {0, .12, .28, .44, .60, .68, .76, .92, 1};
inline constexpr double speeds[] = {0, .11, .23, .39, .60, .82, .93, .99, 1};
inline constexpr std::size_t last = sizeof(positions) / sizeof(double) - 1;
static_assert(sizeof(positions) == sizeof(speeds));

// Weighted harmonic mean of adjacent slopes (monotone cubic Hermite).
// The horizontal end tangents join the dead zone and the plateau smoothly.
class Curve
{
    QVector<QPointF> knots;
    QVector<double> slopes;
public:
    Curve();
    const QVector<QPointF> &points() const { return knots; }
    bool set(const QVector<QPointF> &p);
    double evaluate(double u) const;
    QString encode() const;
    bool decode(const QString &data);
    static constexpr int limit = 48;
};

inline const Curve &preset()
{
    static const Curve v1;
    return v1;
}

inline double speed(double u)
{
    return preset().evaluate(u);
}

// Project one common radial speed back onto the original unit direction.
// Use raw axes here so the dead zone is applied exactly once.
inline double component(double axis, double other, int deadZone, int maxZone, const Curve &curve = preset())
{
    const double radius = std::hypot(axis, other);
    if (radius <= deadZone || maxZone <= deadZone)
        return 0;
    return curve.evaluate((radius - deadZone) / (maxZone - deadZone)) * std::abs(axis) / radius;
}
}
