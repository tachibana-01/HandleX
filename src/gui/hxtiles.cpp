// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX 004 | 2026-12-12
#include "hxtiles.h"
#include "hxdesign.h"
#include "hxui.h"
#include "hxpad.h"
#include "flashbuttonwidget.h"
#include "inputdevice.h"
#include <QCryptographicHash>
#include <QDir>
#include <QGridLayout>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPaintEvent>
#include <QScrollBar>
#include <QShortcut>
#include <QToolButton>
#include <cmath>

namespace HX {
namespace {
constexpr int gap=7, normalRows=7, minPitch=60, minCellWidth=66, minWidth=TileLayout::Columns*minCellWidth;
QString caption(const QString &id)
{
    if(id=="stick0")return "左摇杆";
    if(id=="stick1")return "右摇杆";
    if(id.startsWith("stick"))return "摇杆 "+QString::number(id.mid(5).toInt()+1);
    if(id.startsWith("pad"))return "十字键";
    if(id=="axis4")return "LT";
    if(id=="axis5")return "RT";
    if(id.startsWith("axis"))return "轴 "+QString::number(id.mid(4).toInt()+1);
    if(id.startsWith("button")){
        int i=id.mid(6).toInt();
        if(i>=0 && i<=Fn && !names.value(i).isEmpty())return names.at(i);
        return "按键 "+QString::number(i+1);
    }
    return id;
}
QColor accent(const QString &id)
{
    if(id=="button0")return QColor("#008363");
    if(id=="button1")return QColor("#CC475A");
    if(id=="button2")return QColor("#2066D6");
    if(id=="button3")return QColor("#AE6B06");
    if(id=="button16"||id=="button17")return QColor("#7648C3");
    if(id=="axis4"||id=="axis5"||id=="button9"||id=="button10")return blue;
    return QColor("#425775");
}
QColor pale(QColor c,int tint=10)
{
    auto mix=[=](int n){return 255-(255-n)*tint/100;};
    return {mix(c.red()),mix(c.green()),mix(c.blue())};
}
int occupied(const TilePlan &plan)
{
    int rows=0;
    for(const auto &r:plan)rows=qMax(rows,r.bottom()+1);
    return rows;
}
struct Grid {
    int width,pitch,cellWidth,left;
    // Share the exact same transform for drawing, picking and snapping. On
    // ultrawide windows unused space stays in the margins, not in the tiles.
    Grid(int pixels,int rowHeight):width(qMax(pixels,minWidth)),
        pitch(qBound(minPitch,rowHeight,qMin(100,width/TileLayout::Columns))),
        cellWidth(qMin(width/TileLayout::Columns,qMax(minCellWidth,qRound(pitch*1.08)))),
        left((width-cellWidth*TileLayout::Columns)/2){}
    int x(int i) const {return left+cellWidth*i;}
    QRect rect(QRect tile) const {
        return QRect(x(tile.x()),tile.y()*pitch,x(tile.right()+1)-x(tile.x()),pitch*tile.height())
            .adjusted(gap/2,gap/2,gap/2-gap,gap/2-gap);
    }
    QPoint cell(QPoint pixel) const {
        return QPoint(qRound((pixel.x()-left)/double(cellWidth)),qRound(pixel.y()/double(pitch)));
    }
};
void frame(QPainter &p,QRectF box,QColor fill,QColor stroke,int radius=10,qreal weight=1)
{
    p.setBrush(fill);p.setPen(QPen(stroke,weight));
    const qreal inset=weight*.5;
    p.drawRoundedRect(box.adjusted(inset,inset,-inset,-inset),radius,radius);
}
void line(QPainter &p,QRect area,const QString &text,int size,int weight,QColor color,int align=Qt::AlignCenter)
{
    p.setPen(color);p.setFont(HX::font(size,weight));
    p.drawText(area,align,p.fontMetrics().elidedText(text,Qt::ElideRight,qMax(1,area.width())));
}
void badge(QPainter &p,QRect area,const QString &key,const QString &id,bool unavailable=false)
{
    auto c=unavailable?QColor("#93A2B9"):accent(id);
    const bool face=key.size()==1&&(id=="button0"||id=="button1"||id=="button2"||id=="button3");
    int w=face?23:qMin(area.width(),qMax(36,QFontMetrics(HX::font(13,600)).horizontalAdvance(key)+16));
    QRect chip(0,0,w,23);chip.moveCenter(area.center());
    frame(p,chip,pale(c,11),pale(c,11),face?11:6);
    line(p,chip,key,face?14:13,600,c);
}
void grip(QPainter &p,QPoint at,QColor c)
{
    p.setPen(Qt::NoPen);p.setBrush(c);
    for(int i:{0,4})for(int j:{-4,0,4})p.drawEllipse(QPointF(at+QPoint(i,j)),1.15,1.15);
}

// Keep the original stick settings button (including its presets menu) and
// the original SDL press button. Only their geometry and presentation change.
void placeStickPress(QGridLayout *grid,QWidget *press,const QString &id)
{
    press->setProperty("hxTile",id);
    press->setAccessibleName(id=="button7"?"左摇杆下按 L3":"右摇杆下按 R3");
    press->setMinimumSize(0,0);
    press->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
    press->setCursor(Qt::PointingHandCursor);
    // Add a header above the directional grid. All four diagonals stay available
    // even if the user changes to eight-way mode later in the same session.
    const int count=grid->count();
    for(int i=0;i<count;++i){
        int row,col,rows,cols;
        grid->getItemPosition(0,&row,&col,&rows,&cols);
        auto *item=grid->takeAt(0);
        if(row==1 && col==1){
            auto *header=item->widget();
            header->setProperty("hxStickHeader",true);
            header->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
            header->setFixedHeight(32);
            header->setAccessibleDescription("单击打开摇杆参数，右键选择方向预设");
            grid->addItem(item,0,0,1,3);
        }else grid->addItem(item,row+1,col,rows,cols);
    }
    grid->setContentsMargins(7,1,7,7);
    grid->setSpacing(4);
    grid->setRowStretch(0,0);
    grid->setRowMinimumHeight(0,32);
    grid->setRowStretch(3,1);
    grid->addWidget(press,2,1);
}
}

// These are the original upstream buttons. Their click, context menu, keyboard,
// flash and accessibility behavior remains in the corresponding widget classes.
bool paintMappedTile(FlashButtonWidget *b)
{
    const QString id=b->property("hxTile").toString();
    if(id.isEmpty())return false;
    QPainter p(b);p.setRenderHint(QPainter::Antialiasing);
    const QRect box=b->rect();
    const bool active=b->isButtonFlashing(),hover=b->underMouse(),focus=b->hasFocus();
    const bool unavailable=b->property("hxAbsent").toBool();
    const int direction=b->property("hxCell").toInt();
    QString text=b->text().replace("&&","&");
    QColor bg=b->isDown()?QColor("#DFE9FF"):active?QColor("#DDF9EF"):hover?QColor("#F0F5FF"):QColor("#FFFFFF");
    QColor border=active?mint:focus?blue:hover?QColor("#9CB6FA"):QColor("#DDE5F1");
    if(unavailable&&!hover)bg=QColor("#F8FAFD");
    if(direction==5){
        QString name=caption(id);
        if(b->isDisplayingNames()&&!text.isEmpty()&&text!="L Stick"&&text!="R Stick"&&text!="DPad")name=text;
        if(b->property("hxStickHeader").toBool()){
            if(name=="摇杆 1"||name=="摇杆 2"||name=="Stick 1"||name=="Stick 2")name=caption(id);
            if(hover||focus||active||b->isDown())
                frame(p,box.adjusted(0,2,0,-1),bg,border,8,focus?2:1);
            line(p,box.adjusted(5,0,-72,0),name,13,600,active?QColor("#007858"):ink,
                 Qt::AlignLeft|Qt::AlignVCenter);
            QRect panel(box.width()-62,(box.height()-23)/2,60,23);
            frame(p,panel,hover?QColor("#DAE6FF"):QColor("#E4EDFF"),Qt::transparent,7);
            b->icon().paint(&p,QRect(panel.x()+6,panel.y()+4,15,15));
            line(p,panel.adjusted(22,0,-5,0),"参数",12,500,blue);
            return true;
        }
        if(!hover&&!active&&!b->isDown())bg=QColor("#E4EDFF");
        frame(p,box,bg,active||hover||focus?border:QColor("#C6D8FF"),8,focus?2:1);
        line(p,box.adjusted(2,0,-2,0),name,13,600,blue);
        return true;
    }
    if(direction){
        const QStringList arrows={"","↖","↑","↗","←","","→","↙","↓","↘"};
        bool empty=text.isEmpty()||text=="未分配"||text=="[无按键]";
        if(empty&&!active&&!hover&&!focus)border=QColor("#E2E9F4");
        frame(p,box,bg,border,8,focus?2:1);
        if(empty){
            p.setPen(hover?blue:QColor("#8193AF"));p.setFont(HX::font(20,500,true));
            p.drawText(box,Qt::AlignCenter,arrows.value(direction));
        }else line(p,box.adjusted(3,0,-3,0),text,12,500,active?mint:ink);
        return true;
    }
    QString key=caption(id);
    const auto titleHint=b->property("hxTitle").toString();
    const int sep=!titleHint.isEmpty()&&text.startsWith(titleHint+": ")?titleHint.size():text.indexOf(": ");
    if(sep>=0){
        const QString title=text.left(sep);
        if(!titleHint.isEmpty()&&!title.endsWith("("+key+")")&&!title.endsWith("（"+key+"）"))key=title;
        text=text.mid(sep+2);
    }
    if(id.startsWith("axis")&&text.startsWith('+')&&!text.contains(" | "))text.remove(0,1);
    text.remove("  ·  未接入");
    bool empty=text=="未分配"||text=="[无按键]"||text.isEmpty();
    if(empty)text=unavailable?"未接入":"未分配";
    if(TileLayout::isStickPress(id)){
        const QColor strong=active?QColor("#007858"):blue;
        const QColor fill=active?QColor("#DDF9EF"):b->isDown()?QColor("#C8DAFF"):
                          hover?QColor("#D7E5FF"):QColor("#E4EDFF");
        frame(p,box,fill,active||hover||focus?strong:QColor("#BED1FF"),11,focus||active?2:1);
        const int mid=box.height()/2;
        line(p,QRect(2,mid-19,box.width()-4,19),key,key==caption(id)?14:12,700,strong);
        line(p,QRect(2,mid,box.width()-4,18),text,12,500,empty?muted:active?strong:ink);
        return true;
    }
    frame(p,box,bg,border,10,focus||active?2:1);
    const bool wide=box.width()>115;
    const int mid=box.height()/2;
    const int badgeWidth=wide?qMin(box.width()/2,qMax(46,QFontMetrics(HX::font(13,600)).horizontalAdvance(key)+25)):box.width();
    badge(p,wide?QRect(3,0,badgeWidth,box.height()):QRect(4,mid-21,box.width()-8,23),key,id,unavailable);
    const QRect action=wide?box.adjusted(badgeWidth+7,0,-9,0):QRect(5,mid+2,box.width()-10,20);
    line(p,action,text,empty?12:13,empty?400:500,active?QColor("#007858"):empty?QColor("#8191AB"):ink,
         wide?Qt::AlignLeft|Qt::AlignVCenter:Qt::AlignCenter);
    if(active){
        p.setPen(Qt::NoPen);p.setBrush(mint);p.drawEllipse(QPoint(box.width()-11,11),3,3);
    }
    return true;
}

TileBoard::TileBoard(TileStudio *owner,QGridLayout *outer)
    :QWidget(outer->parentWidget()),studio(owner)
{
    outer->setContentsMargins(0,0,0,0);
    outer->addWidget(this,0,0);
    setMinimumSize(minWidth,normalRows*minPitch);
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
}
void TileBoard::add(QWidget *control,const QString &id,QSize span)
{
    if(TileLayout::isStickPress(id)){
        const QString owner=id=="button7"?"stick0":"stick1";
        auto *group=controls.value(owner);
        if(!group){
            // A controller with a click but no direction axes still uses the
            // reserved stick rectangle, never resurrecting a standalone tile.
            group=new QWidget(this);
            new QGridLayout(group);
            add(group,owner,{3,3});
        }
        placeStickPress(static_cast<QGridLayout *>(group->layout()),control,id);
        return;
    }
    // An SDL button can occupy more than one cell, e.g. LB and RB.
    static const auto standard=TileLayout::defaults();
    if(standard.contains(id))span=standard.value(id).size();
    if(!TileLayout::append(studio->saved,id,span)){
        // Unknown extension with an incompatible span. Preserve the control.
        studio->saved.remove(id);
        if(!TileLayout::append(studio->saved,id,span)){
            studio->saved=TileLayout::defaults();
            for(auto it=controls.cbegin();it!=controls.cend();++it)
                TileLayout::append(studio->saved,it.key(),it.value()->property("hxSpan").toSize());
            TileLayout::append(studio->saved,id,span);
        }
    }
    control->setParent(this);
    controls[id]=control;
    control->setProperty("hxSpan",span);
    if(auto *b=qobject_cast<FlashButtonWidget *>(control)){
        b->setProperty("hxTile",id);
        b->setCursor(Qt::PointingHandCursor);
        b->setMinimumSize(0,0);
    }else if(auto *grid=qobject_cast<QGridLayout *>(control->layout())){
        grid->setSizeConstraint(QLayout::SetNoConstraint);
        grid->setContentsMargins(9,9,9,9);grid->setSpacing(5);
        for(int i=0;i<3;i++){grid->setColumnStretch(i,1);grid->setRowStretch(i,1);}
        for(int i=0;i<grid->count();i++){
            auto *b=qobject_cast<FlashButtonWidget *>(grid->itemAt(i)->widget());
            if(!b)continue;
            int r,c,h,w;grid->getItemPosition(i,&r,&c,&h,&w);
            b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
            b->setCursor(Qt::PointingHandCursor);
            if(id.startsWith("sensor"))continue;
            b->setProperty("hxTile",id);b->setProperty("hxCell",r*3+c+1);
            if(r==1&&c==1)b->setAccessibleName(caption(id)+"参数");
            else {
                static const QStringList directions={"左上","上","右上","左","","右","左下","下","右下"};
                b->setAccessibleName(caption(id)+" "+directions.value(r*3+c));
            }
        }
    }
}
void TileBoard::arrange()
{
    int rows=normalRows;
    for(auto it=controls.cbegin();it!=controls.cend();++it)
        rows=qMax(rows,studio->saved.value(it.key()).bottom()+1);
    if(minimumHeight()!=rows*minPitch)setMinimumHeight(rows*minPitch);
    Grid grid{width(),height()/rows};
    for(auto it=controls.cbegin();it!=controls.cend();++it)
        it.value()->setGeometry(grid.rect(studio->saved.value(it.key())));
    update();
}
void TileBoard::resizeEvent(QResizeEvent *e){QWidget::resizeEvent(e);arrange();}
void TileBoard::paintEvent(QPaintEvent *)
{
    QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
    if(controls.isEmpty())line(p,rect(),"当前层没有已分配的输入，可通过快速分配添加。",14,400,muted);
    for(auto it=controls.cbegin();it!=controls.cend();++it){
        if(studio->saved.value(it.key()).height()==1)continue;
        const auto area=it.value()->geometry();
        frame(p,area,QColor("#F3F7FF"),QColor("#DBE5F8"),14);
    }
}

class ArrangeSurface final:public QWidget {
public:
    TilePlan draft;
    QString selected;
    std::function<void(TilePlan)> commit;
    std::function<void(QString)> message;
    explicit ArrangeSurface(QScrollArea *scroller):scroll(scroller)
    {
        setMouseTracking(true);setFocusPolicy(Qt::StrongFocus);
        setAccessibleName("布局网格，选择磁贴后用方向键移动");
        setMinimumWidth(minWidth);
        scroll->setWidget(this);
        scroll->viewport()->installEventFilter(this);
        autoScroll.setInterval(35);
        connect(&autoScroll,&QTimer::timeout,this,[this]{
            const QPoint at=scroll->viewport()->mapFromGlobal(lastGlobal);
            auto pan=[](QScrollBar *bar,int pos,int limit){
                const int amount=pos<12?-12:pos>limit-12?12:0;
                const int old=bar->value();
                if(amount)bar->setValue(old+amount);
                return old!=bar->value();
            };
            const bool dx=pan(scroll->horizontalScrollBar(),at.x(),scroll->viewport()->width());
            const bool dy=pan(scroll->verticalScrollBar(),at.y(),scroll->viewport()->height());
            if(dx||dy)aim(mapFromGlobal(lastGlobal));
        });
    }
    Grid grid() const {return {width(),scroll->viewport()->height()/normalRows};}
    void refresh()
    {
        cancelDrag();hover.clear();
        fitGrid();
        if(!selected.isEmpty())scroll->ensureVisible(geometryFor(selected).center().x(),geometryFor(selected).center().y(),50,66);
        else {
            scroll->verticalScrollBar()->setValue(0);
            scroll->horizontalScrollBar()->setValue(0);
        }
        update();
    }
    void cancelDrag()
    {
        pending=false;dragging=false;autoScroll.stop();unsetCursor();update();
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override{
        if(event->type()==QEvent::Resize&&object==scroll->viewport())fitGrid();
        return QWidget::eventFilter(object,event);
    }
    void resizeEvent(QResizeEvent *e) override{QWidget::resizeEvent(e);fitGrid();}
    void hideEvent(QHideEvent *e) override{cancelDrag();QWidget::hideEvent(e);}
    void focusOutEvent(QFocusEvent *e) override{
        cancelDrag();QWidget::focusOutEvent(e);
    }
    void leaveEvent(QEvent *e) override{
        if(!dragging){hover.clear();unsetCursor();update();}
        QWidget::leaveEvent(e);
    }
    void mousePressEvent(QMouseEvent *e) override{
        if(e->button()!=Qt::LeftButton)return;
        setFocus(Qt::MouseFocusReason);
        const auto p=e->position().toPoint();
        const auto id=hit(p);
        if(id.isEmpty()){
            if(!selected.isEmpty()){
                const auto g=grid();
                const QPoint cell=g.cell(p-QPoint(g.cellWidth/2,g.pitch/2));
                TilePlan next=draft;
                if(TileLayout::move(next,selected,cell))commit(next);
                else message("这里放不下整块磁贴，请选择空位或拖到同尺寸磁贴上。");
            }
            return;
        }
        selected=id;anchor=p;offset=p-geometryFor(id).topLeft();
        pending=true;
        message(caption(id)+" 已选中，拖动或用方向键移动，也可点击空位定位。");
        setCursor(Qt::SizeAllCursor);update();
    }
    void mouseMoveEvent(QMouseEvent *e) override{
        auto p=e->position().toPoint();
        if(pending && !(e->buttons()&Qt::LeftButton))cancelDrag();
        if(pending && !dragging && (p-anchor).manhattanLength()>=QApplication::startDragDistance()){
            dragging=true;autoScroll.start();
        }
        if(dragging){lastGlobal=e->globalPosition().toPoint();aim(p);}
        else {
            auto id=hit(p);
            if(hover!=id){hover=id;update();}
            if(id.isEmpty())unsetCursor();else setCursor(Qt::SizeAllCursor);
        }
    }
    void mouseReleaseEvent(QMouseEvent *e) override{
        if(e->button()!=Qt::LeftButton||!pending)return;
        const auto p=e->position().toPoint();
        if(!dragging && (p-anchor).manhattanLength()>=QApplication::startDragDistance())dragging=true;
        if(dragging){
            aim(p);
            const auto point=target.topLeft();
            TilePlan next=draft;
            if(allowed&&TileLayout::move(next,selected,point))commit(next);
            else message("已保留原位置。请拖到空位或完整对齐同尺寸磁贴。");
        }
        cancelDrag();
        hover=hit(p);if(!hover.isEmpty())setCursor(Qt::SizeAllCursor);
    }
    void keyPressEvent(QKeyEvent *e) override{
        if(selected.isEmpty()||dragging){QWidget::keyPressEvent(e);return;}
        QPoint step;
        switch(e->key()){
        case Qt::Key_Left:step={-1,0};break;
        case Qt::Key_Right:step={1,0};break;
        case Qt::Key_Up:step={0,-1};break;
        case Qt::Key_Down:step={0,1};break;
        default:QWidget::keyPressEvent(e);return;
        }
        TilePlan next=draft;
        if(TileLayout::move(next,selected,draft.value(selected).topLeft()+step))commit(next);
        else message("该方向空间不足。");
    }
    void paintEvent(QPaintEvent *event) override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const auto g=grid();
        p.fillRect(rect(),Qt::white);
        p.setPen(QPen(QColor("#DCE5F4"),1,Qt::DashLine));p.setBrush(QColor("#F9FBFE"));
        for(int y=event->rect().top()/g.pitch;y<=event->rect().bottom()/g.pitch&&y<TileLayout::Rows;++y)
            for(int x=0;x<TileLayout::Columns;++x)p.drawRoundedRect(g.rect({x,y,1,1}).adjusted(1,1,-1,-1),9,9);
        for(auto it=draft.cbegin();it!=draft.cend();++it){
            const auto id=it.key();const auto r=g.rect(it.value());
            if(!event->rect().intersects(r))continue;
            if(dragging&&id==selected){
                frame(p,r,QColor("#EEF3FF"),QColor("#B0C3F6"));continue;
            }
            paintCard(p,id,r,id==selected,id==hover);
        }
        if(!dragging)return;
        const auto r=g.rect(target);
        const QColor c=allowed?blue:QColor("#D85869");
        frame(p,r,allowed?QColor(52,93,232,45):QColor(231,66,88,35),c,10,2);
        auto ghost=geometryFor(selected);ghost.moveTopLeft(pointer-offset);
        p.setOpacity(.80);paintCard(p,selected,ghost,true,false);
    }
private:
    QScrollArea *scroll;
    QTimer autoScroll;
    QPoint lastGlobal,anchor,offset,pointer;
    QRect target;
    QString hover;
    bool pending=false,dragging=false,allowed=false;
    void fitGrid(){
        const int h=qMin(TileLayout::Rows,qMax(occupied(draft),normalRows)+3)*grid().pitch;
        if(minimumHeight()!=h)setMinimumHeight(h);
        update();
    }
    QRect geometryFor(const QString &id) const {return grid().rect(draft.value(id));}
    QString hit(QPoint p) const {
        for(auto it=draft.cbegin();it!=draft.cend();++it)
            if(grid().rect(it.value()).contains(p))return it.key();
        return {};
    }
    void aim(QPoint point){
        pointer=point;
        const auto g=grid();const auto source=draft.value(selected);
        auto cell=g.cell(point-offset-QPoint(gap/2,gap/2));
        cell.setX(qBound(0,cell.x(),TileLayout::Columns-source.width()));
        cell.setY(qBound(0,cell.y(),TileLayout::Rows-source.height()));
        target=QRect(cell,source.size());
        auto next=draft;
        const bool inside=scroll->viewport()->rect().contains(mapTo(scroll->viewport(),point));
        allowed=inside&&(source==target||TileLayout::move(next,selected,cell));
        QString swap=next.key(source);
        if(!allowed)message("无法放置，请让出完整空间或对齐同尺寸的磁贴。");
        else if(!swap.isEmpty()&&swap!=selected)message("松开交换位置    "+caption(selected)+"  ↔  "+caption(swap));
        else message(QString("移动 %1    第 %2 行，第 %3 列").arg(caption(selected)).arg(cell.y()+1).arg(cell.x()+1));
        setCursor(allowed?Qt::SizeAllCursor:Qt::ForbiddenCursor);
        update();
    }
    void paintCard(QPainter &p,const QString &id,QRect box,bool current,bool hover) const{
        const auto info=draft.value(id);
        const bool group=info.height()>1;
        QColor bg=current?QColor("#E9F0FF"):group?QColor("#F2F6FF"):Qt::white;
        frame(p,box,bg,current?blue:hover?QColor("#88A5F6"):QColor("#D5E0F0"),11,current?2:1);
        const auto gripColor=current?blue:QColor("#A2B4CC");
        if(box.width()<96){
            p.setPen(Qt::NoPen);p.setBrush(gripColor);
            for(int i:{-5,0,5})p.drawEllipse(QPointF(box.center().x()+i,box.y()+9),1.25,1.25);
        }else grip(p,box.topLeft()+QPoint(11,box.height()/2),gripColor);
        if(group){
            auto mid=box.center();
            const int x=mid.x(),y=mid.y()-12;
            p.setPen(QPen(current?blue:QColor("#6990DD"),2));
            p.setBrush(Qt::white);
            if(id.startsWith("pad")){
                p.save();p.translate(x,y);
                p.drawPolygon(QPolygon{{-6,-17},{6,-17},{6,-6},{17,-6},{17,6},{6,6},{6,17},{-6,17},{-6,6},{-17,6},{-17,-6},{-6,-6}});
                p.restore();
            }else if(id=="stick0"||id=="stick1"){
                p.drawEllipse(QPoint(x,y),21,21);
                p.setBrush(QColor("#E4EDFF"));p.setPen(Qt::NoPen);
                p.drawEllipse(QPoint(x,y),17,17);
                line(p,QRect(x-16,y-11,33,22),id=="stick0"?"L3":"R3",14,700,blue);
            }else {
                p.drawEllipse(QPoint(x,y),18,18);p.setBrush(QColor("#D3E2FF"));p.drawEllipse(QPoint(x,y),10,10);
            }
            line(p,QRect(box.x()+10,mid.y()+14,box.width()-20,23),caption(id),15,600,ink);
        }else {
            const QString title=caption(id);
            if(box.width()<96)
                badge(p,box.adjusted(3,7,-3,0),title,id);
            else badge(p,box.adjusted(10,0,-3,0),title,id);
        }
    }
};

class TileEditor final:public QWidget {
public:
    explicit TileEditor(TileStudio *owner):studio(owner)
    {
        auto *root=HX::layout<QVBoxLayout>(this,4,7);
        auto *bar=HX::layout<QHBoxLayout>(nullptr,0,7);
        root->addLayout(bar);
        bar->addWidget(label("编排布局",16,600));bar->addSpacing(5);
        bar->addWidget(label("所有映射层和配置共用",12,400,muted));
        bar->addStretch();
        undo=btn("撤销","quiet");redo=btn("重做","quiet");
        undo->setIcon(HX::icon(Back));redo->setIcon(HX::icon(Forward));
        auto *restore=btn("默认布局"),*pack=btn("紧凑排列");
        for(auto *b:{undo,redo,restore,pack})bar->addWidget(b);
        auto *scroll=new QScrollArea;scroll->setProperty("hx",true);
        scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);
        root->addWidget(scroll,1);
        surface=new ArrangeSurface(scroll);
        auto *foot=HX::layout<QHBoxLayout>(nullptr,0,9);
        root->addLayout(foot);
        note=label("",13,500,muted);note->setMinimumWidth(120);foot->addWidget(note,1);
        auto *back=btn("取消"),*apply=btn("保存布局","primary");
        apply->setIcon(HX::icon(Check,Qt::white));
        foot->addWidget(back);foot->addWidget(apply);
        surface->message=[this](QString text){if(note->text()!=text)note->setText(text);};
        surface->commit=[this](TilePlan next){
            if(next==surface->draft)return;
            past.append(surface->draft);if(past.size()>80)past.removeFirst();
            future.clear();surface->draft=next;sync();
        };
        connect(undo,&QPushButton::clicked,this,[this]{step(false);});
        connect(redo,&QPushButton::clicked,this,[this]{step(true);});
        connect(restore,&QPushButton::clicked,this,[this]{
            auto plan=TileLayout::defaults();
            for(auto it=surface->draft.cbegin();it!=surface->draft.cend();++it)
                if(!TileLayout::append(plan,it.key(),it.value().size()))return;
            surface->selected.clear();surface->commit(plan);sync();
        });
        connect(pack,&QPushButton::clicked,this,[this]{
            surface->selected.clear();surface->commit(TileLayout::compact(surface->draft));sync();
        });
        connect(apply,&QPushButton::clicked,this,[this]{studio->finish(true);});
        connect(back,&QPushButton::clicked,this,[this]{studio->finish(false);});
        auto shortcut=[this](QKeySequence key,auto slot){
            auto *q=new QShortcut(key,this);q->setContext(Qt::WidgetWithChildrenShortcut);
            connect(q,&QShortcut::activated,this,slot);
        };
        shortcut(QKeySequence::Undo,[this]{step(false);});
        shortcut(QKeySequence::Redo,[this]{step(true);});
        shortcut(QKeySequence(Qt::Key_Escape),[this]{studio->finish(false);});
    }
    ArrangeSurface *surface;
    void reset(){
        past.clear();future.clear();
        surface->draft=studio->saved;surface->selected.clear();
        sync();
    }
private:
    TileStudio *studio;
    QPushButton *undo,*redo;
    QLabel *note;
    QVector<TilePlan> past,future;
    void sync(){
        redo->setEnabled(!future.isEmpty());undo->setEnabled(!past.isEmpty());
        surface->refresh();
        surface->setFocus(Qt::OtherFocusReason);
        if(surface->selected.isEmpty())surface->message("拖到空位自动吸附，同尺寸可交换。向下滚动可用更多空位。");
        else surface->message(caption(surface->selected)+" 已定位，可用方向键微调。保存布局后生效。");
    }
    void step(bool forward){
        auto &from=forward?future:past,&to=forward?past:future;
        if(from.isEmpty())return;
        to.append(surface->draft);surface->draft=from.takeLast();sync();
    }
};

