// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX 004 | 2026-12-12
#pragma once
#include "hxtilelayout.h"
#include <QPointer>
#include <QStackedWidget>
#include <QWidget>

class FlashButtonWidget;
class QGridLayout;
class QPushButton;
class InputDevice;

namespace HX {
class TileStudio;
class TileEditor;
bool paintMappedTile(FlashButtonWidget *button);

class TileBoard final:public QWidget {
public:
    TileBoard(TileStudio *studio,QGridLayout *outer);
    void add(QWidget *control,const QString &id,QSize span={1,1});
    void arrange();
protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
private:
    TileStudio *studio;
    QMap<QString,QWidget *> controls;
};

// A single editor serves every set. Replacing a mapping page cannot invalidate a drag.
class TileStudio final:public QStackedWidget {
public:
    TileStudio(InputDevice *device,QWidget *legacy,QPushButton *open);
    TileBoard *createBoard(int set,QGridLayout *outer);
    bool editing() const {return currentIndex()==1;}
    void finish(bool save);
private:
    friend class TileBoard;
    friend class TileEditor;
    QString path;
    TilePlan saved;
    QMap<int,QPointer<TileBoard>> boards;
    TileEditor *editor=nullptr;
    void begin();
};
}
