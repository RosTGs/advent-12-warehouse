#include "WarehouseShift.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <set>

namespace warehouse
{
namespace
{
using Row = std::vector<Key>;
bool read(const Key& csv, const Key& header, std::vector<Row>& rows)
{
    std::istringstream stream(csv);
    Key line;
    auto next = [&]() {
        if (!std::getline(stream, line)) return false;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return true;
    };
    if (!next() || line != header) return false;
    size_t width = 1 + std::count(header.begin(), header.end(), ',');
    while (next())
    {
        if (line.empty()) continue;
        std::istringstream fields(line);
        Row row;
        Key field;
        while (std::getline(fields, field, ',')) row.push_back(field);
        if (row.size() != width || std::find(row.begin(), row.end(), "") != row.end()) return false;
        rows.push_back(row);
    }
    return !rows.empty();
}
bool number(const Key& text, int& result)
{
    const auto end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, result);
    return parsed.ec == std::errc{} && parsed.ptr == end && result >= 0;
}
}
bool Tables::load(const Key& settingsCsv, const Key& skuCsv, const Key& inboundCsv, const Key& orderCsv)
{
    std::vector<Row> settingsRows, skuRows, inbound, orderRows;
    if (!read(settingsCsv,"Name,Value",settingsRows) || !read(skuCsv,"Name,MassKg",skuRows)
        || !read(inboundCsv,"Name,DueSec,Sku,Label",inbound) || !read(orderCsv,"Name,OrderId,DueSec,Sku,Quantity",orderRows)) return false;
    Tables parsed;
    int n = 0;
    for (auto& r : settingsRows)
        if (!number(r[1],n) || !n || !parsed.settings.emplace(r[0],n).second) return false;
    for (auto key : {"Rows","Sections","Levels","ReceivingSlots","LowerKg","UpperKg","TruckKg","ForkMinCm","ForkMaxCm",
                     "ReachCm","AngleDeg","HandlingSpeedCmS","ShiftSec","AisleCm","UpperShelfCm","DriveSpeedCmS","TurnDegS","LiftSpeedCmS"})
        if (!parsed.settings.count(key)) return false;
    if (parsed.value("Rows") > 26 || parsed.value("Sections") > 99 || parsed.value("Levels") != 2 ||
        parsed.value("UpperShelfCm") > parsed.value("ForkMaxCm") || parsed.value("UpperShelfCm") <= parsed.value("ForkMinCm")) return false;
    for (auto& r : skuRows)
        if (!number(r[1],n) || !n || !parsed.mass.emplace(r[0],n).second) return false;
    std::set<Key> ids;
    for (auto& r : inbound)
    {
        if (!ids.insert(r[0]).second || !number(r[1],n) || !parsed.mass.count(r[2]) || !parsed.mass.count(r[3])) return false;
        if (!parsed.deliveries.empty() && n < parsed.deliveries.back().due) return false;
        parsed.deliveries.push_back({r[0],r[2],r[3],n});
    }
    ids.clear();
    for (auto& r : orderRows)
    {
        int qty = 0;
        if (!ids.insert(r[0]).second || !number(r[2],n) || !number(r[4],qty) || !qty || !parsed.mass.count(r[3])) return false;
        parsed.orders.push_back({r[1],r[3],n,qty,{}});
    }
    *this = std::move(parsed);
    return true;
}

Shift::Shift(const Tables& source) : data(source), lines(source.orders)
{
    for (int r=0; r<data.value("Rows"); ++r)
        for (int s=1; s<=data.value("Sections"); ++s)
        {
            Key section = Key(1, static_cast<char>('A'+r)) + (s<10 ? "0" : "") + std::to_string(s);
            binLimits.emplace(section+"-L", data.value("LowerKg"));
            binLimits.emplace(section+"-U", data.value("UpperKg"));
        }
    nextShift();
}

Key Shift::occupant(const Key& address) const
{
    const auto it=byAddress.find(address);
    return it==byAddress.end() ? Key{} : it->second;
}

void Shift::index(const Pallet& p)
{
    if (p.location=="Shipped") return;
    byAddress.emplace(p.location,p.id);
    bySku[p.sku].insert(p.id);
}

void Shift::relocate(Pallet& p, const Key& to)
{
    byAddress.erase(p.location);
    p.location=to;
    if (to=="Shipped") bySku.at(p.sku).erase(p.id);
    else byAddress.emplace(to,p.id);
}

