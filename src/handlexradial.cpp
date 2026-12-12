// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX 001 · 2026-12-12
#include "handlexradial.h"
#include <QStringList>
#include <algorithm>

namespace HandleXRadial {
Curve::Curve()
{
    QVector<QPointF> defaults;
    for (std::size_t i=0; i<=last; ++i)
        defaults.append({positions[i], speeds[i]});
    set(defaults);
}

bool Curve::set(const QVector<QPointF> &p)
{
    if (p.size()<2 || p.size()>limit || p.front()!=QPointF(0,0) || p.back()!=QPointF(1,1))
        return false;
    for (int i=0; i<p.size(); ++i) {
        if (!std::isfinite(p[i].x()) || !std::isfinite(p[i].y()) ||
            (i && (p[i].x()-p[i-1].x()<1e-6 || p[i].y()<p[i-1].y())))
            return false;
    }
    knots=p;
    slopes.fill(0, p.size());
    for (int i=1; i+1<p.size(); ++i) {
        double a=p[i].x()-p[i-1].x(), b=p[i+1].x()-p[i].x();
        double l=(p[i].y()-p[i-1].y())/a, r=(p[i+1].y()-p[i].y())/b;
        if (l>0 && r>0)
            slopes[i]=3*(a+b)/((2*b+a)/l+(2*a+b)/r);
    }
    return true;
}

double Curve::evaluate(double u) const
{
    if (!(u>0)) return 0;
    if (u>=1) return 1;
    const auto next=std::lower_bound(knots.cbegin()+1, knots.cend(), u,
                                     [](QPointF p, double x) { return p.x()<x; });
    const auto i=next-knots.cbegin()-1;
    const double h=knots[i+1].x()-knots[i].x();
    const double t=(u-knots[i].x())/h, s=1-t;
    return knots[i].y()+t*t*(1+2*s)*(knots[i+1].y()-knots[i].y())
           + h*t*s*(s*slopes[i]-t*slopes[i+1]);
}

QString Curve::encode() const
{
    QStringList values;
    for (const auto &p:knots)
        values << QString::number(p.x(),'g',17)+","+QString::number(p.y(),'g',17);
    return values.join(' ');
}

bool Curve::decode(const QString &data)
{
    if (data.size()>4096) return false;
    QVector<QPointF> values;
    for (const auto &v:data.simplified().split(' ')) {
        auto xy=v.split(',');
        if (xy.size()!=2) return false;
        bool a,b;
        QPointF p(xy[0].toDouble(&a), xy[1].toDouble(&b));
        if (!a || !b) return false;
        values.append(p);
    }
    return set(values);
}
}
