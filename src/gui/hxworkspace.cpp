// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX · 2026-12-12
#include "hxworkspace.h"
#include "hxdesign.h"
#include "hxtiles.h"
#include "joytabwidget.h"
#include "joybuttonmousehelper.h"
#include "joyaxis.h"
#include "joycontrolstick.h"
#include "joybuttontypes/joycontrolstickbutton.h"
#include "joybuttontypes/joycontrolstickmodifierbutton.h"
#include "joybuttontypes/joyaxisbutton.h"
#include "joybuttontypes/joydpadbutton.h"
#include "gamecontroller/gamecontroller.h"
#include "vdpad.h"
#include "antkeymapper.h"
#include "buttoneditdialog.h"
#include "axiseditdialog.h"
#include "joycontrolstickeditdialog.h"
#include "common.h"
#include <QMenuBar>
#include <QShortcut>
#include <QFileInfo>
#include <QDir>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QLineEdit>
#include <QGridLayout>
#include <QKeyEvent>
#include <QXmlStreamWriter>
#include <QRegularExpression>
#include <QPushButton>
#include <cmath>

using namespace HX;
namespace {
QSet<QString> pausedDevices;
const QStringList mouseNames={"","鼠标左键","鼠标中键","鼠标右键","滚轮向上","滚轮向下","向左滚动","向右滚动","鼠标侧键 4","鼠标侧键 5"};
JoyButton *target(SetJoystick *set,int id)
{
    if(!set)return nullptr;
    if(id==LT||id==RT){
        auto *axis=set->getJoyAxis(4+(id==RT));
        return axis?axis->getPAxisButton():nullptr;
    }
    if(id>=Up&&id<=Right){
        static const int codes[]={1,4,8,2};
        auto *hat=set->getVDPad(0);
        return hat?hat->getButtons()->value(codes[id-Up]):nullptr;
    }
    return id>=0 && id<LT?set->getJoyButton(id):nullptr;
}
QString description(JoyButton *b)
{
    if(!b)return {};
    auto *a=b->getAssignedSlots();
    if(a->isEmpty() && b->getChangeSetCondition()==JoyButton::SetChangeDisabled)return {};
    QString s;
    if(a->size()==1){
        auto *slot=a->first();
        int code=slot->getSlotCode();
        if(slot->getSlotMode()==JoyButtonSlot::JoyMouseButton)s=mouseNames.value(code);
        if(slot->getSlotMode()==JoyButtonSlot::JoyKeyboard){
            auto k=slot->getSlotCodeAlias();
            if(k==Qt::Key_Return||k==Qt::Key_Enter||code==13)s="Enter";
            else if(k==Qt::Key_Escape||code==27)s="Esc";
            else if(k==Qt::Key_Space)s="Space";
            else if(k)s=QKeySequence(k).toString(QKeySequence::NativeText);
        }
    }
    if(s.isEmpty())s=b->getSlotsString();
    if(b->isUsingTurbo())s+="  ·  连发";
    if(b->getToggleState())s+="  ·  切换";
    if(b->getChangeSetCondition()!=JoyButton::SetChangeDisabled)s+=QString("  ·  层 %1").arg(1+b->getSetSelection());
    return s;
}
// 0: no directions, 1: plain cursor, 2: preserve other or complex bindings.
int stickMode(JoyControlStick *s)
{
    if(!s)return 2;
    int n=0;
    for(auto *b:*s->getButtons()){
        if(b->getChangeSetCondition()!=JoyButton::SetChangeDisabled||b->isUsingTurbo()||b->getToggleState())return 2;
        auto *a=b->getAssignedSlots();
        if(a->isEmpty())continue;
        if(a->size()!=1 || a->first()->getSlotMode()!=JoyButtonSlot::JoyMouseMovement ||
           b->getMouseMode()!=JoyButton::MouseCursor)return 2;
        int i=b->getRealJoyNumber();
        if(i<1 || i>7 || i%2==0 || a->first()->getSlotCode()!=std::array<int,4>{1,4,2,3}[i/2])return 2;
        ++n;
    }
    if(!s->getModifierButton()->getAssignedSlots()->isEmpty())return 2;
    return n==0?0:(n==4 && s->getJoyMode()==JoyControlStick::StandardMode?1:2);
}
QString stickAction(JoyControlStick *s)
{
    if(!s)return {};
    int m=stickMode(s);
    if(!m)return {};
    if(m==2){
        QStringList out;
        for(auto d:{JoyControlStick::StickUp,JoyControlStick::StickRight,JoyControlStick::StickDown,JoyControlStick::StickLeft}){
            auto *b=s->getDirectionButton(d);auto name=description(b);
            if(!name.isEmpty())out<<b->getDirectionName()+" "+name;
        }
        return out.isEmpty()?"高级方向映射":out.join(" / ");
    }
    return s->getButtonsPresetMouseCurve()==JoyButton::HandleXRadialCurve?"鼠标移动  ·  径向曲线":"鼠标移动";
}
QString profilesDir()
{
    return QDir::cleanPath(QCoreApplication::applicationDirPath()+"/../../../profiles");
}
}

