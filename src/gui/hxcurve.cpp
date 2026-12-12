// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX · 2026-12-12
#include "hxcurve.h"
#include "hxdesign.h"
#include "joybuttonmousehelper.h"
#include "joybuttontypes/joybutton.h"
#include <QSlider>
#include <QDoubleSpinBox>
#include <QMessageBox>
#include <QKeyEvent>
#include <QToolTip>
#include <QWheelEvent>
#include <optional>
#include <algorithm>
#include <cmath>

namespace {
// Session-only, never touches the Windows clipboard or changes the target bindings.
std::optional<HXShape> copiedShape[2];
// Knots use the active travel between the two user-selected thresholds.
const QVector<QPointF> scrollProfiles[]={
    {{0,0},{.1,.04},{.25,.105},{.475,.30},{.70,.59},{.86,.84},{.95,.96},{1,1}},
    {{0,0},{.15,.15},{.35,.35},{.5,.5},{.7,.7},{.9,.9},{1,1}},
    {{0,0},{.15,.21},{.35,.51},{.55,.78},{.75,.935},{1,1}}
};
QString wheelRate(double value) {return QString::number(value,'f',1)+" 格/秒";}
const QVector<QPointF> options[]={
    {{0,0},{.035,.035},{.965,.965},{1,1}},
    {{0,0},{.2,.04},{.45,.18},{.75,.56},{1,1}},
    {{0,0},{.15,.15},{.45,.66},{.78,.95},{1,1}}
};
QString pct(double f) {return QString::number(f*100,'f',1)+"%";}
QDoubleSpinBox *number(QWidget *parent, bool percent=true)
{
    auto *s=new QDoubleSpinBox(parent);
    s->setProperty("hx",true);
    s->setRange(0,percent?100:300);
    s->setDecimals(percent?1:0);
    s->setSingleStep(percent?.5:1);
    if (percent) s->setSuffix("%");
    s->setKeyboardTracking(false);
    s->setFixedWidth(94);
    return s;
}
}