int Shift::available(int kg, char tier) const
{
    return static_cast<int>(std::count_if(binLimits.begin(),binLimits.end(),[&](const auto& bin){
        return bin.first.back()==tier && kg<=bin.second && !byAddress.count(bin.first);
    }));
}

void Shift::receive()
{
    for (int i=1; i<=data.value("ReceivingSlots") && nextDelivery<incoming.size(); ++i)
    {
        const auto& next = incoming[nextDelivery];
        if (next.due > clock) break;
        Key slot = "R"+std::to_string(i);
        if (!occupant(slot).empty()) continue;
        Key id = next.id;
        auto added=pallets.emplace(id,Pallet{id,next.sku,next.label,slot,{}});
        if (added.second) index(added.first->second);
        ++nextDelivery;
    }
}

void Shift::advanceTo(int seconds)
{
    clock = std::clamp(seconds,clock,data.value("ShiftSec"));
    receive();
}
int Shift::pending() const
{
    return static_cast<int>(std::count_if(incoming.begin()+nextDelivery, incoming.end(),
        [this](const Delivery& d){return d.due<=clock;}));
}
bool Shift::ended() const
{
    return clock>=data.value("ShiftSec") || std::all_of(lines.begin(),lines.end(),[](const Line& l){return static_cast<int>(l.shipped.size())==l.quantity;});
}
int Shift::completed() const
{
    std::set<Key> all, open;
    for (auto& line : lines)
    {
        all.insert(line.order);
        if (static_cast<int>(line.shipped.size())<line.quantity) open.insert(line.order);
    }
    return static_cast<int>(all.size()-open.size());
}
std::vector<Key> Shift::locate(const Key& sku) const
{
    const auto it=bySku.find(sku);
    if (it==bySku.end()) return {};
    return {it->second.begin(),it->second.end()};
}

std::vector<Key> Shift::search(const Key& query) const
{
    auto upper=[](Key s) {
        for (char& ch:s) if (ch>='a' && ch<='z') ch=static_cast<char>(ch-'a'+'A');
        return s;
    };
    Key key=upper(query);
    std::vector<Key> result;
    for (const auto& group:bySku)
    {
        const bool all=upper(group.first).find(key)!=Key::npos;
        for (const auto& id:group.second)
            if (all || upper(id).find(key)!=Key::npos ||
                upper(pallets.at(id).location).find(key)!=Key::npos) result.push_back(id);
    }
    return result;
}

Result Shift::move(const Key& id, const Key& expectedFrom, const Key& to, Alignment a)
{
    if (ended()) return Result::Finished;
    auto item = pallets.find(id);
    if (item==pallets.end()) return Result::Unknown;
    auto& p = item->second;
    if (expectedFrom!=p.location || p.location=="Shipped") return Result::Stale;
    if ((to=="Fork")== (p.location=="Fork")) return Result::Route;
    if (!(std::abs(a.distanceCm)<=data.value("ReachCm") && std::abs(a.angleDeg)<=data.value("AngleDeg")
          && std::abs(a.speedCmS)<=data.value("HandlingSpeedCmS"))) return Result::Alignment;
    if (!occupant(to).empty()) return Result::Occupied;
    const int kg = data.mass.at(p.sku);
    Result result = Result::Moved;
    if (to=="Fork")
    {
        if (kg>data.value("TruckKg")) return Result::Heavy;
    }
    else if (to=="Dispatch")
    {
        auto line = std::find_if(lines.begin(),lines.end(),[&](const Line& l){
            return l.due<=clock && l.sku==p.sku && static_cast<int>(l.shipped.size())<l.quantity;
        });
        if (line!=lines.end())
        {
            line->shipped.push_back(id);
            relocate(p,"Shipped");
            return Result::Shipped;
        }
        result = Result::Staged;
    }
    else
    {
        auto bin=binLimits.find(to);
        if (bin==binLimits.end()) return Result::Unknown;
        if (kg>bin->second) return Result::Heavy;
        if (!p.lastBin.empty() && to!=p.lastBin) ++transfers;
        p.lastBin = to;
    }
    relocate(p,to);
    if (to=="Fork") receive();
    return result;
}