HandleXWorkspace::HandleXWorkspace(JoyTabWidget *host,QWidget *legacy)
    :QWidget(host),tab(host),device(host->getJoystick())
{
    setObjectName("hxBase");setAttribute(Qt::WA_StyledBackground);
    setStyleSheet(HX::style);
    auto *all=HX::layout<QVBoxLayout>(this);
    auto *top=new QFrame;
    top->setObjectName("hxTop");
    auto *tools=HX::layout<QHBoxLayout>(top,0,9);tools->setContentsMargins(23,14,22,14);
    auto *logo=new QLabel;logo->setPixmap(mark(38));tools->addWidget(logo);
    auto *brand=label("HandleX");brand->setFont(HX::font(23,700,true));tools->addWidget(brand);
    tools->addSpacing(12);
    auto *divider=new QFrame;divider->setFixedSize(1,24);divider->setStyleSheet("background:#DCE4F1;border:0;");tools->addWidget(divider);
    tools->addSpacing(10);
    led=new QFrame;led->setFixedSize(8,8);tools->addWidget(led);
    QString name=device->getSDLName().trimmed();
    identifier=device->getStringIdentifier();
    monitored=name.contains("Direwolf 4",Qt::CaseInsensitive);
    auto *deviceBlock=HX::layout<QVBoxLayout>(nullptr,0,1);
    auto *deviceText=label(name,13,600);deviceText->setToolTip(name);deviceText->setMinimumWidth(72);
    deviceText->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Preferred);deviceBlock->addWidget(deviceText);
    link=label("",11,500,muted);deviceBlock->addWidget(link);tools->addLayout(deviceBlock);
    tools->addWidget(tab->batteryIcon);
    tools->addStretch();
    tools->addWidget(label("配置",13,400,muted));
    auto *box=tab->configBox;box->setProperty("hx",true);box->setFixedWidth(182);
    box->setAccessibleName("当前配置");tools->addWidget(box);
    auto *more=btn("");more->setIcon(HX::icon(More));more->setIconSize({19,19});more->setFixedWidth(46);more->setToolTip("管理配置");more->setAccessibleName("管理配置");
    tools->addWidget(more);
    save=btn("保存","primary");save->setIcon(HX::icon(Save,Qt::white));save->setMinimumWidth(92);save->setToolTip("保存当前配置  Ctrl+S");tools->addWidget(save);
    auto *options=btn("","quiet");options->setFixedWidth(40);
    options->setIcon(HX::icon(Gear));options->setIconSize({20,20});options->setToolTip("设置、托盘与帮助");options->setAccessibleName("设置与帮助");
    tools->addWidget(options);
    all->addWidget(top);
    auto *navline=HX::layout<QHBoxLayout>(nullptr,0,22);navline->setContentsMargins(25,5,22,0);
    const QString titles[]={"按键映射","响应曲线","高级映射"};
    for(int i=0;i<3;i++){
        nav[i]=btn(titles[i],"nav");nav[i]->setFont(HX::font(15,600));nav[i]->setCheckable(true);
        nav[i]->setIconSize({19,19});
        nav[i]->setIcon(HX::icon(std::array<Symbol,3>{PadMark,Wave,Layers}[i]));
        nav[i]->setFixedHeight(49);navline->addWidget(nav[i]);
        connect(nav[i],&QPushButton::clicked,this,[=]{changePage(i);});
    }
    navline->addStretch();
    layer=label("映射层 1",12,500,muted);navline->addWidget(layer);
    condition=btn("","quiet");condition->setFont(HX::font(13,600));navline->addWidget(condition);
    connect(condition,&QPushButton::clicked,this,&HandleXWorkspace::finishActivity);
    pause=btn("");navline->addWidget(pause);
    all->addLayout(navline);
    auto *content=HX::layout<QVBoxLayout>();content->setContentsMargins(22,14,22,20);
    pages=new QStackedWidget;content->addWidget(pages);all->addLayout(content,1);
    pages->addWidget(buildMap());
    editor=new HXCurveEditor;pages->addWidget(editor);
    auto *container=HX::card();auto *legacyLayout=HX::layout<QVBoxLayout>(container,10);
    // Profile actions are already in the common toolbar and menu.
    for(auto *b:{tab->removeButton,tab->loadButton,tab->saveButton,tab->saveAsButton})b->hide();
    legacy->setObjectName("hxAdvanced");
    for(auto *s:{tab->spacer1,tab->spacer2,tab->spacer3,tab->verticalSpacer_2,tab->verticalSpacer_3})
        s->changeSize(0,0,QSizePolicy::Fixed,QSizePolicy::Fixed);
    auto *stack=tab->verticalLayout;
    stack->setSpacing(0);stack->setStretchFactor(tab->configHorizontalLayout,0);
    stack->removeItem(tab->horizontalLayout_2);
    stack->insertLayout(0,tab->horizontalLayout_2);
    tab->horizontalLayout_2->setContentsMargins(4,3,4,10);
    tab->horizontalLayout_3->setContentsMargins(4,10,4,3);
    auto tool=[](QPushButton *b,Symbol glyph,QString text){
        b->setText(text);b->setIcon(HX::icon(glyph));b->setCursor(Qt::PointingHandCursor);
        b->setMinimumHeight(34);
    };
    tool(tab->setsMenuButton,Layers,"映射层");
    tool(tab->gameControllerMappingPushButton,PadMark,"手柄识别");
    tool(tab->quickSetPushButton,Crosshair,"快速分配");
    tool(tab->namesPushButton,Rename,"切换名称");
    tool(tab->delayButton,Adjust,"配置参数");
    tool(tab->resetButton,Reset,"撤销修改");
    auto *arrange=btn("编排布局");
    arrange->setIcon(HX::icon(HX::Pen,blue));arrange->setToolTip("拖动输入磁贴，所有映射层共用布局");
    tab->horizontalLayout_2->addSpacing(12);
    tab->horizontalLayout_2->addWidget(arrange);
    for(int i=0;i<tab->stackedWidget_2->count();++i){
        auto *page=tab->stackedWidget_2->widget(i);
        page->layout()->setContentsMargins(0,0,0,0);
    }
    tiles=new HX::TileStudio(device,legacy,arrange);
    legacyLayout->addWidget(tiles);pages->addWidget(container);
    connect(tiles,&QStackedWidget::currentChanged,this,[this]{updateGate();});
    nav[0]->setChecked(true);
    editor->selectSide=[this](int side){readCurve(side);};
    editor->apply=[this](const HXShape &v,bool enable){updateCurve(v,enable);};
    editor->preview=[this](bool on){trying=on;updateGate();};
    editor->directions=[this]{
        editor->stopPreview();
        advanced(editor->trigger()?LT+editor->side-2:LS+editor->side);
    };
    paused=pausedDevices.contains(identifier);
    editor->setPaused(paused);
    connect(more,&QPushButton::clicked,this,[=]{profileMenu(more);});
    connect(options,&QPushButton::clicked,this,[=]{settingsMenu(options);});
    connect(pause,&QPushButton::clicked,this,[this]{setPaused(!paused);});
    auto *sh=new QShortcut(QKeySequence::Save,this);sh->setContext(Qt::WidgetWithChildrenShortcut);
    connect(sh,&QShortcut::activated,this,[this]{
        if(pages->currentIndex()==2 && tiles->editing())tiles->finish(true);
        else save->click();
    });
    connect(save,&QPushButton::clicked,this,[this]{
        if(!device)return;
        if(pages->currentIndex()==2 && tiles->editing()){tiles->finish(true);return;}
        if(tab->getCurrentConfigIndex()==0){profile(3);return;}
        QPointer<HandleXWorkspace> self(this);
        tab->saveConfigFile();
        if(!self || !device)return;
        refreshState();
        if(!device->isDeviceEdited()){
            save->setText("已保存");
            QTimer::singleShot(1200,this,[this]{save->setText("保存");refreshState();});
        }
    });
    connect(&poll,&QTimer::timeout,this,[this]{tick();});
    poll.setInterval(33);
    connect(device,&InputDevice::profileUpdated,this,[this]{refreshState();});
    connect(device,&InputDevice::setChangeActivated,this,[this](int){reload();},Qt::QueuedConnection);
    connect(tab,&JoyTabWidget::joystickConfigChanged,this,[this]{QTimer::singleShot(0,this,[this]{refreshBindings();refreshState();});});
    // Coalesce the hide/show pair when one editor opens another. Reconcile
    // visible dialogs even when a legacy window is destroyed without finished().
    reevaluate.setSingleShot(true);
    connect(&reevaluate,&QTimer::timeout,this,&HandleXWorkspace::syncWindows);
    connect(qApp,&QGuiApplication::applicationStateChanged,this,[this]{reevaluate.start(0);});
    qApp->installEventFilter(this);
    heartbeat.setSingleShot(true);
    heartbeat.setInterval(6500);
    connect(&heartbeat,&QTimer::timeout,this,[this]{stalled=true;refreshState();});
    connect(device,&InputDevice::reportStreamHeartbeat,this,[this]{
        if(!device)return;
        monitored=true;stalled=false;heartbeat.start();
        if(!device->reportStreamActive())editor->stopPreview();
        refreshState();
    },Qt::QueuedConnection);
    if(monitored)heartbeat.start();
    reevaluate.start(0);
}