TileStudio::TileStudio(InputDevice *device,QWidget *legacy,QPushButton *open)
{
    const QString guid=device->getGUIDString().toLower();
    const bool direwolf=device->getSDLName().contains("Direwolf 4",Qt::CaseInsensitive)
                       ||guid=="030020935e0400008e020000000072d4";
    const auto key=direwolf?QString("direwolf-4"):QString::fromLatin1(QCryptographicHash::hash(
        device->getStringIdentifier().toUtf8(),QCryptographicHash::Sha256).toHex().left(24));
    path=QDir::cleanPath(QCoreApplication::applicationDirPath()+"/../../../layouts/"+key+".json");
    saved=TileLayout::load(path);
    addWidget(legacy);
    connect(open,&QPushButton::clicked,this,[this]{begin();});
}
TileBoard *TileStudio::createBoard(int set,QGridLayout *outer)
{
    auto *board=new TileBoard(this,outer);
    boards[set]=board;
    return board;
}
void TileStudio::begin()
{
    if(!editor){editor=new TileEditor(this);addWidget(editor);}
    setCurrentWidget(editor);
    editor->reset();
}
void TileStudio::finish(bool save)
{
    if(!editing())return;
    editor->surface->cancelDrag();
    if(save){
        auto next=editor->surface->draft;
        if(!TileLayout::save(path,next)){
            QMessageBox::warning(this,"无法保存布局","请确认布局目录可写。当前调整已保留，可再次保存。\n"+path);
            return;
        }
        saved=next;
        for(const auto &board:boards)if(board)board->arrange();
    }
    setCurrentIndex(0);
}
}
