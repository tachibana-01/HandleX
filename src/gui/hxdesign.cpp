// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX 005 | 2026-12-12
#include "hxdesign.h"
#include "hxui.h"
#include <QAbstractButton>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QGroupBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QScreen>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolButton>
#include <QTranslator>
#include <QScrollBar>
#include <QWindow>
namespace HX {
QIcon icon(Symbol id,QColor c)
{
    QPixmap canvas(48,48);canvas.fill(Qt::transparent);
    QPainter p(&canvas);p.scale(2,2);p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(c,1.85,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    auto ln=[&](int a,int b,int x,int y){p.drawLine(a,b,x,y);};
    auto path=[&](QPolygonF v){p.drawPolyline(v);};
    auto box=[&](int x,int y,int w,int h,int r=2){p.drawRoundedRect(QRectF(x,y,w,h),r,r);};
    auto dot=[&](int x,int y,double r=1.5){
        p.save();p.setPen(Qt::NoPen);p.setBrush(c);p.drawEllipse(QPointF(x,y),r,r);p.restore();};
    switch(id){
    case PadMark:{
        QPainterPath g;g.moveTo(7,6);g.lineTo(17,6);g.cubicTo(21,6,24,20,20,19);
        g.lineTo(16,16);g.lineTo(8,16);g.lineTo(4,19);g.cubicTo(0,20,3,6,7,6);p.drawPath(g);
        ln(6,11,10,11);ln(8,9,8,13);dot(15,12,1.1);dot(18,10,1.1);break;}
    case Wave:{
        QPainterPath g;g.moveTo(3,19);g.cubicTo(14,19,9,5,21,5);p.drawPath(g);dot(12,12,2.5);break;}
    case Layers:path({{2,8},{12,3},{22,8},{12,13},{2,8}});path({{3,12},{12,17},{21,12}});path({{3,16},{12,21},{21,16}});break;
    case Search:p.drawEllipse(4,4,13,13);ln(16,16,21,21);break;
    case Crosshair:p.drawEllipse(4,4,16,16);dot(12,12,2.3);ln(2,12,6,12);ln(18,12,22,12);ln(12,2,12,6);ln(12,18,12,22);break;
    case Pause:p.setBrush(c);box(6,5,3,14,1);box(15,5,3,14,1);break;
    case Play:p.setBrush(c);p.drawPolygon(QPolygonF{{7,4},{20,12},{7,20}});break;
    case Gear:{
        p.drawEllipse(9,9,6,6);p.translate(12,12);
        QPolygonF gear;for(int i=0;i<8;++i){
            for(QPointF a:QPolygonF{{-2.9,-7.1},{-1.8,-9.7},{1.8,-9.7},{2.9,-7.1}})
                gear<<QTransform().rotate(45*i).map(a);
        }p.drawPolygon(gear);break;}
    case More:for(int i:{5,12,19})dot(i,12,1.8);break;
    case Save:path({{4,3},{16,3},{21,8},{21,21},{3,21},{3,3},{4,3}});box(8,3,7,6,1);box(7,14,10,7,1);break;
    case FilePlus:box(5,3,14,18);ln(12,8,12,16);ln(8,12,16,12);break;
    case Copy:box(8,8,13,13);path({{4,16},{3,16},{3,3},{16,3},{16,4}});break;
    case Rename:case Pen:path({{4,16},{17,3},{21,7},{8,20},{3,21},{4,16}});ln(14,6,18,10);if(id==Rename)ln(12,21,21,21);break;
    case Folder:path({{3,5},{10,5},{12,8},{21,8},{21,19},{3,19},{3,5}});ln(4,11,20,11);break;
    case Reset:p.drawArc(4,4,16,16,8*16,291*16);path({{16,3},{20,10},{13,10}});break;
    case Keyboard:box(2,5,20,14,3);for(int i=6;i<20;i+=4){dot(i,9,1);dot(i,12,1);}ln(9,15,15,15);break;
    case Mouse:box(5,2,14,20,7);ln(12,6,12,10);break;
    case Info:p.drawEllipse(3,3,18,18);dot(12,8,1.2);ln(12,12,12,16);break;
    case Trash:ln(4,6,20,6);ln(9,3,15,3);path({{6,6},{7,21},{17,21},{18,6}});ln(10,10,10,17);ln(14,10,14,17);break;
    case Hide:box(3,4,18,16);ln(7,15,17,15);break;
    case Power:ln(12,2,12,11);p.drawArc(3,3,18,18,125*16,290*16);break;
    case Adjust:ln(3,7,6,7);ln(12,7,21,7);ln(3,17,12,17);ln(18,17,21,17);p.drawEllipse(6,4,6,6);p.drawEllipse(12,14,6,6);break;
    case Check:path({{4,12},{10,18},{20,6}});break;
    case Forward:p.translate(24,0);p.scale(-1,1);[[fallthrough]];
    case Back:path({{9,5},{3,11},{9,17}});path({{3,11},{15,11},{19,13},{21,19}});break;
    case SmallPlus:ln(12,4,12,20);[[fallthrough]];
    case Minus:ln(4,12,20,12);break;
    case Link:ln(8,16,16,8);p.drawArc(2,10,12,12,100*16,240*16);p.drawArc(10,2,12,12,280*16,240*16);break;
    }
    p.end();canvas.setDevicePixelRatio(2);
    return QIcon(canvas);
}

namespace {
template<class T> T *child(QWidget *w,const char *n){return w->findChild<T *>(QString::fromLatin1(n));}
void caption(QWidget *w,const char *n,const QString &text){
    if(auto *l=child<QLabel>(w,n))l->setText(text);
    else if(auto *b=child<QAbstractButton>(w,n))b->setText(text);
}
void action(QWidget *w,const char *n,Symbol id,const QString &text){
    if(auto *b=child<QPushButton>(w,n)){
        b->setText(text);b->setIcon(icon(id));b->setIconSize({16,16});
    }
}
void navigation(QListWidget *v,QStringList titles,std::initializer_list<Symbol> symbols)
{
    if(!v)return;
    v->setProperty("nav",true);v->setFixedWidth(148);v->setFrameShape(QFrame::NoFrame);
    v->setIconSize({17,17});v->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    int i=0;for(auto symbol:symbols) {
        if(i>=v->count())break;
        auto *item=v->item(i);
        item->setIcon(icon(symbol));item->setText("  "+titles.at(i));++i;
    }
}
QWidget *heading(Symbol symbol,const QString &title,const QString &subtitle={})
{
    auto *line=new QWidget;
    auto *base=HX::layout<QHBoxLayout>(line,0,12);
    auto *badge=new QLabel;badge->setFixedSize(38,38);
    badge->setPixmap(icon(symbol,blue).pixmap(23,23));badge->setAlignment(Qt::AlignCenter);
    badge->setStyleSheet("background:#E5EDFF;border-radius:10px;");
    base->addWidget(badge);
    auto *txt=HX::layout<QVBoxLayout>(nullptr,0,2);
    txt->addWidget(label(title,17,700));if(!subtitle.isEmpty())txt->addWidget(label(subtitle,12,400,muted));
    base->addLayout(txt,1);return line;
}
void limitSize(QDialog *d,int width,int height)
{
    const auto avail=d->screen()->availableGeometry().size()-QSize(44,80);
    d->resize(QSize(width,height).boundedTo(avail));
}
void sizeSpinBoxes(QDialog *d){
    for(auto *s:d->findChildren<QAbstractSpinBox *>()){
        if(!s->isEnabled() && s->isHidden())continue;
        int width=78;
        if(auto *i=qobject_cast<QSpinBox *>(s)){
            width=qMax(width,s->fontMetrics().horizontalAdvance(QString::number(i->maximum())+i->suffix()+i->prefix())+40);
        }
        s->setMinimumWidth(qMin(s->maximumWidth(),qMax(width,s->minimumWidth())));
    }
}

// Keep the exact SDL-unit controls authoritative. Opening the dialog, switching
// units and moving a slider must never write a rounded percentage back to XML.
void travelFields(QDialog *d,bool stick)
{
    auto *grid=child<QGridLayout>(d,stick?"middleGrid":"gridLayout");
    auto *root=qobject_cast<QVBoxLayout *>(d->layout());
    auto *start=child<QSpinBox>(d,"deadZoneSpinBox"),*full=child<QSpinBox>(d,"maxZoneSpinBox");
    if(!grid || !root || !start || !full)return;
    const auto id=d->property("hxTriggerName").toString();
    int side=d->property("hxStickIndex").toInt();
    QString name=stick?(side==0?"左摇杆":side==1?"右摇杆":"摇杆"):id.isEmpty()?"模拟轴":id+" 扳机";
    const auto subtitle=stick?"提高起点可防止漂移。降低满幅位置，轻推也能达到最大输出。":
        id.isEmpty()?"提高起点可避免误触，降低满幅位置可更早达到最大输出。":
        "轻触就触发时调高起点。调整滚动快慢，请到「响应曲线」选择 "+id+"。";
    auto *title=heading(Adjust,name+" · 高级调校",subtitle);
    auto *rawToggle=new QCheckBox("显示原始值");
    rawToggle->setToolTip("切换到设备的原始刻度，支持逐点微调。切换单位不会修改配置。");
    title->layout()->addWidget(rawToggle);
    root->insertWidget(0,title);
    grid->setColumnStretch(1,1);
    grid->setHorizontalSpacing(12);grid->setVerticalSpacing(7);
    auto field=[=](const char *spinName,const char *slideName,const QString &label,const QString &hint){
        auto *raw=child<QSpinBox>(d,spinName);
        auto *slider=child<QSlider>(d,slideName);
        if(!raw||!slider||grid->indexOf(raw)<0)return;
        auto *pct=new QDoubleSpinBox(d);
        pct->setObjectName(QString::fromLatin1(spinName)+"Percent");
        pct->setDecimals(1);pct->setRange(0,100);pct->setSingleStep(.5);pct->setSuffix("%");
        pct->setFixedWidth(106);raw->setFixedWidth(106);
        raw->setKeyboardTracking(false);pct->setKeyboardTracking(false);
        raw->setAccessibleName(label+"原始值");pct->setAccessibleName(label+"百分比");
        slider->setAccessibleName(label);slider->setToolTip(hint);pct->setToolTip(hint);raw->setToolTip(hint);
        int row,column,rows,columns;
        grid->getItemPosition(grid->indexOf(raw),&row,&column,&rows,&columns);
        grid->addWidget(pct,row,column,rows,columns);
        auto sync=[=]{
            const QSignalBlocker block(pct);
            pct->setValue(100.*raw->value()/32767.);
        };
        sync();
        raw->hide();
        QObject::connect(rawToggle,&QCheckBox::toggled,raw,&QWidget::setVisible);
        QObject::connect(rawToggle,&QCheckBox::toggled,pct,&QWidget::setHidden);
        QObject::connect(raw,&QSpinBox::valueChanged,pct,sync);
        QObject::connect(slider,&QSlider::valueChanged,raw,[=]{
            if(slider->value()==raw->value())return;
            const QSignalBlocker block(slider);
            slider->setValue(raw->value());
        });
        QObject::connect(pct,&QDoubleSpinBox::valueChanged,raw,[=](double percent){
            int v=qRound(percent*32767./100.);
            if(raw==start)v=qMin(v,full->value()-1);
            else if(raw==full)v=qMax(v,start->value()+1);
            else if(start->value()+1<full->value())v=qBound(start->value()+1,v,full->value()-1);
            raw->setValue(v);
            sync();
        });
    };
    field("deadZoneSpinBox","deadZoneSlider","触发起点","从静止到起点之间不会触发。调小可更早响应，调大可减少误触。");
    field("maxZoneSpinBox","maxZoneSlider","满幅位置","从这里开始按最大输入计算。调低可提前到达满幅，调高会增加可微调的行程。");
    if(stick)field("modifierZoneSpinBox","modifierZoneSlider","附加键起点","超过这里时同时按下附加键。勾选反向后，改为在触发起点与此位置之间按下。");
    // Constrain edited values at the source, retaining both sliders' shared
    // 0..32767 scale. Avoid clamping nonstandard legacy values on entry.
    auto bounds=[=]{
        if(start->value()>=full->value())return;
        start->setMaximum(full->value()-1);
        full->setMinimum(start->value()+1);
    };
    bounds();
    QObject::connect(start,&QSpinBox::valueChanged,d,bounds);
    QObject::connect(full,&QSpinBox::valueChanged,d,bounds);
}

void axisDesign(QDialog *d)
{
    const bool trigger=!d->property("hxTriggerName").toString().isEmpty();
    caption(d,"joyValueHeaderLabel",trigger?"当前按压":"当前输入");
    caption(d,"axisNameLabel",trigger?"扳机名称":"输入名称");
    caption(d,"label_3","触发起点");caption(d,"label_4","满幅位置");caption(d,"label","映射预设");
    if(auto *box=child<QLineEdit>(d,"axisNameLineEdit"))box->setPlaceholderText("可选，留空使用默认名称");
    if(auto *preset=child<QComboBox>(d,"presetsComboBox"))
        preset->setToolTip("选择预设会替换当前映射。自定义按键和组合动作请点击映射按钮。");
    if(auto *mode=child<QComboBox>(d,"throttleComboBox")){
        mode->setMinimumWidth(190);
        const QSignalBlocker block(mode);
        const QStringList labels={"单向反向 · 从零开始","单向反向 · 全行程","双向 · 中心归零",
                                  "单向正向 · 全行程","单向正向 · 从零开始"};
        for(int i=0;i<qMin(labels.size(),mode->count());++i)mode->setItemText(i,labels[i]);
        mode->setToolTip("决定如何读取输入方向。扳机松开时为零、按到底为满幅，通常保留原有模式即可。");
    }
    auto *grid=child<QGridLayout>(d,"gridLayout_2");
    if(grid){
        grid->setHorizontalSpacing(10);
        for(int c=0;c<3;++c){
            auto *item=grid->itemAtPosition(0,c);
            if(!item||!item->widget())continue;
            auto *control=item->widget();
            grid->removeWidget(control);
            auto *box=HX::layout<QVBoxLayout>(nullptr,0,5);
            const QString name=c==0?"反向映射":c==1?"输入方式":trigger?"按下映射":"正向映射";
            box->addWidget(label(name,12,500,muted));box->addWidget(control);
            control->setAccessibleName(name);
            if(c!=1)control->setToolTip("点击可编辑键盘、鼠标或组合动作。灰色表示当前输入方式不使用这个方向。");
            grid->addLayout(box,0,c);
        }
    }
    if(auto *row=child<QHBoxLayout>(d,"horizontalLayout_7")){
        row->addStretch();
        row->addWidget(label("蓝线  触发起点",12,500,blue));
        row->addWidget(label("绿线  满幅位置",12,500,QColor("#007858")));
    }
    if(auto *live=child<QLabel>(d,"joyValueLabel"))live->setStyleSheet("color:#345DE8;font-weight:600;");
    travelFields(d,false);
    limitSize(d,724,522);
}

void advancedActions(QDialog *d)
{
    auto *side=child<QListWidget>(d,"listWidget");
    auto *stack=child<QStackedWidget>(d,"stackedWidget");
    auto *page=child<QWidget>(d,"page");
    if(!stack||!page||!side)return;
    navigation(side,{"动作序列","切换模式","连发","切换映射层"},{Layers,Adjust,Play,Link});
    stack->setObjectName("hxPages");
    if(auto *row=child<QHBoxLayout>(d,"horizontalLayout"))row->setSpacing(11);
    auto *column=qobject_cast<QVBoxLayout *>(page->layout());
    auto *sequence=child<QListWidget>(page,"slotListWidget");
    auto *choices=child<QComboBox>(page,"slotTypeComboBox");
    auto *help=child<QLabel>(page,"slotTypeHelpLabel");
    auto *controls=child<QStackedWidget>(page,"slotControlsStackedWidget");
    auto *insert=child<QPushButton>(page,"insertSlotButton");
    if(!sequence||!column||!choices||!controls||!help||!insert)return;
    const QStringList types={"键鼠输入或空位","循环分段","延迟","行程阈值","运行程序","长按",
                             "加载配置","调整鼠标速度","暂停","按键持续时间","释放","切换映射层","输入文本"};
    if(choices->count()==types.size())for(int i=0;i<types.size();++i)choices->setItemText(i,types.at(i));
    // The original slot widgets keep their order, connections and drag semantics.
    while(auto *item=column->takeAt(0)) delete item;
    column->setContentsMargins(18,16,18,16);column->setSpacing(11);
    column->addWidget(label("动作序列",16,600));
    sequence->setFixedHeight(101);column->addWidget(sequence);
    auto *row=HX::layout<QHBoxLayout>(nullptr,0,7);
    for(auto name:{"joinSlotButton","splitSlotButton","deleteSlotButton","clearAllPushButton"}){
        auto *b=child<QPushButton>(page,name);if(!b)continue;
        b->setMinimumWidth(0);b->setIcon({});
        if(b==child<QPushButton>(page,"clearAllPushButton")){row->addStretch();b->setProperty("role","remove");}
        row->addWidget(b);
    }
    caption(page,"joinSlotButton","合并为组合键");caption(page,"splitSlotButton","拆分");
    caption(page,"deleteSlotButton","删除所选");caption(page,"clearAllPushButton","清空序列");
    column->addLayout(row);column->addSpacing(2);column->addWidget(HX::rule());
    auto *selection=HX::layout<QHBoxLayout>(nullptr,0,12);
    selection->addWidget(label("动作类型",14,600));selection->addWidget(choices,1);
    insert->setMinimumWidth(94);insert->setProperty("role","accent");insert->setText("插入动作");insert->setIcon({});
    selection->addWidget(insert);column->addLayout(selection);
    help->setStyleSheet("color:#60718E;font-size:12px;");help->setWordWrap(true);
    column->addWidget(help);column->addWidget(controls,1);
    for(auto *combo:controls->findChildren<QComboBox *>())combo->setMinimumWidth(72);
    if(auto *l=child<QLabel>(d,"toggleLabel"))l->hide();
    if(auto *l=child<QLabel>(d,"label"))l->hide();
    caption(d,"toggleCheckbox","按一次保持，再按一次释放");
    caption(d,"turboCheckbox","启用连发");caption(d,"label_3","切换方式");
    auto *guide=label("选中空位后按下键盘按键，或从分配窗口选择输入。\n按住 Ctrl 选择多个按键，可将它们合并为组合键。",13,400,muted);
    guide->setWordWrap(true);guide->setAlignment(Qt::AlignTop|Qt::AlignLeft);
    guide->setStyleSheet("color:#4A648F;background:#F2F6FF;border-radius:9px;padding:14px;");
    guide->setMaximumHeight(83);column->addWidget(guide);
    column->addStretch();
    auto hint=[controls,guide,help](int index){
        guide->setVisible(index==0);controls->setVisible(index!=0);
        if(index==0)help->setText("选择操作或插入空位来调整顺序。");
    };
    hint(choices->currentIndex());QObject::connect(choices,&QComboBox::currentIndexChanged,d,hint);
    for(int i=1;i<qMin(stack->count(),side->count());++i){
        auto *v=qobject_cast<QVBoxLayout *>(stack->widget(i)->layout());
        if(!v)continue;
        v->setContentsMargins(22,20,22,20);
        v->setSpacing(10);
        v->insertWidget(0,label(side->item(i)->text().trimmed(),17,600));
        const QStringList hints={"","适用于需要持续按住的按键。切换映射或暂停时会释放输出。",
            "持续按住时重复触发当前分配。拖动滑块可以改变两次触发之间的间隔。",
            "为这个输入指定目标映射层。可选择单向、双向或仅在按住时切换。"};
        if(i<hints.size()){
            auto *desc=label(hints.at(i),12,400,muted);desc->setWordWrap(true);
            v->insertWidget(1,desc);
        }
        v->insertSpacing(2,12);if(i==2)v->addStretch(1);
    }
    limitSize(d,852,533);
}
void preferences(QDialog *d)
{
    auto *list=child<QListWidget>(d,"categoriesListWidget");
    auto *stack=child<QStackedWidget>(d,"stackedWidget");
    if(!list||!stack)return;
    navigation(list,{"常规","手柄识别","语言","自动切换","鼠标","高级"},
               {Gear,PadMark,Keyboard,Layers,Mouse,Adjust});
    d->setWindowTitle("应用设置");
    if(auto *note=child<QLabel>(d,"autoProfileDisabledInfo"))note->hide();
    caption(d,"label_11","未指定日志文件时，日志会写入控制台。");
    caption(d,"logLevelNoteLabel","更改日志级别后，请重启 HandleX 使其生效。");
    caption(d,"gamepadPollRateLabel","手柄轮询间隔");
    caption(d,"mouseRefreshRateLabel","鼠标刷新间隔");
    caption(d,"label_3","最近配置数量");
    caption(d,"label_2","配置文件目录");
    if(auto *base=child<QVBoxLayout>(d,"verticalLayout_3")){
        auto *grid=new QGridLayout;grid->setHorizontalSpacing(20);grid->setVerticalSpacing(8);
        grid->setColumnStretch(0,1);grid->setColumnStretch(1,1);
        int n=0;
        auto option=[&](const char *name,QString text){
            auto *c=child<QCheckBox>(d,name);
            if(!c||base->indexOf(c)<0)return;
            base->removeWidget(c);c->setText(text);grid->addWidget(c,n/2,n%2);++n;
        };
        option("launchAtWinStartupCheckBox","随 Windows 启动");
        option("launchInTrayCheckBox","启动时隐藏到托盘");
        option("closeToTrayCheckBox","关闭窗口时留在托盘");
        option("minimizeTaskbarCheckBox","最小化到任务栏");
        option("autoLoadPreviousCheckBox","启动时加载上次配置");
        option("traySingleProfileListCheckBox","托盘使用单一配置列表");
        option("hideEmptyCheckBox","高级页隐藏未分配输入");
        option("attachNumKeypadCheckbox","分配窗口显示数字小键盘");
        option("showLowBatteryNotification","低电量提醒");
        option("showEmptyBatteryNotification","电量耗尽提醒");
        option("associateProfilesCheckBox","关联配置文件");
        base->insertLayout(4,grid);
        base->setSpacing(9);
    }
    // Give tall pages their own scrolling area. Keep the original selection and footer fixed.
    auto *outer=child<QHBoxLayout>(d,"horizontalLayout");
    if(outer && outer->indexOf(stack)>=0){
        outer->setSpacing(12);
        auto *scroll=new QScrollArea;scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        outer->removeWidget(stack);stack->setObjectName("hxPages");
        stack->setContentsMargins(10,9,10,9);
        scroll->setWidget(stack);outer->addWidget(scroll,1);
        QObject::connect(stack,&QStackedWidget::currentChanged,scroll,[scroll]{
            scroll->verticalScrollBar()->setValue(0);
        });
    }
    if(list->currentRow()<0)list->setCurrentRow(0);
    for(auto *t:d->findChildren<QTableWidget *>())t->setAlternatingRowColors(true);
    for(auto *b:d->findChildren<QCheckBox *>()){
        QString text=b->text();if(text.contains("AntiMicroX",Qt::CaseInsensitive)){
            text.replace("AntiMicroX","HandleX",Qt::CaseInsensitive);b->setText(text);
        }
    }
    limitSize(d,886,675);
}
void mouseParameters(QDialog *d)
{
    auto *speed=child<QGroupBox>(d,"mouseSpeedGroupBox");
    auto *extra=child<QGroupBox>(d,"extraAccelerationGroupBox");
    auto *spring=child<QGroupBox>(d,"springGroupBox");
    auto *state=child<QGroupBox>(d,"groupBox_3");
    auto *top=child<QGroupBox>(d,"topGroupBox");
    auto *box=qobject_cast<QVBoxLayout *>(d->layout());
    if(!speed||!extra||!spring||!state||!top||!box)return;
    top->setTitle("指针移动");speed->setTitle("指针与滚轮速度");extra->setTitle("额外加速");
    spring->setTitle("弹簧模式");state->setTitle("最近一次指针移动");
    caption(d,"label_2","指针曲线");caption(d,"label","移动方式");
    caption(d,"label_8","水平");caption(d,"label_9","垂直");
    caption(d,"changeMouseSpeedsTogetherCheckBox","同步调整指针的水平和垂直速度");
    caption(d,"label_5","指针水平");caption(d,"label_7","指针垂直");
    caption(d,"sensLabel","幂函数灵敏度");caption(d,"easingDurationLabel","缓动加速时间");
    if(auto *s=child<QDoubleSpinBox>(d,"sensitivityDoubleSpinBox"))
        s->setToolTip("选择幂函数曲线后可用。设为 1 时匀速增加，调高后轻推更快，调低后更便于微调。");
    if(auto *s=child<QDoubleSpinBox>(d,"easingDoubleSpinBox")){
        s->setSuffix(" 秒");
        s->setToolTip("选择缓动曲线后可用。进入高速区后，时间越长，指针提速越平缓。");
        if(auto *l=child<QLabel>(d,"easingDurationLabel"))l->setBuddy(s);
    }
    caption(d,"wheelHoriSpeedLabel","水平滚轮");caption(d,"wheelVertSpeedLabel","垂直滚轮");
    for(auto *n:{"wheelHoriSpeedSpinBox","wheelVertSpeedSpinBox"}){
        if(auto *s=child<QSpinBox>(d,n)){
            s->setSuffix(" 格/秒");s->setMinimumWidth(118);
            s->setToolTip("每秒最多发送的滚轮格数。每格实际滚动的距离由 Windows 和当前应用决定。");
        }
    }
    for(auto *n:{"wheelHoriSpeedUnitsLabel","wheelVertSpeedUnitsLabel"})
        if(auto *u=child<QLabel>(d,n))u->hide();
    auto *m=child<QComboBox>(d,"mouseModeComboBox");
    auto *a=child<QComboBox>(d,"accelerationComboBox");
    if(m&&a){
        const QSignalBlocker blockMode(m),blockCurve(a);
        const QStringList curves={"默认 · 精细控制","精细控制","线性","二次","三次","二次 · 末段提速","幂函数","二次缓动","三次缓动"};
        for(int i=0;i<qMin(a->count(),curves.size());++i)a->setItemText(i,curves[i]);
        a->setToolTip("仅影响指针移动。要调整按压深度与滚动速度的关系，请在主窗口的「响应曲线」中选择 LT 或 RT。\n\n"
                      "线性会按输入幅度等比例提速。二次和三次适合轻推微调，三次起步更慢。\n"
                      "末段提速会在 95% 行程时将速度提高 50%。幂函数可调起步灵敏度，缓动可调提速所需的时间。");
        for(auto *n:{"label","label_2"})if(auto *l=child<QLabel>(top,n))l->setMinimumWidth(0);
        delete top->layout();
        auto *row=HX::layout<QHBoxLayout>(top,12,12);
        row->addWidget(child<QLabel>(top,"label"));row->addWidget(m,1);
        row->addWidget(child<QLabel>(top,"label_2"));row->addWidget(a,1);
    }
    auto *tabs=new QTabWidget;tabs->setObjectName("hxMouseTabs");
    auto sheet=[&](QString title,Symbol sym){
        auto *page=new QWidget;tabs->addTab(page,icon(sym),title);
        return HX::layout<QVBoxLayout>(page,13,10);
    };
    auto *standard=sheet("基础速度",Mouse);auto *accel=sheet("额外加速",Wave);auto *springTab=sheet("弹簧模式",Crosshair);
    standard->addWidget(speed);accel->addWidget(extra);springTab->addWidget(spring);
    standard->addStretch();accel->addStretch();springTab->addStretch();
    // Detach only old layout items. QWidgets continue to belong to the dialog.
    if(auto *old=child<QHBoxLayout>(d,"horizontalLayout_8")){
        const int pos=box->indexOf(old);
        if(pos>=0){
            box->removeItem(old);delete old;
            box->insertWidget(pos,tabs,1);box->insertWidget(pos+1,state);
        }
    }
    if(m){
        auto choose=[tabs,spring]{tabs->setCurrentIndex(spring->isEnabled() &&
            child<QSpinBox>(spring,"springWidthSpinBox") && child<QSpinBox>(spring,"springWidthSpinBox")->isEnabled()?2:0);};
        choose();QObject::connect(m,&QComboBox::currentIndexChanged,tabs,[choose](int){choose();});
    }
    limitSize(d,758,634);
}
void keyboardEditor(QDialog *d){
    auto *hint=child<QLabel>(d,"helpAssignLabel");
    if(hint){
        hint->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
        bool quick=child<QLabel>(d,"slotSummaryLabel") && child<QLabel>(d,"slotSummaryLabel")->text()=="等待选择";
        hint->setText(quick?"先选择键盘或鼠标操作，再按下要分配的手柄按键。":"按下实体键盘按键，或在下方选择键盘和鼠标操作。");
        if(quick)d->setWindowTitle("快速分配");
        hint->setStyleSheet("color:#415B84;font-size:13px;padding:1px 0;");
    }
    caption(d,"toggleCheckBox","按一次保持，再按释放");caption(d,"turboCheckBox","按住连发");
    caption(d,"attachNumKeypadCheckbox","显示数字小键盘");caption(d,"label_5","当前分配");
    caption(d,"buttonNameLabel","按键名称");caption(d,"actionNameLabel","动作名称");
    action(d,"advancedPushButton",Layers,"动作序列与高级选项");
    for(auto *b:d->findChildren<QPushButton *>())b->setAutoDefault(false);
    if(auto *l=child<QLabel>(d,"slotSummaryLabel")){
        l->setStyleSheet("background:#E4EDFF;color:#284FC7;border-radius:6px;padding:5px 10px;font-weight:600;");
        l->setTextFormat(Qt::PlainText);l->setMinimumWidth(114);l->setMaximumWidth(320);l->setWordWrap(true);l->setAlignment(Qt::AlignCenter);
    }
    for(auto *e:d->findChildren<QLineEdit *>())e->setPlaceholderText("可选");
    limitSize(d,940,601);
}
class DialogStyle final:public QObject{
public:
    using QObject::QObject;
    bool eventFilter(QObject *o,QEvent *e) override{
        if(e->type()==QEvent::Polish){
            if(auto *d=qobject_cast<QDialog *>(o))designDialog(d);
        }
        return false;
    }
};
}
void designDialog(QDialog *d)
{
    if(d->property("hxDesigned").toBool())return;
    d->setProperty("hxDesigned",true);
    const auto name=d->objectName();
    if(name.isEmpty()||name=="hxQuick"||name=="hxInput")return;
    if(!d->layout())return;
    auto *root=qobject_cast<QVBoxLayout *>(d->layout());
    if(root){root->setContentsMargins(20,17,20,17);root->setSpacing(11);}
    sizeSpinBoxes(d);
    if(name=="ButtonEditDialog")keyboardEditor(d);
    else if(name=="AdvanceButtonDialog")advancedActions(d);
    else if(name=="MainSettingsDialog")preferences(d);
    else if(name=="MouseSettingsDialog")mouseParameters(d);
    else if(name=="JoyControlStickEditDialog"){
        caption(d,"stickNameLabel","摇杆名称");caption(d,"fromSafeZoneLabel","有效行程");
        caption(d,"modifierZoneInvertedCheckBox","反向触发（轻推时按下）");
        caption(d,"modifierZoneLabel","附加键起点");caption(d,"modifierLabel","附加按键");
        caption(d,"deadZoneLabel","触发起点");caption(d,"maxZoneLabel","满幅位置");
        caption(d,"squareStickLabel","圆形修正");caption(d,"diagonalRangeLabel","斜向角度");
        caption(d,"stickDelayTitleLabel","切换延迟");caption(d,"presetsLabel","方向预设");
        caption(d,"stickModeLabel","方向模式");caption(d,"distanceLabel_2","推动幅度");
        caption(d,"xHeaderLabel","水平 X");caption(d,"yHeaderLabel","垂直 Y");
        caption(d,"bearingHeaderLabel","方向角");
        if(auto *deg=child<QSpinBox>(d,"diagonalRangeSpinBox"))deg->setSuffix("°");
        if(auto *m=child<QComboBox>(d,"joyModeComboBox")){
            const QSignalBlocker block(m);
            const QStringList modes={"标准 · 斜向同时触发两个方向","八向 · 每个方向单独设置","四向 · 上下左右","四向 · 仅斜向"};
            for(int i=0;i<qMin(modes.size(),m->count());++i)m->setItemText(i,modes[i]);
        }
        if(auto *b=child<QPushButton>(d,"modifierPushButton")){
            if(b->text()=="[无按键]")b->setText("未分配");
            b->setToolTip("选择随摇杆一起按下的额外按键。例如，推过设定位置时按住 Shift。");
        }
        for(auto *n:{"diagonalRangeSpinBox","diagonalRangeSlider"})
            if(auto *w=child<QWidget>(d,n))w->setToolTip("调大后更容易触发斜向，调小后更容易保持在上下左右。");
        for(auto *n:{"squareStickSpinBox","squareStickSlider"})
            if(auto *w=child<QWidget>(d,n))w->setToolTip("限制斜推时的额外行程。0% 保留原始形状，100% 调整到圆形范围。");
        travelFields(d,true);
        limitSize(d,836,650);
    }else if(name=="AxisEditDialog"){
        axisDesign(d);
    }else if(name=="SetNamesDialog")d->setWindowTitle("映射层名称");
    if(name=="MainSettingsDialog"||name=="AdvanceButtonDialog"){
        if(root)root->insertWidget(0,name=="MainSettingsDialog"?
            heading(Gear,"应用设置","管理手柄识别、自动切换和全局输入参数"):
            heading(Layers,"高级映射","编辑动作顺序、按住方式、连发和映射层切换"));
    }
    action(d,"mouseSettingsPushButton",Mouse,"鼠标参数");
    if(auto *b=child<QPushButton>(d,"mouseSettingsPushButton"))b->setAutoDefault(false);
    for(auto *box:d->findChildren<QDialogButtonBox *>()){
        for(auto key:{QDialogButtonBox::Ok,QDialogButtonBox::Save,QDialogButtonBox::Close})
            if(auto *b=box->button(key))b->setProperty("role","accent");
    }
    if(auto *line=child<QFrame>(d,"line"))line->hide();
}
void installAppearance()
{
    qApp->setFont(HX::font(13));
    QPalette colors=qApp->style()->standardPalette();
    colors.setColor(QPalette::Window,QColor("#F4F7FC"));colors.setColor(QPalette::Base,Qt::white);
    colors.setColor(QPalette::WindowText,ink);colors.setColor(QPalette::Text,ink);
    colors.setColor(QPalette::ButtonText,ink);colors.setColor(QPalette::Highlight,blue);
    colors.setColor(QPalette::HighlightedText,Qt::white);
    colors.setColor(QPalette::Disabled,QPalette::Text,QColor("#92A2BC"));
    colors.setColor(QPalette::Disabled,QPalette::WindowText,QColor("#92A2BC"));
    qApp->setPalette(colors);
    QFile file(":/gui/hxwidgets.qss");if(file.open(QFile::ReadOnly))qApp->setStyleSheet(QString::fromUtf8(file.readAll()));
    qApp->installEventFilter(new DialogStyle(qApp));
}
}