HandleXWorkspace::~HandleXWorkspace()
{
    qApp->removeEventFilter(this);
}

QWidget *HandleXWorkspace::buildMap()
{
    auto *w=new QWidget;
    auto *grid=HX::layout<QHBoxLayout>(w,0,16);
    auto *deviceCard=card();grid->addWidget(deviceCard,59);
    auto *left=HX::layout<QVBoxLayout>(deviceCard,19,7);
    auto *title=HX::layout<QHBoxLayout>();left->addLayout(title);
    title->addWidget(label("手柄布局",17,700));title->addStretch();
    locate=btn("按键定位");locate->setIcon(HX::icon(Crosshair));locate->setCheckable(true);locate->setToolTip("暂停输出，按实体按键打开编辑");
    title->addWidget(locate);
    pad=new Pad;left->addWidget(pad,1);
    pad->edit=[this](int id){openBinding(id);};
    pad->highlight=[this](int id){
        for(int i:order)if(rows[i]->focused!=(i==id)){rows[i]->focused=i==id;rows[i]->update();}
    };
    hint=label("点击按键改键，点摇杆外圈或扳机调整响应曲线",12,400,muted);
    hint->setAlignment(Qt::AlignCenter);left->addWidget(hint);left->addSpacing(5);
    left->addWidget(rule());left->addSpacing(5);
    auto *meters=HX::layout<QHBoxLayout>();left->addLayout(meters);
    QStringList lbl={"左摇杆","右摇杆","LT  左扳机","RT  右扳机"};
    for(int j=0;j<4;j++) {
        auto *col=HX::layout<QVBoxLayout>(nullptr,0,3);
        auto *l=label(lbl[j],12,500,muted);l->setAlignment(Qt::AlignCenter);col->addWidget(l);
        level[j]=label("0%");level[j]->setAlignment(Qt::AlignCenter);level[j]->setFont(HX::font(19,600,true));
        col->addWidget(level[j]);meters->addLayout(col,1);
    }
    auto *right=card();grid->addWidget(right,41);
    auto *r=HX::layout<QVBoxLayout>(right,17,9);auto *h=HX::layout<QHBoxLayout>();r->addLayout(h);
    h->addWidget(label("映射列表",17,700));h->addSpacing(10);count=label("",12,500,muted);h->addWidget(count);
    h->addStretch();
    filter=new QComboBox;filter->setProperty("hx",true);filter->addItems({"全部输入","已分配","未分配"});filter->setAccessibleName("筛选映射");h->addWidget(filter);
    search=new QLineEdit;search->addAction(HX::icon(Search,muted),QLineEdit::LeadingPosition);search->setProperty("hx",true);search->setPlaceholderText("搜索按键或操作");search->setClearButtonEnabled(true);r->addWidget(search);
    list=new QScrollArea;list->setProperty("hx",true);list->setWidgetResizable(true);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);r->addWidget(list,1);
    auto *inner=new QWidget;inner->setStyleSheet("background: white;");list->setWidget(inner);
    auto *items=HX::layout<QVBoxLayout>(inner);items->setContentsMargins(0,0,6,0);
    for(int id:order){
        auto *row=new BindingRow(id);rows[id]=row;items->addWidget(row);
        connect(row,&QPushButton::clicked,this,[this,id]{openBinding(id);});
    }
    items->addStretch();
    connect(search,&QLineEdit::textChanged,this,[this]{showRows();});
    connect(filter,&QComboBox::currentIndexChanged,this,[this]{showRows();});
    connect(locate,&QPushButton::toggled,this,[this](bool on){
        locate->setText(on?"结束定位":"按键定位");
        hint->setText(on?"按一下实体按键、压下扳机或推动摇杆，即可定位并编辑":"点击按键改键，点摇杆外圈或扳机调整响应曲线");
        updateGate();
    });
    return w;
}