class HXPlot final : public QWidget
{
    HXShape &d;
    QPointF hover{-1,-1};
    bool dragging=false;
    QVector<QPointF> stroke;
    QRectF area() const {return QRectF(45,18,width()-66,height()-55);}
    QPointF screen(double x,double y) const {
        auto a=area();return {a.left()+x*a.width(),a.bottom()-y*a.height()};
    }
    QPointF percent(QPointF p) const {
        auto a=area();
        return {qBound(0.,(p.x()-a.left())/a.width(),1.),qBound(0.,(a.bottom()-p.y())/a.height(),1.)};
    }
    int near(QPointF pos) const {
        const auto &v=d.curve.points();
        int best=-1;
        double length=12;
        for(int i=0;i<v.size();++i) {
            double dist=QLineF(pos,screen(d.x(v[i].x()),v[i].y())).length();
            if(dist<length){length=dist;best=i;}
        }
        return best;
    }
public:
    explicit HXPlot(HXShape &data):d(data) {
        setMouseTracking(true); setFocusPolicy(Qt::StrongFocus);
        setMinimumSize(320,205); setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        setAccessibleName("响应曲线 · 单击添加，拖动调节，右键删除");
    }
    int selected=-1;
    void resetInteraction() {
        dragging=false;dragRecorded=false;stroke.clear();hover={-1,-1};
    }
    bool drawMode=false,wheel=false,compatible=true;
    bool editable() const { return !wheel||(compatible&&!d.linearWheel); }
    double radius=0;
    std::function<void()> before, changed, select;
    bool interior() const {return editable()&&selected>0 && selected+1<d.curve.points().size();}
    void syncPointer() {
        // Qt's Windows backend resolves these shapes through the active system scheme.
        // Keep the move cursor during a drag even when the point hits a constraint.
        Qt::CursorShape shape=Qt::ArrowCursor;
        if(!editable())shape=Qt::ArrowCursor;
        else if(dragging)shape=drawMode?Qt::CrossCursor:Qt::SizeAllCursor;
        else if(drawMode){
            if(area().contains(hover))shape=Qt::CrossCursor;
        } else {
            const int at=near(hover);
            const auto &points=d.curve.points();
            if(at>0 && at+1<points.size())shape=Qt::SizeAllCursor;
            else if(at<0 && area().contains(hover) && points.size()<HandleXRadial::Curve::limit){
                const double x=percent(hover).x();
                if(x>d.start() && x<d.end())shape=Qt::CrossCursor;
            }
        }
        if(shape==Qt::ArrowCursor){
            if(testAttribute(Qt::WA_SetCursor))unsetCursor();
        } else if(cursor().shape()!=shape)setCursor(shape);
    }
    void remove() {
        if(!interior())return;
        before(); auto v=d.curve.points(); v.removeAt(selected);
        selected=-1; d.curve.set(v); changed();
    }
    void movePoint(QPointF p) {
        if(!interior())return;
        auto v=d.curve.points();
        auto a=v[selected-1], b=v[selected+1];
        const double gap=std::min(.004,(b.x()-a.x())/3);
        v[selected]={qBound(a.x()+gap,d.t(p.x()),b.x()-gap), qBound(a.y(),p.y(),b.y())};
        if(d.curve.set(v))changed();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        auto a=area();
        p.setFont(HX::font(12,500,true));
        p.fillRect(QRectF(screen(0,1),screen(d.start(),0)),QColor("#F1F4F9"));
        p.fillRect(QRectF(screen(d.end(),1),screen(1,0)),QColor("#F0F9F7"));
        for(int i=0;i<=10;++i) {
            double f=i/10.;
            p.setPen(QPen(i%2?QColor("#F0F3F8"):QColor("#E4EAF4"),1));
            p.drawLine(screen(f,0),screen(f,1));p.drawLine(screen(0,f),screen(1,f));
            if(i%2==0) {
                p.setPen(HX::muted);
                auto text=QString::number(i*10)+"%";
                QString speed=wheel?QString::number(f*d.speed,'f',d.speed%5?1:0):text;
                p.drawText(QRectF(0,screen(0,f).y()-10,37,20),Qt::AlignRight|Qt::AlignVCenter,speed);
                p.drawText(QRectF(screen(f,0).x()-21,a.bottom()+7,42,22),Qt::AlignCenter,text);
            }
        }
        p.setPen(QPen(QColor("#9EAECB"),1,Qt::DashLine));
        p.drawLine(screen(d.start(),0),screen(d.start(),1));
        p.setPen(QPen(HX::mint,1,Qt::DashLine));p.drawLine(screen(d.end(),0),screen(d.end(),1));
        p.setFont(HX::font(11));
        p.setPen(HX::muted);
        if(d.start()*a.width()>32)p.drawText(QRectF(screen(0,.92),screen(d.start(),.72)),Qt::AlignCenter,wheel?"留空":"死区");
        p.setPen(QColor("#268C7E"));
        if((1-d.end())*a.width()>37)p.drawText(QRectF(screen(d.end(),.92),screen(1,.72)),Qt::AlignCenter,"满速");
        if(wheel&&!compatible){
            p.fillRect(a,QColor(250,252,255,218));
            p.setFont(HX::font(15,600));p.setPen(HX::ink);
            p.drawText(a.adjusted(6,0,-6,-34),Qt::AlignCenter,"当前扳机未使用独立的纵向滚轮映射");
            p.setFont(HX::font(13));p.setPen(HX::muted);
            p.drawText(a.adjusted(6,34,-6,0),Qt::AlignCenter,"可在按键映射中选择滚轮向上或向下");
            return;
        }
        QPainterPath path; path.moveTo(screen(0,0));
        int n=std::max(200,width()*2);
        for(int i=1;i<=n;++i){const double x=double(i)/n;path.lineTo(screen(x,d.value(x)));}
        auto fill=path;fill.lineTo(screen(1,0));fill.closeSubpath();
        QLinearGradient g(a.topLeft(),a.bottomLeft());g.setColorAt(0,QColor(66,103,249,58));g.setColorAt(1,QColor(66,103,249,5));
        p.fillPath(fill,g);p.setPen(QPen(HX::blue,3.3,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.drawPath(path);
        const auto &v=d.curve.points();
        for(int i=0;editable()&&i<v.size();++i){
            auto pt=screen(d.x(v[i].x()),v[i].y());
            if(i==selected){p.setPen(Qt::NoPen);p.setBrush(QColor(47,85,238,35));p.drawEllipse(pt,12,12);}
            p.setBrush(i==selected?HX::blue:QColor(Qt::white)); p.setPen(QPen(HX::blue,2.3));p.drawEllipse(pt,5.2,5.2);
        }
        if(!stroke.isEmpty()){
            QPolygonF poly;for(auto z:stroke)poly<<screen(d.x(z.x()),z.y());
            p.setPen(QPen(HX::mint,3));p.drawPolyline(poly);
        }
        auto marker=screen(radius,d.value(radius));
        p.setPen(QPen(HX::mint,1.3,Qt::DashLine));p.drawLine(marker,screen(radius,0));
        p.setBrush(HX::mint);p.setPen(QPen(Qt::white,2));p.drawEllipse(marker,6,6);
        if(a.contains(hover) && !drawMode){
            double x=percent(hover).x();
            int at=editable()?near(hover):-1;
            if(at>=0)x=d.x(v[at].x());
            auto pos=screen(x,d.value(x));
            p.setPen(QPen(QColor("#99A9CF"),1,Qt::DashLine));
            p.drawLine(pos,screen(x,0));
            double w=wheel?168:122;
            auto box=QRectF(qBound(a.left(),pos.x()-w/2,a.right()-w),pos.y()<a.top()+40?pos.y()+15:pos.y()-41,w,28);
            p.setPen(Qt::NoPen);p.setBrush(HX::ink);p.drawRoundedRect(box,7,7);
            p.setPen(Qt::white);p.setFont(HX::font(12,600,!wheel));
            p.drawText(box,Qt::AlignCenter,pct(x)+"  →  "+(wheel?wheelRate(d.speed*d.value(x)):pct(d.value(x))));
        }
    }
    void mousePressEvent(QMouseEvent *e) override {
        if(!editable()||!area().adjusted(-6,-6,6,6).contains(e->position()))return;
        hover=e->position(); selected=near(hover);
        if(e->button()==Qt::RightButton){remove();select();return;}
        if(e->button()!=Qt::LeftButton)return;
        auto z=percent(hover);
        if(drawMode) {
            stroke={{0,0}};dragging=true;
            mouseMoveEvent(e);return;
        }
        auto v=d.curve.points();
        if(selected<0){
            double u=d.t(z.x());
            if(u<=0 || u>=1 || v.size()>=HandleXRadial::Curve::limit)return;
            int i=1;while(i<v.size() && v[i].x()<u)++i;
            if(u-v[i-1].x()<.004 || v[i].x()-u<.004)return;
            before();v.insert(i,QPointF(u,qBound(v[i-1].y(),z.y(),v[i].y())));
            d.curve.set(v);selected=i;dragRecorded=true;changed();
        }
        dragging=interior(); select();update();
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        hover=e->position();
        syncPointer();
        auto pt=percent(hover);
        if(dragging && drawMode && editable()) {
            double t=d.t(pt.x());
            if(t>=stroke.last().x()+.023 && t<.997 && stroke.size()<HandleXRadial::Curve::limit-1)
                stroke.append({t,std::max(stroke.last().y(),pt.y())});
        } else if(dragging && editable()){
            if(!dragRecorded){before();dragRecorded=true;}
            movePoint(pt);
        }
        update();
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        dragging=false;dragRecorded=false;
        if(editable() && stroke.size()>2) {
            stroke.append({1,1});before();d.curve.set(stroke);selected=-1;changed();
        }
        hover=rect().contains(e->position().toPoint())?e->position():QPointF(-1,-1);
        stroke.clear();syncPointer();update();
    }
    void leaveEvent(QEvent *) override {hover={-1,-1};syncPointer();update();}
    bool dragRecorded=false;
    void keyPressEvent(QKeyEvent *e) override {
        if(e->key()==Qt::Key_Delete || e->key()==Qt::Key_Backspace)remove();
        else QWidget::keyPressEvent(e);
    }
};
HXCurveEditor::HXCurveEditor(QWidget *parent):QWidget(parent)
{
    auto *row=HX::layout<QHBoxLayout>(this,0,16);
    auto *graph=HX::card();row->addWidget(graph,1);
    auto *box=HX::layout<QVBoxLayout>(graph,19,10);
    auto *tools=HX::layout<QHBoxLayout>(nullptr,0,6);box->addLayout(tools);
    const QStringList devices={"左摇杆","右摇杆","LT 左扳机","RT 右扳机"};
    for(int i=0;i<4;i++){
        choose[i]=HX::btn(devices[i]);choose[i]->setCheckable(true);
        choose[i]->setStyleSheet("QPushButton{padding:0 9px;}");
        tools->addWidget(choose[i]);
        connect(choose[i],&QPushButton::clicked,this,[=]{
            if(i!=side) {stopPreview();selectSide(i);} else choose[i]->setChecked(true);
        });
    }
    tools->addStretch();
    pen=HX::btn("手绘");pen->setCheckable(true);tools->addWidget(pen);
    undo=HX::btn("撤销","quiet"); redo=HX::btn("重做","quiet");
    undo->setIcon(HX::icon(HX::Back));redo->setIcon(HX::icon(HX::Forward));
    pen->setIcon(HX::icon(HX::Pen));
    tools->addWidget(undo);tools->addWidget(redo);
    auto *legend=HX::layout<QHBoxLayout>();box->addLayout(legend);
    legendTitle=HX::label("速度占比",12,500,HX::muted);legend->addWidget(legendTitle);legend->addStretch();
    scope=HX::label("",12,600,QColor("#995507"));legend->addWidget(scope);
    legend->addSpacing(12);
    current=HX::label("",13,600,QColor("#008668"));legend->addWidget(current);
    legend->addSpacing(12);
    test=HX::btn("试用鼠标移动","primary");test->setCheckable(true);
    test->setStyleSheet("QPushButton{padding:0 9px;} QPushButton:checked{background:#007E65;color:white;border:0;}");
    legend->addWidget(test);
    plot=new HXPlot(shape);box->addWidget(plot,1);
    guide=HX::label("单击添加控制点，拖动调节，右键删除",12,400,HX::muted);
    axisTitle=HX::label("摇杆行程 →",12,500,HX::muted);
    auto *foot=HX::layout<QHBoxLayout>();foot->addWidget(guide);foot->addStretch();foot->addWidget(axisTitle);box->addLayout(foot);
    box->addWidget(HX::rule());
    auto *edit=HX::layout<QHBoxLayout>(nullptr,0,8);box->addLayout(edit);
    pointTitle=HX::label("控制点",13,600);
    edit->addWidget(pointTitle);edit->addStretch();
    px=number(this);py=number(this);
    pointX=HX::label("行程",12);pointY=HX::label("速度",12);
    edit->addWidget(pointX);edit->addWidget(px);
    edit->addWidget(pointY);edit->addWidget(py);
    erase=HX::btn("删除","quiet");edit->addWidget(erase);
    connect(erase,&QPushButton::clicked,this,[this]{plot->remove();});
    connect(pen,&QPushButton::toggled,this,[=](bool on){
        plot->drawMode=on;plot->syncPointer();
        guide->setText(on?"从左向右绘制上升曲线，松开替换原控制点":"单击添加控制点，拖动调节，右键删除");
    });
    plot->before=[this]{checkpoint();};
    plot->select=[this]{sync();};
    plot->changed=[this]{commit();};
    for(auto *f:{px,py})
        connect(f,&QDoubleSpinBox::valueChanged,this,[this,f](double val){
            if(syncing||!plot->interior())return;
            checkpoint();auto p=shape.curve.points().at(plot->selected);
            plot->movePoint({f==px?val/100:shape.x(p.x()),f==py?val/(trigger()?shape.speed:100.):p.y()});
        });
    connect(undo,&QPushButton::clicked,this,[this]{step(false);});
    connect(redo,&QPushButton::clicked,this,[this]{step(true);});

    auto *parameters=HX::card();parameters->setFixedWidth(320);row->addWidget(parameters);
    auto *panel=HX::layout<QVBoxLayout>(parameters,19,9);
    auto *head=HX::layout<QHBoxLayout>();panel->addLayout(head);
    panelTitle=HX::label("曲线参数",17,700);head->addWidget(panelTitle);head->addStretch();
    reset=HX::btn("恢复默认","quiet");head->addWidget(reset);
    presets=new QComboBox;presets->setProperty("hx",true);
    presets->addItems({"自定义","V1  ·  中段加速","均衡  ·  近线性","精细  ·  低速定位","快速  ·  提前满速","还原本次打开的曲线"});
    presets->insertSeparator(6);
    presets->addItems({"复制当前曲线与参数","粘贴曲线与参数"});
    panel->addWidget(presets);
    connect(reset,&QPushButton::clicked,this,[this]{checkpoint();shape=trigger()?original:HXShape{};plot->selected=-1;commit();});
    connect(presets,&QComboBox::activated,this,[this](int i){
        if(i==7 || i==8){
            auto &copy=copiedShape[trigger()?1:0];
            if(i==7)copy=shape;
            else if(copy){
                checkpoint();shape=*copy;plot->selected=-1;commit();
            }
            sync();
            QToolTip::showText(presets->mapToGlobal(QPoint(0,presets->height())),
                i==7?(trigger()?"已复制，可切换扳机后粘贴，滚动方向保持不变":"已复制，可切换摇杆或配置后粘贴"):
                       copy?"已粘贴，可撤销":"请先复制同类输入的曲线",presets);
        }else if(i)preset(i);
        else if(trigger() && shape.linearWheel)enable->click();
        else sync();
    });
    QStringList titles={"最大速度","死区","满速位置"};
    for(int i=0;i<3;++i){
        auto *line=HX::layout<QHBoxLayout>();panel->addLayout(line);
        param[i]=HX::label(titles[i],13,600);line->addWidget(param[i]);line->addStretch();
        values[i]=number(this,i!=0);line->addWidget(values[i]);
        bars[i]=new QSlider(Qt::Horizontal);bars[i]->setProperty("hx",true);
        bars[i]->setRange(i==0?1:0,i==0?300:1000);bars[i]->setMinimumHeight(18);
        panel->addWidget(bars[i]);
        connect(bars[i],&QSlider::sliderPressed,this,[this]{checkpoint();});
        connect(bars[i],&QSlider::valueChanged,this,[this,i](int v){
            if(syncing)return;
            if(!bars[i]->isSliderDown())checkpoint();
            if(i==0)shape.speed=v;
            else if(i==1)shape.dead=qRound(v*32.767);
            else shape.full=qRound(v*32.767);
            commit();
        });
        connect(values[i],&QDoubleSpinBox::valueChanged,this,[this,i](double v){
            if(!syncing)bars[i]->setValue(qRound(v*(i?10:1)));
        });
    }
    // Compare three physical depths without having to hold a trigger perfectly still.
    samples=new QFrame; samples->setObjectName("hxSampleRates");
    samples->setStyleSheet("#hxSampleRates {background:#F2F6FF;border:0;border-radius:10px;}");
    auto *sampleLine=HX::layout<QHBoxLayout>(samples,7,2);
    const QStringList sampleNames={"轻压 25%","半压 50%","深压 75%"};
    for(int i=0;i<3;++i){
        auto *col=HX::layout<QVBoxLayout>(nullptr,0,2);
        auto *title=HX::label(sampleNames[i],11,500,HX::muted);
        title->setAlignment(Qt::AlignCenter);
        auto *rate=sampleRates[i]=HX::label("",12,600,HX::blue);rate->setAlignment(Qt::AlignCenter);
        col->addWidget(title);col->addWidget(rate);sampleLine->addLayout(col,1);
    }
    samples->setFixedHeight(57);samples->hide();panel->addWidget(samples);
    panel->addStretch();panel->addWidget(HX::rule());
    status=HX::label("",12,400,HX::muted);
    status->setTextFormat(Qt::AutoText);status->setWordWrap(true);status->setMinimumHeight(38);
    panel->addWidget(status);
    enable=HX::btn("启用鼠标移动","primary");panel->addWidget(enable);
    advanced=HX::btn("编辑方向映射","quiet");panel->addWidget(advanced);
    connect(advanced,&QPushButton::clicked,this,[this]{if(directions)directions();});
    connect(enable,&QPushButton::clicked,this,[this]{
        if(mapping==2)return;
        if(trigger()){
            checkpoint();shape.linearWheel=false;shape.storedWheel=true;
            plot->selected=shape.curve.points().size()/2;commit();return;
        }
        armed=true;mapping=1;apply(shape,true);sync();
    });
    connect(test,&QPushButton::toggled,this,[this](bool on){
        disconnect(movement);
        travel=peak=0;lastTravel=-1;
        received=0;
        if(on&&!trigger())movement=connect(JoyButton::getMouseHelper(),&JoyButtonMouseHelper::mouseCursorMoved,
            this,[this](int dx,int dy,int){travel+=std::hypot(dx,dy);},Qt::QueuedConnection);
        if(preview)preview(on);
        refreshButtons();
    });
    // Scroll events generated by the trigger must not alter the tuning controls.
    for(auto *w:findChildren<QWidget *>())w->installEventFilter(this);
    setMinimumHeight(445);
}

bool HXCurveEditor::eventFilter(QObject *,QEvent *event)
{
    if(event->type()!=QEvent::Wheel||!trigger()||!test->isChecked())return false;
    wheelEvent(static_cast<QWheelEvent *>(event));
    return true;
}

void HXCurveEditor::wheelEvent(QWheelEvent *event)
{
    if(!trigger()||!test->isChecked()){QWidget::wheelEvent(event);return;}
    received+=std::abs(event->angleDelta().y());
    status->setText(trialText());
    event->accept();
}

void HXCurveEditor::load(int idx,const HXShape &data,int mode,bool radial,int scrollCode)
{
    stopPreview();
    wheelCode=scrollCode;
    side=idx; mapping=mode; armed=radial;
    shape=original=data;
    plot->wheel=trigger();plot->compatible=!trigger()||mapping==1;
    plot->resetInteraction();
    past.clear();future.clear();
    plot->selected=std::min(4,int(shape.curve.points().size())-2);
    pen->setChecked(false);
    const bool wheel=trigger();
    legendTitle->setText(wheel?"滚动速度  ·  格/秒":"速度占比");
    axisTitle->setText(wheel?"按压深度 →":"摇杆行程 →");
    pointX->setText(wheel?"按压":"行程");
    pointY->setText(wheel?"格/秒":"速度");
    reset->setText(wheel?"撤销本次调整":"恢复默认");
    reset->setToolTip(wheel?"恢复上次进入此扳机时读到的曲线、速度与起滚深度":"恢复 V1 摇杆预设，可撤销");
    const QString direction=wheelCode==JoyButtonSlot::MouseWheelUp?"向上滚动":"向下滚动";
    panelTitle->setText(wheel?(idx==2?"LT  ·  ":"RT  ·  ")+(wheelCode?direction:QString("扳机设置")):QString("摇杆曲线"));
    presets->setItemText(1,wheel?"线性滚动  ·  原有方式":"V1  ·  中段加速");
    presets->setItemText(2,wheel?"舒适阅读  ·  轻压慢滚":"均衡  ·  近线性");
    presets->setItemText(3,wheel?"均衡滚动  ·  平稳加速":"精细  ·  低速定位");
    presets->setItemText(4,wheel?"快速浏览  ·  提前加速":"快速  ·  提前满速");
    const QStringList names=wheel?QStringList{"最高滚速","起滚深度","满速深度"}:QStringList{"最大速度","中心死区","满速位置"};
    const QStringList tips=wheel?
        QStringList{"持续按压每秒最多滚动的格数。每格距离取决于 Windows 和当前应用。",
                    "略过扳机最初的行程。数值越小，越轻的按压就可以开始滚动。",
                    "按到这个深度后保持最高滚速。调低它，不用压到底就能快速浏览。"}:
        QStringList{"增大后，相同推动幅度下光标移动更快。",
                    "忽略中心附近的小幅偏移。松手仍会漂移时可适当调大。",
                    "摇杆推到这个位置就达到最大速度。调低后更早达到满速。"};
    for(int i=0;i<3;++i){
        param[i]->setText(names[i]);param[i]->setToolTip(tips[i]);
        values[i]->setAccessibleName(names[i]);bars[i]->setAccessibleName(names[i]);
        values[i]->setToolTip(tips[i]);bars[i]->setToolTip(tips[i]);
        bars[i]->setEnabled(plot->compatible);values[i]->setEnabled(plot->compatible);
    }
    values[0]->setFixedWidth(wheel?120:94);
    values[0]->setSuffix(wheel?" 格/秒":"");
    presets->setEnabled(plot->compatible);reset->setEnabled(plot->compatible);
    advanced->setText(wheel?"扳机分配与高级设置":"编辑方向映射");
    sync();
}

void HXCurveEditor::stopPreview(){if(test->isChecked()) test->setChecked(false);}
void HXCurveEditor::setPaused(bool p){paused=p;if(p)stopPreview();refreshButtons();}
void HXCurveEditor::setOutputState(bool bg,bool available,bool editing)
{
    if(background==bg&&ready==available&&inspecting==editing)return;
    background=bg;ready=available;inspecting=editing;
    refreshButtons();
}
QString HXCurveEditor::trialText() const
{
    if(trigger()){
        const auto name=side==2?"LT":"RT";
        return QString("<b>本页累计收到 %2 格</b>　仅 %1 生效<br>指针放在图上计数，移到文档可试滚。").arg(name).arg(received/120);
    }
    return QString("仅当前摇杆可移动光标。\n最大行程 %1    累计输出位移 %2")
        .arg(pct(peak)).arg(qRound64(travel));
}
void HXCurveEditor::live(double r)
{
    r=qBound(0.,r,1.);
    if(!syncing && plot->radius==r && !test->isChecked())return;
    const auto text=trigger()?("按压 "+pct(r)+(wheelCode?"     预计滚速 "+wheelRate(shape.speed*shape.value(r)):QString())):
                               ("行程 "+pct(r)+"     预计速度 "+pct(shape.value(r)));
    if(test->isChecked() && (lastTravel!=qRound64(travel) || r>peak)){
        peak=qMax(peak,r);
        lastTravel=qRound64(travel);
        status->setText(trialText());
    }
    if(plot->radius!=r || text!=current->text()){plot->radius=r;current->setText(text);plot->update();}
}

void HXCurveEditor::checkpoint()
{
    if(past.isEmpty()||!(past.last()==shape))past.append(shape);
    if(past.size()>80)past.removeFirst();
    future.clear();
}

void HXCurveEditor::step(bool forward)
{
    auto &src=forward?future:past, &dst=forward?past:future;
    if(src.isEmpty())return;
    dst.append(shape);shape=src.takeLast();plot->selected=-1;commit();
}

void HXCurveEditor::commit()
{
    if(armed && mapping==1)apply(shape,false);
    sync();
}

void HXCurveEditor::preset(int i)
{
    checkpoint();
    if(i==5)shape=original;
    else if(trigger()){
        shape.linearWheel=i==1;
        if(i>=2 && i<=4){
            shape.curve.set(scrollProfiles[i-2]);shape.storedWheel=true;
        }
    }
    else if(i==1){
        shape.curve=HandleXRadial::preset();
        shape.full=shape.dead+656<=24575?24575:32767;
    }
    else {
        shape.full=i==4?21299:32767;
        if(shape.full<shape.dead+656)shape.full=32767;
        if(i>=2 && i<=4)shape.curve.set(options[i-2]);
    }
    plot->selected=trigger()&&!shape.linearWheel?int(shape.curve.points().size()-1)/2:-1;commit();
    if(i!=5)presets->setCurrentIndex(i);
}

void HXCurveEditor::refreshButtons()
{
    for(int i=0;i<4;++i)choose[i]->setChecked(side==i);
    undo->setEnabled(!past.isEmpty());redo->setEnabled(!future.isEmpty());
    test->setText(test->isChecked()?"结束试用":trigger()?"试用滚轮":"试用鼠标移动");
    const bool active=test->isChecked()&&ready&&!paused&&!inspecting;
    scope->setText(paused?"已暂停":!ready?"等待信号":inspecting?"正在编辑":
        active?"试用中":background?"已切至后台":trigger()?"仅预览 · 不滚动":"仅预览 · 不移动光标");
    scope->setStyleSheet(active||background?"border:0; background:transparent;color:#008668;":
                                        "border:0; background:transparent;color:#A75904;");
    if(!plot->editable())pen->setChecked(false);
    pen->setEnabled(plot->editable());
    guide->setText(pen->isChecked()?"从左向右绘制，松开后替换原控制点":"单击添加控制点，拖动调节，右键删除");
    if(trigger()){
        const bool valid=wheelCode!=0;
        if(!valid)guide->setText("原有按键和高级操作保持不变");
        else if(shape.linearWheel)guide->setText("原有线性滚动。选择预设或启用自定义曲线即可编辑");
        enable->setVisible(valid&&shape.linearWheel);enable->setEnabled(valid);
        enable->setText(shape.storedWheel?"重新启用自定义曲线":"启用自定义曲线");
        test->setVisible(valid);test->setEnabled(valid&&!paused&&ready&&!inspecting);
        status->setText(!valid?"仅支持单独分配的滚轮向上或向下。其他按键、连发及组合操作可在高级设置中调整。":
            paused?"映射已暂停，恢复后可以试滚。":
            !ready?"正在等待输入。手柄已开机但没有响应时，可在设置中重新检测手柄。":
            test->isChecked()?trialText():
            background?"已切换到其他应用，完整映射已恢复。回到调校页会重新开启保护。":
            "绿点显示按压深度。点击「试用滚轮」开始滚动，每格距离由 Windows 和当前应用决定。");
        return;
    }
    enable->setVisible(!armed || mapping!=1);enable->setEnabled(mapping!=2);
    enable->setText(mapping==2?"请在高级映射中调整":mapping==1?"应用径向曲线":"为此摇杆启用鼠标移动");
    test->setEnabled(!paused && ready && !inspecting && armed && mapping==1);test->setVisible(armed && mapping==1);
    status->setText(mapping==2?"当前方向使用其他映射，原设置已保留。":
        mapping==0?"此摇杆未分配方向。启用之前仅预览曲线，草稿不会写入配置。":
        !armed?"原曲线仍在运行。应用后改用上图的径向响应。":
        paused?"映射已暂停。恢复后可试用当前摇杆。":
        !ready?"正在等待输入。手柄已开机但没有响应时，可在设置中重新检测手柄。":
        test->isChecked()?trialText():background?"已切换到其他应用，完整映射已恢复。回到调校页会重新开启保护。":
        "绿点显示摇杆位置。点击「试用鼠标移动」让光标跟随，或返回按键映射使用全部按键。");
}

void HXCurveEditor::sync()
{
    syncing=true;
    samples->setVisible(trigger()&&wheelCode);
    if(trigger()&&wheelCode)
        for(int i=0;i<3;++i)sampleRates[i]->setText(wheelRate(shape.speed*shape.value(.25*(i+1))));
    bars[0]->setRange(1,trigger()?100:300);
    py->setSuffix(trigger()?"":"%");py->setDecimals(trigger()?2:1);
    py->setRange(0,trigger()?shape.speed:100);py->setSingleStep(trigger()?.1:.5);
    int v[]={shape.speed,qRound(shape.start()*1000),qRound(shape.end()*1000)};
    bars[1]->setRange(0,qMax(0,v[2]-10));bars[2]->setRange(qMin(1000,v[1]+10),1000);
    for(int i=0;i<3;++i){
        auto *b=bars[i];double k=i?10.:1.;
        b->setValue(v[i]);values[i]->setRange(b->minimum()/k,b->maximum()/k);values[i]->setValue(v[i]/k);
    }
    bool pick=plot->interior();
    px->setEnabled(pick);py->setEnabled(pick);erase->setEnabled(pick);
    pointTitle->setText(pick?QString("控制点 %1").arg(plot->selected):"选择控制点");
    if(pick){
        auto pt=shape.curve.points()[plot->selected];
        px->setValue(100*shape.x(pt.x()));py->setValue((trigger()?shape.speed:100)*pt.y());
    } else {px->setValue(0);py->setValue(0);}
    const auto &pts=shape.curve.points();
    int which=0;
    if(trigger()){
        if(shape.linearWheel)which=1;
        else for(int i=0;i<3;++i)if(pts==scrollProfiles[i])which=i+2;
    }
    else if(pts==HandleXRadial::preset().points() && shape.full==24575)which=1;
    else for(int i=0;i<3;++i)if(pts==options[i])which=i+2;
    presets->setCurrentIndex(which);
    refreshButtons();live(plot->radius);plot->syncPointer();plot->update();syncing=false;
}
