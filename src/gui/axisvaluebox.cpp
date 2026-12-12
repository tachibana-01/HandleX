/* antimicrox Gamepad to KB+M event mapper
 * Copyright (C) 2015 Travis Nickles <nickles.travis@gmail.com>
 * Copyright (C) 2020 Jagoda Górska <juliagoda.pl@protonmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "axisvaluebox.h"

#include "globalvariables.h"
#include "joyaxis.h"

#include <qdrawutil.h>

#include <QDebug>
#include <QPaintEvent>
#include <QPainter>
#include <QResizeEvent>

AxisValueBox::AxisValueBox(QWidget *parent)
    : QWidget(parent)
{
    m_axis = nullptr;
    m_deadZone = 0;
    m_maxZone = 0;
    joyValue = 0;
    m_throttle = 0;
}

void AxisValueBox::setThrottle(int throttle)
{
    qDebug() << "throttle value at start of function setThrottle: " << throttle;

    if ((throttle <= static_cast<int>(JoyAxis::PositiveHalfThrottle)) &&
        (throttle >= static_cast<int>(JoyAxis::NegativeHalfThrottle)))
    {
        qDebug() << "throttle variable has been set in setThrottle with: " << throttle;

        m_throttle = throttle;
        setValue(joyValue);
    }

    update();
}

void AxisValueBox::setValue(int value)
{
    qDebug() << "Value for axis from value box at start is: " << value;
    qDebug() << "throttle variable has value: " << m_throttle;

    if ((value >= GlobalVariables::JoyAxis::AXISMIN) && (value <= GlobalVariables::JoyAxis::AXISMAX))
    {
        qDebug() << "Value for axis from value box is between : " << GlobalVariables::JoyAxis::AXISMIN << " and "
                 << GlobalVariables::JoyAxis::AXISMAX;

        switch (m_throttle)
        {
        case -2:
            this->joyValue = (value <= 0) ? value : (-value);
            break;

        case -1:
            this->joyValue = ((value + GlobalVariables::JoyAxis::AXISMIN) / 2);
            break;

        case 0:
            this->joyValue = value;
            break;

        case 1:
            this->joyValue = (value + GlobalVariables::JoyAxis::AXISMAX) / 2;
            break;

        case 2:
            this->joyValue = (value >= 0) ? value : (-value);
            break;
        }
    }

    update();
}

void AxisValueBox::setValue(JoyAxis *axis, int value)
{
    m_axis = axis;

    qDebug() << "Value for axis from value box at start is: " << value;
    qDebug() << "throttle variable has value: " << m_throttle;

    if ((value >= GlobalVariables::JoyAxis::AXISMIN) && (value <= GlobalVariables::JoyAxis::AXISMAX))
    {
        qDebug() << "Value for axis from value box is between : " << GlobalVariables::JoyAxis::AXISMIN << " and "
                 << GlobalVariables::JoyAxis::AXISMAX;

        switch (m_throttle)
        {
        case -2:
            this->joyValue = (value <= 0) ? value : (-value);
            break;

        case -1:
            this->joyValue = ((value + GlobalVariables::JoyAxis::AXISMIN) / 2);
            break;

        case 0:
            this->joyValue = value;
            break;

        case 1:
            this->joyValue = (value + GlobalVariables::JoyAxis::AXISMAX) / 2;
            break;

        case 2:
            this->joyValue = (value >= 0) ? value : (-value);
            break;
        }
    }

    update();
}

void AxisValueBox::setDeadZone(int deadZone)
{
    if ((deadZone >= GlobalVariables::JoyAxis::AXISMIN) && (deadZone <= GlobalVariables::JoyAxis::AXISMAX))
    {
        m_deadZone = deadZone;
    }

    update();
}

void AxisValueBox::setDeadZone(JoyAxis *axis, int deadZone)
{
    m_axis = axis;

    if ((deadZone >= GlobalVariables::JoyAxis::AXISMIN) && (deadZone <= GlobalVariables::JoyAxis::AXISMAX))
    {
        m_deadZone = deadZone;
    }

    update();
}

int AxisValueBox::getDeadZone() { return m_deadZone; }

void AxisValueBox::setMaxZone(int maxZone)
{
    if ((maxZone >= GlobalVariables::JoyAxis::AXISMIN) && (maxZone <= GlobalVariables::JoyAxis::AXISMAX))
    {
        m_maxZone = maxZone;
    }

    update();
}

void AxisValueBox::setMaxZone(JoyAxis *axis, int maxZone)
{
    m_axis = axis;

    if ((maxZone >= GlobalVariables::JoyAxis::AXISMIN) && (maxZone <= GlobalVariables::JoyAxis::AXISMAX))
    {
        m_maxZone = maxZone;
    }

    update();
}

int AxisValueBox::getMaxZone() { return m_maxZone; }

int AxisValueBox::getJoyValue() { return joyValue; }

int AxisValueBox::getThrottle() { return m_throttle; }

void AxisValueBox::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter paint(this);

    paint.setRenderHint(QPainter::Antialiasing);
    const bool split=m_throttle==0;
    const bool negative=m_throttle<0;
    const double length=split?width()/2.-7:width()-6.;
    if(length<=1 || height()<6)return;
    const double y=height()/2.;
    const double half=qMin(6.,y-2);
    const QColor dead("#899BC0"),active("#345DE8"),full("#00A47B");
    auto bar=[&](double origin,int sign){
        paint.save();
        paint.translate(origin,y);paint.scale(sign,1);
        paint.setPen(Qt::NoPen);paint.setBrush(QColor("#DFE7F4"));
        paint.drawRoundedRect(QRectF(0,-half,length,2*half),half,half);
        auto pos=[&](int v){return length*qBound(0.,qAbs(v)/double(getMaxAxValue()),1.);};
        if(joyValue*sign>0){
            const double w=pos(joyValue);
            paint.setBrush(qAbs(joyValue)<=m_deadZone?dead:qAbs(joyValue)>=m_maxZone?full:active);
            paint.drawRoundedRect(QRectF(0,-half,w,2*half),qMin(half,w*.5),half);
        }
        auto mark=[&](int value,QColor color){
            double x=pos(value);
            paint.setPen(QPen(color,2,Qt::SolidLine,Qt::RoundCap));
            paint.drawLine(QPointF(x,-y+2),QPointF(x,y-2));
        };
        mark(m_deadZone,active);mark(m_maxZone,full);paint.restore();
    };
    if(split||negative)bar(split?width()/2.-4:width()-3,-1);
    if(split||!negative)bar(split?width()/2.+4:3,1);
}

int AxisValueBox::getMaxAxValue() { return GlobalVariables::JoyAxis::AXISMAX; }

int AxisValueBox::getMinAxValue() { return GlobalVariables::JoyAxis::AXISMIN; }