bool HandleXWorkspace::eventFilter(QObject *w,QEvent *event)
{
    if(event->type()==QEvent::Show || event->type()==QEvent::Hide || event->type()==QEvent::WindowStateChange){
        if(w==window() || qobject_cast<QDialog *>(w))reevaluate.start(0);
        return false;
    }
    if(w==tab->configBox)
        return event->type()==QEvent::Wheel && trying && editor->trigger();
    if((event->type()==QEvent::Enter||event->type()==QEvent::Leave) && std::find(std::begin(rows),std::end(rows),w)!=std::end(rows)){
        pad->focusId=event->type()==QEvent::Enter?static_cast<BindingRow *>(w)->id:-1;
        pad->update();
    }
    return false;
}

void HandleXWorkspace::showRows()
{
    int bound=0,total=0,visible=0;
    for(int i:order){
        bool assigned=rows[i]->assigned;
        if(pad->available[i]){++total;bound+=assigned;}
        bool show=pad->available[i] && (filter->currentIndex()==0 || (filter->currentIndex()==1)==assigned)
                  && rows[i]->accessibleName().contains(search->text().trimmed(),Qt::CaseInsensitive);
        rows[i]->setVisible(show);visible+=show;
    }
    count->setText(!visible?"无匹配项":filter->currentIndex()||!search->text().trimmed().isEmpty()?
                   QString("显示 %1 项").arg(visible):QString("%1 / %2 已分配").arg(bound).arg(total));
}

void HandleXWorkspace::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if(pages->currentIndex()!=2)poll.start();
    QTimer::singleShot(0,this,[this]{
        if(!device||!isVisible())return;
        if(lastSet!=device->getActiveSetNumber())reload();
        else {updateGate();if(pages->currentIndex()==0)refreshBindings();}
    });
}
void HandleXWorkspace::hideEvent(QHideEvent *event)
{
    poll.stop();editor->stopPreview();locate->setChecked(false);
    QWidget::hideEvent(event);
    reevaluate.start(0);
}
void HandleXWorkspace::changePage(int page,int side)
{
    if(!device)return;
    if(pages->currentIndex()==page && side<0){nav[page]->setChecked(true);return;}
    if(pages->currentIndex()!=page){
        editor->stopPreview();locate->setChecked(false);
        pages->setCurrentIndex(page);
        if(page==2)poll.stop();else if(isVisible())poll.start();
    }
    for(int i=0;i<3;++i)nav[i]->setChecked(i==page);
    updateGate();
    if(page==1)readCurve(side<0?editor->side:side);
    else if(page==0)refreshBindings();
}
bool HandleXWorkspace::editingLayout() const
{
    return tiles && tiles->editing();
}

void HandleXWorkspace::syncWindows()
{
    if(!device)return;
    bool dialog=false;
    for(auto *w:QApplication::topLevelWidgets()){
        if(!w->isVisible() || !qobject_cast<QDialog *>(w))continue;
        // Editors are parented either to a tile/tab or directly to MainWindow.
        for(auto *p=w->parentWidget();p;p=p->parentWidget()){
            if(p==tab || p==window()){dialog=true;break;}
            if(qobject_cast<JoyTabWidget *>(p))break;
        }
        if(dialog)break;
    }
    const bool closed=hasDialog&&!dialog;
    hasDialog=dialog;
    if(!isVisible() || window()->isMinimized() || dialog)editor->stopPreview();
    if(qApp->applicationState()!=Qt::ApplicationActive || dialog)locate->setChecked(false);
    if(isVisible() && !window()->isMinimized() && pages->currentIndex()!=2){
        if(!poll.isActive())poll.start();
    }else poll.stop();
    if(closed)refreshBindings();
    updateGate();
}

void HandleXWorkspace::finishActivity()
{
    switch(activity){
    case Activity::Curve: changePage(0);break;
    case Activity::Trial: editor->stopPreview();changePage(0);break;
    case Activity::Locate: locate->setChecked(false);break;
    default: break;
    }
}

void HandleXWorkspace::refreshState()
{
    if(!device)return;
    const bool moving=pages->currentIndex()==2&&tiles->editing();
    save->setVisible(!moving);
    if(device->isDeviceEdited())save->setText("保存 *");
    else if(save->text()!="已保存")save->setText("保存");
    layer->setText(QString("映射层 %1").arg(device->getActiveSetNumber()+1));

    const bool waiting=monitored&&!device->hasReportStreamStatus();
    const bool offline=!device->reportStreamActive();
    const QString signal=stalled?"输入状态未更新":offline?"未收到输入 · 自动重连中":
                         waiting?"正在确认输入信号":monitored?"输入信号正常":"手柄已连接";
    const bool bad=stalled||offline||waiting;
    editor->setOutputState(activity==Activity::Normal&&!bad,!bad,activity==Activity::Dialog);
    if(link->text()!=signal){
        link->setText(signal);
        link->setStyleSheet(QString("background:transparent;border:0;color:")+(bad?"#A46211;":"#007E5F;"));
        led->setStyleSheet(QString("border-radius:4px;background:")+(bad?"#EA9B32;":"#12B78A;"));
    }
    QString text,detail;
    bool action=false;
    switch(activity){
    case Activity::Paused:
        text="已手动暂停";detail="点击「恢复映射」重新启用。重新连接不会取消手动暂停。";break;
    case Activity::Dialog:
        text="编辑中 · 已停止输出";detail="关闭设置或分配窗口后自动恢复。";break;
    case Activity::Locate:
        text="按键定位 · 取消";detail="正在等待实体按键，点击取消并恢复映射。";action=true;break;
    case Activity::Layout:
        text="布局编辑 · 已停止输出";detail="保存或取消编排后自动恢复。";break;
    case Activity::Curve:
        text="调校保护 · 返回映射";detail="调校时停止键鼠输出。点击这里返回，或切换到其他应用使用完整映射。";action=true;break;
    case Activity::Trial:
        text=QString("仅 %1 试用 · 返回映射").arg(QStringList{"左摇杆","右摇杆","LT","RT"}.value(editor->side));
        detail="其他按键暂时停用。切到其他应用仍可试用，点击此处恢复全部映射。";action=true;break;
    case Activity::Normal:
        if(bad){
            text=stalled?"请重新检测手柄":"等待手柄信号";
            detail="已识别接收器，尚未收到有效数据。若手柄已开机，请在设置中选择「重新检测手柄」。";
        }else if(empty){
            text=tab->getCurrentConfigIndex()==0?"未选择配置":"当前层未分配";
            detail="请在顶部选择有映射的配置，或在高级映射中切换映射层。";
        }else{
            text="映射运行中";detail="映射已启用。进入按键分配或调校时会保护键鼠输出。";
        }
        break;
    }
    const bool caution=bad||paused||empty;
    const QString color=caution?"background:#FFF0DE;color:#96510A;":
        activity==Activity::Normal?"background:#DEF7EF;color:#007E5F;":"background:#E5ECFF;color:#2849BC;";
    if(condition->text()!=text || condition->property("tone").toString()!=color){
        condition->setText(text);condition->setProperty("tone",color);
        condition->setStyleSheet("QPushButton{border:0;padding:4px 10px;border-radius:8px;"+color+"}"+
            (action?QString("QPushButton:hover{background:#CFDEFF;color:#2144AF;}"):QString()));
        condition->setCursor(action?Qt::PointingHandCursor:Qt::ArrowCursor);
        condition->setFocusPolicy(action?Qt::StrongFocus:Qt::NoFocus);
    }
    condition->setToolTip(detail);
    link->setToolTip(bad?"接收器仍在。请唤醒手柄，长时间无信号可在设置中重新检测。":
                     monitored?"已收到手柄数据，摇杆静止时也能检测连接。":"当前设备仅提供连接状态。");
    QString button=paused?"恢复映射":"暂停映射";
    if(pause->text()!=button){
        pause->setText(button);pause->setIcon(HX::icon(paused?Play:Pause));
    }
    const auto next=tab->getCurrentConfigName()+"  ·  "+signal+"  ·  "+text.section(" · ",0,0);
    if(next!=summary){
        summary=next;
        if(statusChanged)statusChanged();
    }
}

