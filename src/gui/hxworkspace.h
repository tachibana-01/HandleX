// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX · 2026-12-12
#pragma once
#include "hxcurve.h"
#include "hxpad.h"
namespace HX { class TileStudio; }
class JoyTabWidget;
class InputDevice;
class JoyButton;
class SetJoystick;
class QLineEdit;

class HandleXWorkspace : public QWidget
{
public:
    HandleXWorkspace(JoyTabWidget *host, QWidget *legacy);
    ~HandleXWorkspace() override;
    HX::TileStudio *tiles = nullptr;
    void reload();
    void setPaused(bool on);
    bool isPaused() const {return paused;}
    void updateGate();
    QString statusSummary() const { return summary; }
    std::function<void()> statusChanged;
    bool editingLayout() const;
protected:
    void showEvent(QShowEvent *) override;
    void hideEvent(QHideEvent *) override;
    bool eventFilter(QObject *, QEvent *) override;
private:
    JoyTabWidget *tab;
    QPointer<InputDevice> device;
    QStackedWidget *pages;
    QPushButton *nav[3], *pause, *locate, *save, *advancedStick;
    QLabel *count, *level[4], *hint, *layer, *link;
    QPushButton *condition;
    QFrame *led;
    QString summary, identifier;
    QComboBox *filter;
    QLineEdit *search;
    QScrollArea *list;
    HX::Pad *pad;
    HX::BindingRow *rows[HX::Count]{};
    HXCurveEditor *editor;
    QTimer poll, reevaluate, heartbeat;
    enum class Activity { Normal, Paused, Dialog, Locate, Layout, Curve, Trial };
    Activity activity=Activity::Normal;
    bool hasDialog=false, stalled=false, monitored=false, empty=false;
    int guard=0, lastGate=-2, lastSet=-1;
    bool paused=false, trying=false, changing=false;
    QWidget *buildMap();
    void changePage(int page,int side=-1);
    void settingsMenu(QWidget *at);
    void profileMenu(QWidget *at);
    void profile(int mode);
    void tick();
    void showRows();
    void refreshBindings();
    void refreshState();
    void syncWindows();
    void finishActivity();
    void openBinding(int id);
    void quickChange(int id, int mouse, int key);
    void advanced(int id);
    void readCurve(int side);
    void updateCurve(const HXShape &shape,bool assign);
};
