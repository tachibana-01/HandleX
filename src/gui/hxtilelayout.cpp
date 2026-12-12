// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX 004 | 2026-12-12
#include "hxtilelayout.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <algorithm>

namespace HX {
namespace {
constexpr int layoutVersion=2;
const QString leftPress=QStringLiteral("button7"),rightPress=QStringLiteral("button8");
const QRect bounds(0,0,TileLayout::Columns,TileLayout::Rows);
bool fits(const TilePlan &plan,QRect r)
{
    if(!r.isValid()||!bounds.contains(r))return false;
    for(const auto &other:plan)if(other.intersects(r))return false;
    return true;
}
}

bool TileLayout::isStickPress(const QString &id)
{
    return id==leftPress||id==rightPress;
}

TilePlan TileLayout::defaults()
{
    // Standard SDL input indices, independent of layer, custom names and action strings.
    return {
        {"axis4",{0,0,2,1}}, {"button9",{2,0,2,1}}, {"button5",{6,0,1,1}},
        {"button10",{9,0,2,1}}, {"axis5",{11,0,2,1}},
        {"stick0",{0,1,3,3}}, {"pad0",{2,4,3,3}}, {"stick1",{8,4,3,3}},
        {"button4",{4,1,1,1}}, {"button6",{8,1,1,1}},
        {"button16",{4,2,1,1}}, {"button17",{8,2,1,1}},
        {"button18",{5,3,1,1}}, {"button19",{7,3,1,1}},
        {"button3",{11,1,1,1}}, {"button2",{10,2,1,1}},
        {"button1",{12,2,1,1}}, {"button0",{11,3,1,1}},
        {"button15",{0,6,1,1}}, {"button20",{12,6,1,1}}
    };
}

bool TileLayout::append(TilePlan &plan,const QString &id,QSize size)
{
    if(isStickPress(id))return false;
    if(plan.contains(id))return plan.value(id).size()==size;
    for(int y=0;y<=Rows-size.height();++y)
        for(int x=0;x<=Columns-size.width();++x){
            QRect r(QPoint(x,y),size);
            if(fits(plan,r)){plan.insert(id,r);return true;}
        }
    return false;
}
TilePlan TileLayout::compact(TilePlan plan)
{
    plan.remove(leftPress);
    plan.remove(rightPress);
    auto keys=plan.keys();
    // Pack large groups first, then the wide shoulder controls, then ordinary buttons.
    auto reference=defaults();
    std::stable_sort(keys.begin(),keys.end(),[&](const QString &a,const QString &b){
        const QRect x=reference.value(a,plan.value(a)),y=reference.value(b,plan.value(b));
        if(x.width()!=y.width())return x.width()>y.width();
        if(x.y()!=y.y())return x.y()<y.y();
        return x.x()<y.x();
    });
    TilePlan result;
    for(const auto &id:keys)if(!append(result,id,plan.value(id).size()))return plan;
    return result;
}

bool TileLayout::move(TilePlan &plan,const QString &id,QPoint topLeft)
{
    if(isStickPress(id)||!plan.contains(id)||!bounds.contains(topLeft))return false;
    const QRect source=plan.value(id), dest(topLeft,source.size());
    if(!bounds.contains(dest)||source==dest)return false;
    QString swap;
    for(auto it=plan.cbegin();it!=plan.cend();++it){
        if(it.key()==id||!dest.intersects(it.value()))continue;
        if(it.value()!=dest)return false;
        swap=it.key();
    }
    if(!swap.isEmpty())plan[swap]=source;
    plan[id]=dest;
    return true;
}

bool TileLayout::valid(const TilePlan &plan)
{
    const auto base=defaults();
    for(auto it=base.cbegin();it!=base.cend();++it)
        if(plan.value(it.key()).size()!=it.value().size())return false;
    TilePlan seen;
    for(auto it=plan.cbegin();it!=plan.cend();++it){
        if(isStickPress(it.key())||it.key().isEmpty()||it.key().size()>32||!fits(seen,it.value()))return false;
        seen.insert(it.key(),it.value());
    }
    return true;
}
bool TileLayout::save(const QString &path,const TilePlan &plan)
{
    if(!valid(plan)||!QDir().mkpath(QFileInfo(path).absolutePath()))return false;
    QJsonObject tiles;
    for(auto it=plan.cbegin();it!=plan.cend();++it){
        const auto r=it.value();tiles.insert(it.key(),QJsonArray{r.x(),r.y(),r.width(),r.height()});
    }
    const auto bytes=QJsonDocument(QJsonObject{{"version",layoutVersion},{"tiles",tiles}}).toJson();
    QSaveFile out(path);
    return out.open(QIODevice::WriteOnly)&&out.write(bytes)==bytes.size()&&out.commit();
}
TilePlan TileLayout::load(const QString &path)
{
    QFile in(path);
    if(!in.open(QIODevice::ReadOnly)||in.size()>65536)return defaults();
    const auto root=QJsonDocument::fromJson(in.readAll()).object();
    const int version=root.value("version").toInt();
    if(version!=1&&version!=layoutVersion)return defaults();
    const auto obj=root.value("tiles").toObject();
    TilePlan result;
    for(auto it=obj.begin();it!=obj.end();++it){
        // Version 1 stored L3/R3 separately. Discard only their obsolete rectangles
        // before collision checks, leaving every other coordinate and the file intact.
        if(isStickPress(it.key()))continue;
        const auto a=it.value().toArray();
        if(a.size()!=4)return defaults();
        for(int i=0;i<4;++i){
            int v=a.at(i).toInt(-1);
            if(v<0||v>Rows)return defaults();
        }
        result.insert(it.key(),QRect(a.at(0).toInt(),a.at(1).toInt(),a.at(2).toInt(),a.at(3).toInt()));
    }
    return valid(result)?result:defaults();
}
}
