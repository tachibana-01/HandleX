// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX · 2026-12-12
#pragma once
#include <QApplication>
#include <QLabel>
#include <QFrame>
#include <QBoxLayout>
#include <QPushButton>
#include <QStyle>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QTimer>
#include <QPointer>
#include <QScrollArea>
#include <QComboBox>
#include <QStackedWidget>
#include <QThread>
#include <functional>

namespace HX {
inline const QColor blue("#345DE8"), ink("#192641"), muted("#73829B"), mint("#00A47B");
inline QFont font(int px, int weight=400, bool digits=false)
{
    QFont f(digits?"Segoe UI":"Microsoft YaHei UI");
    f.setPixelSize(px);
    f.setWeight(QFont::Weight(weight));
    return f;
}
inline void paintMark(QPaintDevice &image,int size)
{
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size/40.,size/40.);
    QLinearGradient grad(3,0,32,38);
    grad.setColorAt(0,"#5088FF"); grad.setColorAt(1,"#2446D5");
    p.setBrush(grad); p.setPen(Qt::NoPen); p.drawRoundedRect(QRectF(0,0,40,40),11,11);
    p.setBrush(Qt::white);
    p.drawPolygon(QPolygonF{{7,10},{15,10},{33,30},{25,30}});
    p.drawPolygon(QPolygonF{{7,30},{15,30},{19,25},{15,20.5}});
    p.setBrush(QColor("#84F6D3"));
    p.drawPolygon(QPolygonF{{21,15},{25,10},{33,10},{25,19.5}});
}
inline QPixmap mark(int size)
{
    QPixmap image(size,size);
    image.fill(Qt::transparent);
    paintMark(image,size);
    return image;
}
inline QLabel *label(const QString &text, int size=13, int weight=400, QColor color=ink)
{
    auto *l=new QLabel(text);
    l->setFont(font(size,weight));
    l->setTextFormat(Qt::PlainText);
    l->setStyleSheet("background:transparent;border:none;color:"+color.name()+";");
    return l;
}
inline QPushButton *btn(const QString &s, QString role="base")
{
    auto *p=new QPushButton(s);
    p->setProperty("hx",role);
    p->setFont(font(13,500)); p->setCursor(Qt::PointingHandCursor);
    p->setMinimumHeight(34);
    p->setAutoDefault(false);
    return p;
}
inline void repaintStyle(QWidget *w)
{
    w->style()->unpolish(w); w->style()->polish(w); w->update();
}
inline QFrame *card()
{
    auto *w=new QFrame;
    w->setObjectName("hxCard");
    return w;
}
inline QFrame *rule()
{
    auto *l=new QFrame; l->setFixedHeight(1);
    l->setStyleSheet("background:#E7EBF3;border:0;");
    return l;
}
template<class L> L *layout(QWidget *parent=nullptr,int margin=0,int spacing=0)
{
    auto *l=new L(parent);
    l->setContentsMargins(margin,margin,margin,margin);
    l->setSpacing(spacing); return l;
}
inline void run(QObject *object, const std::function<void()> &fn)
{
    if (!object || !object->thread() || !object->thread()->isRunning()) return;
    if (object->thread()==QThread::currentThread()) fn();
    else QMetaObject::invokeMethod(object,fn,Qt::BlockingQueuedConnection);
}
inline const QString style=QStringLiteral(R"(
QWidget#hxBase, QWidget#hxBody {background:#F3F6FB; color:#192641;}
QFrame#hxCard {background:white; border:1px solid #E2E7F0; border-radius:16px;}
QFrame#hxTop {background:white; border:0; border-bottom:1px solid #E4E9F3;}
QPushButton[hx] {background:white; color:#344561; border:1px solid #DCE3EF; padding:0 13px; border-radius:8px;}
QPushButton[hx]:hover {background:#F1F5FF; color:#2A54D6; border-color:#B6C8FF;}
QPushButton[hx]:pressed {background:#E1EAFF;}
QPushButton[hx="primary"] {background:#345DE8; border:1px solid #345DE8; color:white;}
QPushButton[hx="primary"]:hover {background:#214CD4;color:white;}
QPushButton[hx="quiet"] {background:transparent; color:#455774; border:1px solid transparent; padding:0 10px;}
QPushButton[hx="quiet"]:hover {background:#EDF3FF; color:#335DE1;}
QPushButton[hx="nav"] {background:transparent;border:0; border-bottom:3px solid transparent;border-radius:0;color:#697791;padding:0 5px 2px;}
QPushButton[hx="nav"]:checked {color:#3159DC; border-color:#345DE8;}
QPushButton[hx="nav"]:hover {color:#345DE8;}
QPushButton[hx="danger"] {color:#C54B4E; background:#FFF5F5;border-color:#FFE0E2;}
QPushButton[hx="base"]:checked, QPushButton[hx="quiet"]:checked {background:#EAF0FF;color:#2655D9; border-color:#BACBFF;}
QPushButton[hx]:disabled {color:#AEB8C9;background:#F5F7FB;border-color:#EFF2F8;}
QPushButton[hx]:focus {border-color:#87A3FF;}
QComboBox[hx], QDoubleSpinBox[hx], QSpinBox[hx], QLineEdit[hx] {
background:#F6F8FC;border:1px solid #DFE6F2;border-radius:7px;min-height:32px;padding:0 8px;color:#22314D;font:13px "Microsoft YaHei UI";}
QComboBox[hx], QDoubleSpinBox[hx], QSpinBox[hx] {padding-right:22px;}
QComboBox[hx]:hover, QDoubleSpinBox[hx]:focus, QSpinBox[hx]:focus, QLineEdit[hx]:focus {border-color:#9DB2F6;}
QComboBox[hx] QAbstractItemView {background:white; color:#213557; selection-color:#294FD3;selection-background-color:#EAF0FF;padding:4px;outline:0;}
QSlider[hx]::groove:horizontal {height:5px; background:#E9EDF6; border-radius:2px;}
QSlider[hx]::sub-page:horizontal {background:#5279F1;border-radius:2px;}
QSlider[hx]::handle:horizontal {background:white; width:12px; border:2px solid #345DE8; margin:-6px 0; border-radius:8px;}
QScrollArea[hx] {background:transparent;border:none;}
QScrollArea[hx] QScrollBar:vertical {border:0;background:transparent;width:7px;}
QScrollArea[hx] QScrollBar::handle:vertical {background:#C9D4E5;border-radius:3px; min-height:30px;}
QScrollArea[hx] QScrollBar::add-line:vertical,QScrollArea[hx] QScrollBar::sub-line:vertical {height:0;}
QScrollArea[hx] QScrollBar::add-page:vertical,QScrollArea[hx] QScrollBar::sub-page:vertical {background:transparent;}
QMenu#hxMenu {background:white;color:#22314D;border:1px solid #DCE3EF;padding:6px;font:13px "Microsoft YaHei UI";}
QMenu#hxMenu::item {padding:8px 22px 8px 14px;border-radius:6px;}
QMenu#hxMenu::item:selected {background:#EDF2FF;color:#2E54D2;}
QMenu#hxMenu::item:disabled {color:#AAB4CA;}
QMenu#hxMenu::separator {height:1px; background:#EBEFF5;margin:5px;}
QWidget#hxAdvanced QScrollArea {border:0;background:white;}
QWidget#hxAdvanced QScrollArea > QWidget > QWidget {background:white;}
QWidget#hxAdvanced QGroupBox {background:#F7F9FD;border:1px solid #E3E9F4;border-radius:10px;margin-top:10px;padding:12px 4px 5px;color:#3B5074;font:13px "Microsoft YaHei UI";}
QWidget#hxAdvanced QGroupBox::title {subcontrol-origin:margin;left:12px;padding:0 5px;}
QWidget#hxAdvanced QPushButton {background:white;color:#334B70;min-height:30px;padding:0 10px;border:1px solid #DCE4F0;border-radius:7px;font:13px "Microsoft YaHei UI";}
QWidget#hxAdvanced QGroupBox QPushButton {padding:0 4px;}
QWidget#hxAdvanced QPushButton::menu-indicator {image:url(:/images/hx-down.png);width:13px;height:13px;subcontrol-position:center right;}
QWidget#hxAdvanced QPushButton:hover {background:#EDF3FF;border-color:#A0B7FE;}
QWidget#hxAdvanced QPushButton[setActive=true], QWidget#hxAdvanced QPushButton:checked {background:#345DE8;color:white;border-color:#345DE8;}
QWidget#hxAdvanced FlashButtonWidget[hxAbsent=true] {background:#F7F9FC;color:#73829B;}
QWidget#hxAdvanced FlashButtonWidget:checked {background:#007F67;color:white;}
QWidget#hxAdvanced QPushButton:disabled {color:#96A3B7;}
)");
}