void HandleXWorkspace::setPaused(bool on)
{
    if(!device)return;
    if(on)pausedDevices.insert(identifier);else pausedDevices.remove(identifier);
    paused=on;editor->setPaused(on);updateGate();
}

void HandleXWorkspace::updateGate()
{
    if(!device || changing)return;
    const bool shown=isVisible()&&!window()->isMinimized();
    const bool here=shown && qApp->applicationState()==Qt::ApplicationActive;
    // One decision drives both the actual output gate and the status text.
    // Browsing the advanced layout never masks the controller.
    activity=paused?Activity::Paused:
        guard||hasDialog?Activity::Dialog:
        shown&&trying&&pages->currentIndex()==1?Activity::Trial:
        here&&locate->isChecked()?Activity::Locate:
        here&&pages->currentIndex()==2&&tiles->editing()?Activity::Layout:
        here&&pages->currentIndex()==1?Activity::Curve:Activity::Normal;
    const int mode=activity==Activity::Normal?-1:activity==Activity::Trial?editor->side+1:0;
    if(lastGate!=mode){
        HX::run(device,[this,mode]{
            auto *set=device->getActiveSetJoystick();
            if(!set)return;
            device->setOutputGate(mode>=0,mode==1||mode==2?set->getJoyStick(mode-1):nullptr,
                                 mode==3||mode==4?set->getJoyAxis(mode+1):nullptr);
            lastGate=mode;
        });
    }
    refreshState();
}

void HandleXWorkspace::reload()
{
    if(!device)return;
    editor->stopPreview();lastGate=-2;
    lastSet=device->getActiveSetNumber();
    updateGate();
    if(pages->currentIndex()==1)readCurve(editor->side);
    refreshBindings();refreshState();
}

void HandleXWorkspace::refreshBindings()
{
    if(!device)return;
    auto *gc=qobject_cast<GameController *>(device.data());
    auto *set=device->getActiveSetJoystick();
    if(!set||!gc)return;
    for(int i:order){
        bool stick=i==LS||i==RS;
        auto *b=target(set,i);
        bool available=stick?bool(set->getJoyStick(i-LS)):bool(b);
        if(i>=M1 && i<=Fn)
            available=available && gc->getBindForButton(i).bindType!=SDL_CONTROLLER_BINDTYPE_NONE;
        pad->available[i]=available;
        auto s=stick?stickAction(set->getJoyStick(i-LS)):description(b);
        if(i==LT||i==RT){
            auto *axis=set->getJoyAxis(4+i-LT);
            if(InputDevice::simpleWheelCode(axis))
                s+=QString("  ·  %1  ·  最高 %2 格/秒").arg(axis->wheelCurveEnabled()?"自定义":"线性").arg(b->getWheelSpeedY());
        }
        if(s.isEmpty() && !stick && i>=LT && b && b->getAssignedSlots()->size())s=b->getSlotsString();
        pad->bindings[i]=s.isEmpty()?"未分配":s;
        rows[i]->setAction(s);
    }
    empty=true;
    for(int id:order)if(pad->available[id]&&rows[id]->assigned){empty=false;break;}
    showRows();pad->update();
}

