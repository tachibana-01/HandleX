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

#include "flashbuttonwidget.h"
#include "hxtiles.h"

#include <QDebug>
#include <QFontMetrics>
#include <QPaintEvent>
#include <QStylePainter>
#include <QStyleOptionButton>
#include <QStyle>
#include <QWidget>

FlashButtonWidget::FlashButtonWidget(QWidget *parent)
    : QPushButton(parent)
{
    isflashing = false;
    m_displayNames = false;
}

FlashButtonWidget::FlashButtonWidget(bool displayNames, QWidget *parent)
    : QPushButton(parent)
{
    isflashing = false;
    m_displayNames = displayNames;
}

void FlashButtonWidget::flash()
{
    if(isflashing==true)return;
    isflashing=true;
    if(isVisible()) update();
}

void FlashButtonWidget::unflash()
{
    if(isflashing==false)return;
    isflashing=false;
    if(isVisible()) update();
}

void FlashButtonWidget::refreshLabel()
{
    QString new_label = generateLabel();
    new_label.replace("[无按键]","未分配");
    if(property("hxAbsent").toBool())new_label+="  ·  未接入";
    if(text()==new_label)return;
    setText(new_label);
    if(!property("hxAbsent").toBool()) setToolTip(new_label);

    qDebug() << "label has been set: " << new_label;
}

bool FlashButtonWidget::isButtonFlashing() { return isflashing; }

void FlashButtonWidget::toggleNameDisplay()
{
    m_displayNames = !m_displayNames;
    refreshLabel();
}

void FlashButtonWidget::setDisplayNames(bool display) { m_displayNames = display; }

bool FlashButtonWidget::isDisplayingNames() { return m_displayNames; }

void FlashButtonWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    // Keep the widget font and style stable while drawing long sequences.
    if(HX::paintMappedTile(this))return;
    QStylePainter painter(this);
    QStyleOptionButton option;
    initStyleOption(&option);
    if(isflashing)option.state|=QStyle::State_On;
    const int iconSpace=option.icon.isNull()?0:option.iconSize.width()+5;
    const int available=style()->subElementRect(QStyle::SE_PushButtonContents,&option,this).width()-iconSpace;
    if(available>0)option.text=fontMetrics().elidedText(option.text,Qt::ElideRight,available);
    painter.drawControl(QStyle::CE_PushButton,option);
}

void FlashButtonWidget::retranslateUi() { refreshLabel(); }

bool FlashButtonWidget::ifDisplayNames() { return m_displayNames; }
