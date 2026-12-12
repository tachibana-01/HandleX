// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX · 2026-12-12
#include "hxpad.h"
#include <cmath>
#include <QToolTip>
namespace HX {
Pad::Pad()
{
    setMouseTracking(true);setMinimumSize(350,230);
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    setAccessibleName("手柄布局 · 可点击按键编辑");
}
int Pad::hit(QPointF pos) const
{
    auto q=(pos-offset)/scale;
    for(int i:order)if(i!=LS&&i!=RS&&available[i]&&hits[i].contains(q))return i;
    for(int i:{LS,RS})if(hits[i].contains(q))return i;
    return -1;
}
void Pad::mouseMoveEvent(QMouseEvent *e)
{
    int i=hit(e->position());
    if(i==over)return;
    over=i;
    if(i>=0)setCursor(Qt::PointingHandCursor);else unsetCursor();
    if(highlight)highlight(i);
    if(i>=0)QToolTip::showText(e->globalPosition().toPoint(),names[i]+"    "+bindings[i],this);
    else QToolTip::hideText();
    update();
}
void Pad::leaveEvent(QEvent *)
{
    over=-1;unsetCursor();QToolTip::hideText();if(highlight)highlight(-1);update();
}
void Pad::mousePressEvent(QMouseEvent *e)
{
    int i=hit(e->position());
    if(i>=0 && e->button()==Qt::LeftButton)edit(i);
}

void Pad::paintEvent(QPaintEvent *)
{
    QPainter p(this);p.setRenderHints(QPainter::Antialiasing|QPainter::TextAntialiasing);
    scale=qMin(width()/600.,height()/382.);offset={(width()-600*scale)/2,(height()-382*scale)/2};
    p.translate(offset);p.scale(scale,scale);
    auto rect=[&](double x,double y,double w,double h){return QRectF(x-w/2,y-h/2,w,h);};
    auto active=[&](int i){return over==i || focusId==i || state.pressed[i];};
    auto ring=[&](int i){return state.pressed[i]?QColor("#51F1C7"):QColor("#87ACFF");};
    auto text=[&](const QRectF &r,const QString &s,int px,QColor c,int w=600) {
        p.setPen(c);p.setFont(HX::font(px,w,true));p.drawText(r,Qt::AlignCenter,s);
    };
    auto pill=[&](int i,double x,double y,int w,int h,bool outer=false){
        auto r=rect(x,y,w,h); hits[i]=r.adjusted(-2,-2,2,2);
        QLinearGradient grad(r.topLeft(),r.bottomLeft());grad.setColorAt(0,"#454F67");grad.setColorAt(1,"#242E43");
        p.setBrush(active(i)?QBrush(state.pressed[i]?mint:blue):QBrush(grad));
        p.setPen(QPen(active(i)?ring(i):QColor("#121B2D"),active(i)?2:1));
        p.drawRoundedRect(r,h*.38,h*.38);
        text(r,names[i],outer?15:13,QColor("#F4F7FF"));
    };
    for(int j=0;j<2;j++){
        int x=j?467:133;
        pill(j?RT:LT,x,25,86,35,true);
        auto r=rect(x,36,60,3);
        p.setPen(Qt::NoPen);p.setBrush(QColor("#6B7891"));p.drawRoundedRect(r,2,2);
        r.setWidth(60*state.triggers[j]);p.setBrush(QColor("#66E6CE"));p.drawRoundedRect(r,2,2);
        pill(j?RB:LB,x,64,115,32,true);
    }

    // Body, textured grips, inset control deck.
    QPainterPath shell; shell.moveTo(300,95);
    shell.cubicTo(226,95,190,79,144,79);
    shell.cubicTo(76,79,55,139,38,230);
    shell.cubicTo(22,320,21,359,62,370);
    shell.cubicTo(95,381,125,339,160,292);
    shell.cubicTo(187,255,191,272,221,272);
    shell.lineTo(379,272);
    shell.cubicTo(409,272,413,255,440,292);
    shell.cubicTo(475,339,505,381,538,370);
    shell.cubicTo(579,359,578,320,562,230);
    shell.cubicTo(545,139,524,79,456,79);
    shell.cubicTo(410,79,374,95,300,95);
    shell.closeSubpath();
    p.setPen(Qt::NoPen);
    for(int i=8;i>=1;i--){p.setBrush(QColor(22,40,81,6));p.drawPath(shell.translated(0,i));}
    QLinearGradient body(0,85,0,369);body.setColorAt(0,"#48546D");body.setColorAt(.2,"#303B52");body.setColorAt(.85,"#161E32");body.setColorAt(1,"#1D293F");
    p.setBrush(body);p.setPen(QPen(QColor("#101827"),2));p.drawPath(shell);
    p.save();p.setClipPath(shell);
    for(int j=0;j<2;++j) {
        p.save();if(j){p.translate(600,0);p.scale(-1,1);}
        QPainterPath grip;grip.moveTo(0,153);grip.cubicTo(97,183,63,265,171,290);grip.lineTo(175,390);grip.lineTo(0,390);grip.closeSubpath();
        p.setPen(QPen(QColor("#111A2E"),2));p.setBrush(QColor("#263149"));p.drawPath(grip);
        p.setClipPath(grip,Qt::IntersectClip);
        p.setPen(QPen(QColor(143,176,228,48),1.6,Qt::SolidLine,Qt::RoundCap));
        for(int y=193;y<370;y+=5)for(int x=34+(y%2)*3;x<166;x+=6)p.drawPoint(x,y);
        p.restore();
    }
    p.restore();
    // Small light strip and logo
    p.setPen(QPen(QColor("#83CBFF"),3,Qt::SolidLine,Qt::RoundCap));p.drawLine(281,103,319,103);
    pill(View,238,139,50,26);pill(Menu,362,139,50,26);
    hits[Home]=rect(300,146,42,42);
    p.setPen(QPen(active(Home)?ring(Home):QColor("#576784"),2));p.setBrush(active(Home)?blue:QColor("#172137"));p.drawEllipse(hits[Home]);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#EDF4FF"),2.1,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    p.drawPolyline(QPolygonF{{289,146},{300,136},{311,146}});
    p.drawPolyline(QPolygonF{{292,144},{292,155},{298,155},{298,149},{302,149},{302,155},{308,155},{308,144}});
    auto stick=[&](int i,double x,double y){
        int id=i?RS:LS, click=i?R3:L3;
        auto center=QPointF(x,y);
        hits[id]=rect(x,y,98,98);
        p.setPen(QPen(QColor("#0D1729"),3));p.setBrush(QColor("#131D32"));p.drawEllipse(center,48,48);
        p.setPen(QPen(active(id)?ring(id):QColor("#697FAD"),active(id)?4:2));p.drawEllipse(center,44,44);
        auto cap=center+state.axis[i]*10;
        QLinearGradient g(cap-QPointF(0,37),cap+QPointF(0,37));g.setColorAt(0,"#566480");g.setColorAt(1,"#28344D");
        p.setPen(QPen(active(click)?ring(click):QColor("#0B1429"),2));p.setBrush(active(click)?QBrush(blue):QBrush(g));p.drawEllipse(cap,35,35);
        p.setPen(QPen(QColor("#697896"),1,Qt::DotLine));p.drawEllipse(cap,31,31);
        p.setBrush(QColor(10,18,37,122));p.setPen(QPen(QColor("#22304A"),1.5));p.drawEllipse(cap,26,26);
        hits[click]=rect(cap.x(),cap.y(),41,41);
        text(hits[click],names[click],15,Qt::white);
    };
    stick(0,135,157);stick(1,395,223);
    int j=0;
    for(int id:{Up,Right,Down,Left}){
        double a=j++*1.570796326795;
        double x=207+31*std::sin(a), y=223-31*std::cos(a);
        auto r=rect(x,y,29,29);hits[id]=r.adjusted(-3,-3,3,3);
        p.setPen(QPen(active(id)?ring(id):QColor("#101828"),1.5));
        p.setBrush(active(id)?blue:QColor("#414E69"));p.drawRoundedRect(r,5,5);
        text(r,names[id],18,QColor("#F0F5FF"));
    }
    for(int i:{Y,B,A,X}) {
        QPointF c(469+(i==B?39:i==X?-39:0),157+(i==Y?-39:i==A?39:0));
        hits[i]=rect(c.x(),c.y(),40,40);
        QColor color=i==Y?QColor("#FFD073"):i==X?QColor("#72C2FF"):i==B?QColor("#FF8C95"):QColor("#63E4BB");
        p.setPen(QPen(active(i)?ring(i):QColor("#0E1629"),2.5));p.setBrush(active(i)?blue:QColor("#18233A"));p.drawEllipse(c,22,22);
        p.setPen(QPen(QColor(255,255,255,50),1));p.drawArc(rect(c.x(),c.y(),39,39),20*16,140*16);
        text(hits[i],names[i],20,active(i)?QColor(Qt::white):color,700);
    }
    if(available[Turbo])pill(Turbo,280,244,48,24);
    if(available[Fn])pill(Fn,326,244,32,24);
    if(available[M1]||available[M2]){
        p.setPen(QPen(QColor("#AEBED8"),1.4,Qt::DashLine));
        p.drawLine(218,278,218,306);p.drawLine(382,278,382,306);
        if(available[M1])pill(M1,218,322,68,31,true);
        if(available[M2])pill(M2,382,322,68,31,true);
        p.setPen(muted);p.setFont(HX::font(13,500));p.drawText(rect(300,322,82,25),Qt::AlignCenter,"背键");
    }
}

BindingRow::BindingRow(int i):id(i)
{
    setFixedHeight(43);setCursor(Qt::PointingHandCursor);setAutoDefault(false);
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);setFocusPolicy(Qt::StrongFocus);
}
void BindingRow::setAction(const QString &action)
{
    if(!output.isEmpty() && assigned==!action.isEmpty() && (!assigned||output==action))return;
    assigned=!action.isEmpty();output=assigned?action:"未分配";
    setAccessibleName(names[id]+"  "+output);setToolTip(assigned?output:"点击分配操作");
    update();
}
void BindingRow::paintEvent(QPaintEvent *)
{
    QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
    bool on=underMouse()||hasFocus()||focused||down;
    p.setPen(Qt::NoPen);
    if(on){p.setBrush(down?QColor("#DEF8F1"):QColor("#EFF4FF"));p.drawRoundedRect(rect().adjusted(0,1,0,-1),7,7);}
    else {p.setPen(QColor("#F0F3F8"));p.drawLine(8,height()-1,width()-8,height()-1);}
    bool stick=id==LS||id==RS;
    auto tag=QRectF(9,8,54,27);
    p.setPen(Qt::NoPen);p.setBrush(down?mint:stick?QColor("#E8EFFF"):QColor("#EEF2F8"));p.drawRoundedRect(tag,6,6);
    p.setFont(HX::font(stick?12:id>=Up&&id<=Right?18:14,600,!stick));p.setPen(down?Qt::white:stick?blue:QColor("#455779"));
    p.drawText(tag,Qt::AlignCenter,names[id]);
    p.setPen(assigned?ink:QColor("#93A1B8"));p.setFont(HX::font(13,assigned?500:400));
    p.drawText(QRect(80,0,width()-110,height()),Qt::AlignVCenter,p.fontMetrics().elidedText(output,Qt::ElideRight,width()-112));
    p.setPen(QPen(on?blue:QColor("#A6B4CB"),1.6));p.drawPolyline(QPolygonF{{width()-19.,17},{width()-14.,21.5},{width()-19.,26}});
}
}