void HandleXWorkspace::tick()
{
    if(!device||!isVisible()||window()->isMinimized()||changing||guard||hasDialog)return;
    if(!PadderCommon::inputDaemonMutex.tryLock())return;
    State s;
    auto *set=device->getActiveSetJoystick();
    s.set=device->getActiveSetNumber();
    if(set){
        for(int i:order)if(auto *b=target(set,i))s.pressed[i]=b->getButtonState();
        for(int i=0;i<2;++i){
            if(auto *stick=set->getJoyStick(i)){
                auto pos=QPointF(stick->getAxisX()->getCurrentRawValue(),stick->getAxisY()->getCurrentRawValue())/32767.;
                s.axis[i]=pos;
                s.pressed[LS+i]=std::hypot(pos.x(),pos.y())>.35;
            }
            if(auto *axis=set->getJoyAxis(4+i)){
                s.triggers[i]=qBound(0.,axis->getCurrentThrottledValue()/32767.,1.);
                s.pressed[LT+i]=axis->getCurrentThrottledValue()>axis->getDeadZone();
            }
        }
    }
    PadderCommon::inputDaemonMutex.unlock();
    if(!set)return;
    if(s.set!=lastSet){reload();return;}
    if(pages->currentIndex()==1){
        if(editor->trigger())editor->live(s.triggers[editor->side-2]);
        else {auto pt=s.axis[editor->side];editor->live(std::hypot(pt.x(),pt.y()));}
    }
    if(s==pad->state)return;
    auto old=pad->state;pad->state=s;pad->update();
    int chosen=-1;
    for(int i:order){
        if(old.pressed[i]!=s.pressed[i]){
            rows[i]->down=s.pressed[i];rows[i]->update();
            if(s.pressed[i] && pad->available[i] && chosen<0)chosen=i;
        }
    }
    for(int i=0;i<4;i++){
        auto f=i<2?qMin(1.,std::hypot(s.axis[i].x(),s.axis[i].y())):s.triggers[i-2];
        level[i]->setText(QString::number(qRound(100*f))+"%");
    }
    if(activity==Activity::Locate&&locate->isChecked()&&chosen>=0&&!qobject_cast<QDialog *>(QApplication::activeModalWidget())){
        ++guard;locate->setChecked(false);
        search->clear();filter->setCurrentIndex(0);
        list->ensureWidgetVisible(rows[chosen]);--guard;
        openBinding(chosen);updateGate();
    }
}

void HandleXWorkspace::readCurve(int side)
{
    if(!device||side<0||side>3)return;
    editor->stopPreview();
    if(side>=2){
        HXShape data;
        int code=0;
        HX::run(device,[&]{
            auto *axis=device->getActiveSetJoystick()->getJoyAxis(4+side-2);
            if(!axis)return;
            code=InputDevice::simpleWheelCode(axis);
            data.dead=axis->getDeadZone();
            data.full=axis->getMaxZoneValue();
            data.speed=axis->getPAxisButton()->getWheelSpeedY();
            data.curve=axis->wheelCurve();
            data.linearWheel=!axis->wheelCurveEnabled();
            data.storedWheel=axis->hasWheelCurve();
            if(data.full<=data.dead||data.speed<1)code=0;
        });
        editor->load(side,data,code?1:2,code!=0,code);
        editor->live(pad->state.triggers[side-2]);
        return;
    }
    auto *stick=device->getActiveSetJoystick()->getJoyStick(side);
    if(!stick)return;
    HXShape data;
    int mode=stickMode(stick);
    bool radial=stick->getButtonsPresetMouseCurve()==JoyButton::HandleXRadialCurve;
    if(radial || mode==1){
        data.dead=stick->getDeadZone();
        data.full=stick->getMaxZone();
        data.speed=stick->getDirectionButton(JoyControlStick::StickRight)->getMouseSpeedX();
        if(data.full<=data.dead)data=HXShape{};
        data.curve=stick->radialCurve();
    }
    editor->load(side,data,mode,radial && mode==1);
    auto pt=pad->state.axis[side];editor->live(std::hypot(pt.x(),pt.y()));
}

void HandleXWorkspace::updateCurve(const HXShape &shape,bool assign)
{
    if(!device)return;
    const int idx=editor->side;
    HX::run(device,[&,idx]{
        if(lastSet!=device->getActiveSetNumber())return;
        if(idx>=2){
            auto *axis=device->getActiveSetJoystick()->getJoyAxis(idx+2);
            if(!InputDevice::simpleWheelCode(axis) || shape.dead>=shape.full)return;
            auto *button=axis->getPAxisButton();
            const bool restart=trying && axis->wheelCurveEnabled()==shape.linearWheel;
            if(restart)device->setOutputGate(true);
            if(shape.full!=axis->getMaxZoneValue())axis->setMaxZoneValue(shape.full);
            if(shape.dead!=axis->getDeadZone())axis->setDeadZone(shape.dead);
            if(shape.speed!=button->getWheelSpeedY())button->setWheelSpeed(shape.speed,'Y');
            if(shape.storedWheel)axis->setWheelCurve(shape.curve,!shape.linearWheel);
            else if(axis->hasWheelCurve())axis->clearWheelCurve();
            if(restart)device->setOutputGate(true,nullptr,axis);
            device->profileEdited();
            return;
        }
        auto *stick=device->getActiveSetJoystick()->getJoyStick(idx);
        int mode=stickMode(stick);
        if(!stick || mode==2 || (mode==0 && !assign))return;
        if(mode==0)stick->setJoyMode(JoyControlStick::StandardMode);
        if(shape.full<=stick->getDeadZone())stick->setDeadZone(0);
        stick->setMaxZone(shape.full);
        stick->setDeadZone(shape.dead);
        if(stick->getDiagonalRange()!=90)stick->setDiagonalRange(90);
        stick->setRadialCurve(shape.curve);
        for(int i=0;i<4;++i){
            auto *b=stick->getDirectionButton(static_cast<JoyControlStick::JoyStickDirections>(1+2*i));
            if(mode==0)b->setAssignedSlot(std::array<int,4>{1,4,2,3}[i],JoyButtonSlot::JoyMouseMovement);
            if(b->getMouseMode()!=JoyButton::MouseCursor)b->setMouseMode(JoyButton::MouseCursor);
            if(b->getMouseCurve()!=JoyButton::HandleXRadialCurve)b->setMouseCurve(JoyButton::HandleXRadialCurve);
            if(b->getMouseSpeedX()!=shape.speed)b->setMouseSpeedX(shape.speed);
            if(b->getMouseSpeedY()!=shape.speed)b->setMouseSpeedY(shape.speed);
        }
        if(assign)stick->setButtonsExtraAccelerationStatus(false);
        device->profileEdited();
    });
    refreshState();
}

