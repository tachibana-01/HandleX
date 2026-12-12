// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX · 2026-12-12
#pragma once
#include "handlexradial.h"
#include "hxui.h"

class QSpinBox;
class QDoubleSpinBox;
class QSlider;
class HXPlot;
struct HXShape {
    HandleXRadial::Curve curve;
    int dead=4096, full=24575, speed=86;
    bool linearWheel=false, storedWheel=false;
    double start() const {return dead/32767.;}
    double end() const {return full/32767.;}
    double x(double t) const {return start()+(end()-start())*t;}
    double t(double x) const {return full>dead?(x-start())/(end()-start()):0.;}
    double value(double x) const {return linearWheel?qBound(0.,t(x),1.):curve.evaluate(t(x));}
    bool operator==(const HXShape &o) const {
        return linearWheel==o.linearWheel && storedWheel==o.storedWheel && dead==o.dead && full==o.full && speed==o.speed && curve.points()==o.curve.points();
    }
};

class HXCurveEditor : public QWidget
{
public:
    explicit HXCurveEditor(QWidget *parent=nullptr);
    void load(int side, const HXShape &data, int mapping, bool radial, int scrollCode=0);
    bool trigger() const {return side>=2;}
    void live(double radius);
    void stopPreview();
    void setPaused(bool paused);
    void setOutputState(bool inBackground, bool available, bool inspecting);
    int side=0;
    std::function<void(int)> selectSide;
    std::function<void(const HXShape &, bool)> apply;
    std::function<void(bool)> preview;
    std::function<void()> directions;
protected:
    bool eventFilter(QObject *,QEvent *) override;
    void wheelEvent(QWheelEvent *) override;
private:
    QMetaObject::Connection movement;
    double travel=0, peak=0;
    qint64 lastTravel=-1;
    HXPlot *plot;
    QPushButton *choose[4], *test, *enable, *undo, *redo, *erase, *pen, *reset, *advanced;
    QComboBox *presets;
    QWidget *samples;
    QLabel *sampleRates[3];
    QLabel *scope;
    bool background=false, ready=true, inspecting=false;
    QLabel *status, *current, *pointTitle, *guide, *legendTitle, *axisTitle, *panelTitle, *param[3], *pointX, *pointY;
    QSlider *bars[3];
    QDoubleSpinBox *values[3], *px, *py;
    HXShape shape, original;
    bool syncing=false, armed=false, paused=false;
    int mapping=0, wheelCode=0, received=0;
    QVector<HXShape> past, future;
    void sync();
    void commit();
    void step(bool forward);
    void preset(int index);
    void checkpoint();
    void refreshButtons();
    QString trialText() const;
};
