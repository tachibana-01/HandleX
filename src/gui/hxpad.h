// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX · 2026-12-12
#pragma once
#include "hxui.h"
#include <array>
namespace HX {
enum Control { A,B,X,Y,View,Home,Menu,L3,R3,LB,RB,Up,Down,Left,Right,Unused,M1,M2,Turbo,Fn,LT,RT,LS,RS,Count };
inline const QStringList names={"A","B","X","Y","View","Home","Menu","L3","R3","LB","RB","↑","↓","←","→","","M1","M2","Turbo","Fn","LT","RT","左摇杆","右摇杆"};
inline const int order[]={LS,RS,LT,RT,LB,RB,L3,R3,A,B,X,Y,Up,Down,Left,Right,M1,M2,View,Menu,Home,Turbo,Fn};
struct State {
    std::array<bool,Count> pressed{};
    std::array<QPointF,2> axis{};
    std::array<double,2> triggers{};
    int set=0;
    bool operator==(const State &s) const {return pressed==s.pressed && axis==s.axis && triggers==s.triggers && set==s.set;}
};

class Pad:public QWidget
{
    std::array<QRectF,Count> hits{};
    int over=-1;
    double scale=1;
    QPointF offset;
    int hit(QPointF pos) const;
public:
    State state;
    std::array<bool,Count> available{};
    std::array<QString,Count> bindings{};
    int focusId=-1;
    std::function<void(int)> edit;
    std::function<void(int)> highlight;
    Pad();
protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void leaveEvent(QEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
};

class BindingRow:public QPushButton
{
public:
    int id;
    QString output;
    bool down=false, focused=false, assigned=false;
    BindingRow(int i);
    void setAction(const QString &action);
protected:
    void paintEvent(QPaintEvent *) override;
};
}