void HandleXWorkspace::quickChange(int id,int mouse,int key)
{
    if(!device)return;
    int code=key?AntKeyMapper::getInstance()->returnVirtualKey(key):0;
    if(key && !code){QMessageBox::information(this,"按键映射","请用高级编辑器录入此按键。");return;}
    HX::run(device,[=]{
        auto *b=target(device->getActiveSetJoystick(),id);
        if(!b || device->getActiveSetNumber()!=lastSet)return;
        b->clearSlotsEventReset();
        b->setActionName("");b->setUseTurbo(false);b->setToggle(false);
        if(b->getChangeSetCondition()!=JoyButton::SetChangeDisabled)b->setChangeSetCondition(JoyButton::SetChangeDisabled);
        if(mouse)b->setAssignedSlot(mouse,JoyButtonSlot::JoyMouseButton);
        if(key)b->setAssignedSlot(code,key,JoyButtonSlot::JoyKeyboard);
        device->profileEdited();
    });
    refreshBindings();refreshState();
}

void HandleXWorkspace::advanced(int id)
{
    if(!device)return;
    auto *set=device->getActiveSetJoystick();
    QDialog *dialog=nullptr;
    if(id==LT || id==RT)dialog=new AxisEditDialog(set->getJoyAxis(4+id-LT),tab->isKeypadUnlocked(),this);
    else if(id==LS || id==RS)dialog=new JoyControlStickEditDialog(set->getJoyStick(id-LS),tab->isKeypadUnlocked(),this);
    else if(auto *b=target(set,id))dialog=new ButtonEditDialog(b,device,tab->isKeypadUnlocked(),this);
    if(!dialog)return;
    dialog->setWindowModality(Qt::WindowModal);
    connect(dialog,&QDialog::finished,this,[this]{
        reevaluate.start(0);refreshBindings();
        if(pages->currentIndex()==1)readCurve(editor->side);
    });
    dialog->show();syncWindows();
}

void HandleXWorkspace::openBinding(int id)
{
    if(!device||guard)return;
    if(id==LS||id==RS){changePage(1,id-LS);return;}
    auto *b=target(device->getActiveSetJoystick(),id);
    if(!b)return;
    auto *d=new QDialog(this);
    d->setAttribute(Qt::WA_DeleteOnClose);
    d->setObjectName("hxQuick");d->setWindowTitle("编辑映射");
    d->setWindowModality(Qt::WindowModal);
    d->setStyleSheet("QDialog {background:#FFFFFF;}");
    auto *box=HX::layout<QVBoxLayout>(d,22,12);
    auto *head=HX::layout<QHBoxLayout>();box->addLayout(head);
    head->addWidget(label(names[id]+"  ·  编辑映射",19,700));head->addStretch();
    auto *clear=btn("清除映射","danger");clear->setIcon(HX::icon(Trash,QColor("#C54B4E")));head->addWidget(clear);
    clear->setEnabled(rows[id]->assigned);
    auto *now=label("当前    "+rows[id]->output,13,500,muted);now->setWordWrap(true);box->addWidget(now);
    box->addWidget(rule());box->addWidget(label("鼠标",14,600));
    auto *grid=new QGridLayout;grid->setSpacing(8);box->addLayout(grid);
    auto apply=[this,d,id](int m,int k){
        quickChange(id,m,k);d->accept();
    };
    for(int i=1;i<=7;++i){
        auto *action=btn(mouseNames[i]);if(i<=3)grid->addWidget(action,0,(i-1)*4,1,4);else grid->addWidget(action,1,(i-4)*3,1,3);
        connect(action,&QPushButton::clicked,d,[=]{apply(i,0);});
    }
    box->addWidget(label("常用按键",14,600));
    auto *keys=new QGridLayout;keys->setSpacing(8);box->addLayout(keys);
    int n=0;
    for(auto k:{Qt::Key_Return,Qt::Key_Escape,Qt::Key_Space,Qt::Key_Tab,Qt::Key_Backspace,Qt::Key_Delete,
                Qt::Key_Left,Qt::Key_Up,Qt::Key_Right,Qt::Key_Down,Qt::Key_PageUp,Qt::Key_PageDown}){
        auto *action=btn(k==Qt::Key_Return?"Enter":QKeySequence(k).toString());
        keys->addWidget(action,n/3,n%3);++n;
        connect(action,&QPushButton::clicked,d,[=]{apply(0,k);});
    }
    const bool trigger=id==LT||id==RT;
    if(trigger){
        auto *curve=btn("调节滚动速度与响应曲线","primary");
        curve->setIcon(HX::icon(Wave,Qt::white));curve->setMinimumHeight(40);box->addWidget(curve);
        connect(curve,&QPushButton::clicked,d,[this,d,id]{
            changePage(1,2+id-LT);
            d->reject();
        });
    }
    auto *extra=btn(trigger?"高级设置    ·    触发深度与按键分配":"完整键盘与高级编辑    ·    组合键、长按、宏",trigger?"base":"primary");
    extra->setIcon(HX::icon(Layers,trigger?blue:QColor(Qt::white)));extra->setMinimumHeight(40);box->addWidget(extra);
    auto *info=label(id==Fn||id==Turbo?"板载快捷功能仍可能同时触发。":"选择后替换当前操作，按 Esc 取消。",12,400,muted);
    box->addWidget(info);
    connect(clear,&QPushButton::clicked,d,[=]{apply(0,0);});
    connect(extra,&QPushButton::clicked,d,[=]{advanced(id);d->reject();});
    d->setFixedWidth(456);d->show();syncWindows();
}
void HandleXWorkspace::profile(int mode)
{
    if(!device)return;
    ++guard;updateGate();
    // Modal dialogs run a nested event loop. Unplugging the receiver can
    // destroy this tab (and its dialogs) before exec() returns.
    QPointer<HandleXWorkspace> self(this);
    auto work=[this,mode,self]{
        if(mode==0 && device->isDeviceEdited()){
            if(QMessageBox::question(this,"新建配置","是否保存当前修改并新建配置？",
                QMessageBox::Save|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Save)return;
            if(!self||!device)return;
            tab->saveConfigFile();
            if(!self||!device||device->isDeviceEdited())return;
        }
        const QString title=mode==0?"新建配置":mode==1?"复制当前配置":mode==2?"重命名配置":"保存新配置";
        QPointer<QDialog> prompt = new QDialog(this);
        prompt->setWindowTitle(title);prompt->setObjectName("hxInput");
        auto *form=HX::layout<QVBoxLayout>(prompt.data(),22,12);
        form->addWidget(label(title,18,600));
        auto *input=new QLineEdit;
        input->setText(mode==1?tab->getCurrentConfigName()+" 副本":mode==2?tab->getCurrentConfigName():"");
        input->setPlaceholderText("输入配置名称");input->setAccessibleName("配置名称");input->selectAll();
        form->addWidget(input);
        form->addWidget(label(mode==2?"修改显示名称，原文件名保持不变。":"以此名称在 profiles 目录中创建配置文件。",12,400,muted));
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Ok)->setProperty("role","accent");
        form->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::accepted,prompt.data(),&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,prompt.data(),&QDialog::reject);
        prompt->setFixedWidth(398);
        const int result=prompt->exec();
        if(!prompt)return;
        prompt->deleteLater();
        if(!self||result!=QDialog::Accepted||!device)return;
        QString name=input->text().trimmed();
        if(name.isEmpty()||name.size()>50||name.contains(QRegularExpression(R"([\\/:*?"<>|\x00-\x1f])"))||name=="."||name==".."){
            QMessageBox::information(this,title,"请输入有效名称，最多 50 个字符。");return;
        }
        if(mode==2){
            HX::run(device,[this,&name]{device->setProfileName(name);device->profileEdited();});
            tab->editCurrentProfileItemText(name);tab->saveConfigFile();return;
        }
        QDir dir(profilesDir());
        QString path=dir.absoluteFilePath(name+".amgp");
        if(!dir.mkpath(".") || QFileInfo::exists(path)){
            QMessageBox::warning(this,title,"文件已存在或目录不可写，请换一个名称。");return;
        }
        if(mode==1 || mode==3){
            QFile dest(path);
            if(!dest.open(QIODevice::WriteOnly|QIODevice::NewOnly)){QMessageBox::warning(this,title,"无法新建配置。");return;}
            dest.close();
            auto old=device->getProfileName();
            bool written=false;
            HX::run(device,[&]{
                QSignalBlocker block(device);
                device->setProfileName(name);
                written=tab->tabHelper.writeConfigFile(path);
                device->setProfileName(old);
                if(written)device->revertProfileEdited();
            });
            if(!written){QMessageBox::warning(this,title,"保存失败，当前修改仍保留。");return;}
        } else {
            QFile dest(path);
            if(!dest.open(QIODevice::WriteOnly|QIODevice::NewOnly)){QMessageBox::warning(this,title,"无法新建配置。");return;}
            QXmlStreamWriter xml(&dest);xml.writeStartDocument();xml.writeStartElement("gamecontroller");
            xml.writeAttribute("configversion","19");xml.writeAttribute("appversion","3.6.2");
            xml.writeTextElement("profilename",name);xml.writeEmptyElement("sets");xml.writeEndElement();xml.writeEndDocument();
            if(xml.hasError()){QMessageBox::warning(this,title,"新建失败。");return;}
        }
        tab->loadConfigFile(path);
    };
    work();
    if(self){--guard;updateGate();}
}

