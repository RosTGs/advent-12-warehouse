#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

namespace warehouse
{
using Key = std::string;
struct Delivery { Key id, sku, label; int due; };
struct Line { Key order, sku; int due, quantity; std::vector<Key> shipped; };
struct Tables
{
    std::map<Key, int> settings, mass;
    std::vector<Delivery> deliveries;
    std::vector<Line> orders;
    bool load(const Key& settingsCsv, const Key& skuCsv, const Key& inboundCsv, const Key& orderCsv);
    int value(const Key& name) const { return settings.at(name); }
};
struct Pallet { Key id, sku, label, location, lastBin; };
enum class Result { Moved, Shipped, Staged, Stale, Occupied, Heavy, Unknown, Alignment, Finished, Route };
struct Alignment { double distanceCm = 0, angleDeg = 0, speedCmS = 0; };

class Shift
{
public:
    explicit Shift(const Tables& source);
    void advanceTo(int seconds);
    Result move(const Key& id, const Key& expectedFrom, const Key& to, Alignment alignment = {});
    std::vector<Key> locate(const Key& sku) const;
    std::vector<Key> search(const Key& query) const;
    int available(int kg, char tier) const;
    Key occupant(const Key& address) const;
    const std::map<Key, Pallet>& inventory() const { return pallets; }
    const std::map<Key, int>& bins() const { return binLimits; }
    const std::vector<Line>& orders() const { return lines; }
    int pending() const;
    int completed() const;
    int elapsed() const { return clock; }
    int relocations() const { return transfers; }
    bool ended() const;
    void nextShift();
    int index() const { return shiftIndex; }
    Key encode() const;
    bool restore(const Key& text);
private:
    Tables data;
    std::vector<Line> lines;
    std::map<Key, Pallet> pallets;
    // Derived indexes only. Save files contain one authoritative address per pallet.
    std::map<Key, Key> byAddress;
    std::map<Key, std::set<Key>> bySku;
    void index(const Pallet& p);
    void relocate(Pallet& p, const Key& to);
    std::map<Key, int> binLimits;
    std::vector<Delivery> incoming;
    int shiftIndex = 0;
    size_t nextDelivery = 0;
    int clock = 0, transfers = 0;
    void receive();
};
}