void Shift::nextShift()
{
    incoming.erase(incoming.begin(),incoming.begin()+nextDelivery);
    for (auto& waiting : incoming) waiting.due=0;
    nextDelivery=0; clock=0; transfers=0;
    ++shiftIndex;
    for (auto d : data.deliveries)
    {
        d.id="S"+std::to_string(shiftIndex)+"-"+d.id;
        incoming.push_back(d);
    }
    lines=data.orders;
    receive();
}

Key Shift::encode() const
{
    std::ostringstream s;
    s<<shiftIndex<<' '<<clock<<' '<<transfers<<' '<<pallets.size()<<'\n';
    for (const auto& row:pallets)
    {
        const auto& p=row.second;
        s<<std::quoted(p.id)<<' '<<std::quoted(p.sku)<<' '<<std::quoted(p.label)<<' '
         <<std::quoted(p.location)<<' '<<std::quoted(p.lastBin)<<'\n';
    }
    s<<incoming.size()-nextDelivery<<'\n';
    for (size_t i=nextDelivery;i<incoming.size();++i)
    {
        const auto& d=incoming[i];
        s<<std::quoted(d.id)<<' '<<std::quoted(d.sku)<<' '<<std::quoted(d.label)<<' '<<d.due<<'\n';
    }
    for (const auto& l:lines)
    {
        s<<l.shipped.size();
        for (const auto& id:l.shipped) s<<' '<<std::quoted(id);
        s<<'\n';
    }
    return s.str();
}

bool Shift::restore(const Key& text)
{
    Shift restored(data);
    restored.incoming.clear(); restored.pallets.clear(); restored.byAddress.clear(); restored.bySku.clear(); restored.nextDelivery=0;
    std::istringstream s(text);
    int count=0;
    if (!(s>>restored.shiftIndex>>restored.clock>>restored.transfers>>count) || count<0 || count>100000 ||
        restored.shiftIndex<1 || restored.clock<0 || restored.clock>data.value("ShiftSec") || restored.transfers<0) return false;
    std::set<Key> used,ids;
    for (int i=0;i<count;++i)
    {
        Pallet p;
        if (!(s>>std::quoted(p.id)>>std::quoted(p.sku)>>std::quoted(p.label)>>std::quoted(p.location)>>std::quoted(p.lastBin))
            || p.id.empty() || !data.mass.count(p.sku) || !ids.insert(p.id).second || !data.mass.count(p.label)) return false;
        bool valid=binLimits.count(p.location) || p.location=="Shipped" || p.location=="Fork" || p.location=="Dispatch";
        for (int j=1;j<=data.value("ReceivingSlots");++j) valid |= p.location=="R"+std::to_string(j);
        if (!valid || (!p.lastBin.empty() && !binLimits.count(p.lastBin)) ||
            (p.location!="Shipped" && !used.insert(p.location).second) ||
            (binLimits.count(p.location) && data.mass.at(p.sku)>binLimits.at(p.location))) return false;
        if ((p.location=="Fork" && data.mass.at(p.sku)>data.value("TruckKg")) ||
            (binLimits.count(p.location) && p.lastBin!=p.location)) return false;
        restored.pallets.emplace(p.id,p);
        restored.index(p);
    }
    if (!(s>>count) || count<0 || count>100000) return false;
    int prior=0;
    for (int i=0;i<count;++i)
    {
        Delivery d;
        if (!(s>>std::quoted(d.id)>>std::quoted(d.sku)>>std::quoted(d.label)>>d.due) ||
            d.id.empty() || !data.mass.count(d.sku) || !data.mass.count(d.label) || !ids.insert(d.id).second ||
            d.due<prior || d.due>data.value("ShiftSec")) return false;
        prior=d.due; restored.incoming.push_back(d);
    }
    std::set<Key> credited;
    for (auto& line:restored.lines)
    {
        if (!(s>>count) || count<0 || count>line.quantity || (count>0 && restored.clock<line.due)) return false;
        for (int i=0;i<count;++i)
        {
            Key id;
            if (!(s>>std::quoted(id))) return false;
            auto found=restored.pallets.find(id);
            if (!credited.insert(id).second || found==restored.pallets.end() ||
                found->second.sku!=line.sku || found->second.location!="Shipped") return false;
            line.shipped.push_back(id);
        }
    }
    s>>std::ws;
    if (!s.eof()) return false;
    *this=std::move(restored);
    return true;
}
}