void HandleXWorkspace::profileMenu(QWidget *at)
{
    auto *m=new QMenu(this);m->setObjectName("hxMenu");connect(m,&QMenu::aboutToHide,m,&QObject::deleteLater);
    m->addAction(HX::icon(FilePlus),"新建空白配置",this,[this]{profile(0);});
    m->addAction(HX::icon(Copy),"复制当前配置",this,[this]{profile(1);})->setEnabled(tab->getCurrentConfigIndex()>0);
    m->addAction(HX::icon(Rename),"重命名显示名称",this,[this]{profile(2);})->setEnabled(tab->getCurrentConfigIndex()>0);
    m->addSeparator();
    auto fileDialog=[this](bool saveAs){
        QPointer<HandleXWorkspace> self(this);
        ++guard;updateGate();
        if(saveAs)tab->saveAsConfig();else tab->openConfigFileDialog();
        if(self){--guard;updateGate();}
    };
    m->addAction(HX::icon(Folder),"从文件载入…",this,[fileDialog]{fileDialog(false);});
    m->addAction(HX::icon(Save),"另存为…",this,[fileDialog]{fileDialog(true);});
    m->addAction(HX::icon(Reset),"撤销未保存的更改",this,[this]{tab->resetJoystick();})->setEnabled(device && device->isDeviceEdited());
    m->addSeparator();m->addAction(HX::icon(Trash),"从最近列表移除",tab->removeButton,&QPushButton::click)->setEnabled(tab->getCurrentConfigIndex()>0);
    m->popup(at->mapToGlobal(QPoint(0,at->height()+5)));
}
void HandleXWorkspace::settingsMenu(QWidget *at)
{
    auto *m=new QMenu(this);m->setObjectName("hxMenu");connect(m,&QMenu::aboutToHide,m,&QObject::deleteLater);
    if(auto *bar=window()->findChild<QMenuBar *>()){
        auto shortcut=[this,m](const char *key,Symbol symbol,const QString &title){
            auto *a=window()->findChild<QAction *>(key);
            if(a&&a->isVisible())m->addAction(HX::icon(symbol),title,a,&QAction::trigger)->setEnabled(a->isEnabled());
        };
        shortcut("actionOptions",Gear,"应用设置");
        shortcut("actionProperties",PadMark,"手柄属性与输入检查");
        shortcut("actionUpdate_Joysticks",Reset,"重新检测手柄");
        m->addSeparator();
        for(auto *a:bar->actions())if(a->menu())m->addAction(a);
        m->addSeparator();
        shortcut("actionHide",Hide,"隐藏到托盘");
        shortcut("actionQuit",Power,"退出 HandleX");
    }
    m->addSeparator();
    m->addAction(HX::icon(Info),"关于 HandleX",this,[this]{
        QMessageBox::about(this,"关于 HandleX",ANTIMICROX_PKG_VERSION "\n\n基于 AntiMicroX 3.6.2（GPL v3）和 SDL 2.32.10（zlib）。\n摇杆和扳机可分别调节响应曲线。\n\nHandleX 修改于 2026-12-12。许可及署名见 LICENSE 和 THIRD_PARTY.md。");
    });
    m->popup(at->mapToGlobal(QPoint(at->width()-m->sizeHint().width(),at->height()+5)));
}
