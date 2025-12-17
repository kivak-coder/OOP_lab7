
#include "../include/npc.hpp"
#include <cstdlib>
#include <ostream>
#include <string>

NPC::NPC(NpcType t, int _x, int _y, const std::string& _name) 
    : type(t), x(_x), y(_y), name(_name) 
{
    if (name.empty()) {
        name = "Unnamed";
    }
}

NPC::NPC(NpcType t, std::istream &is) : type(t)
{
    is >> x;
    is >> y;
    is >> std::ws;
    std::getline(is, name); 

    if (name.empty()) {
        name = "Unnamed";
    }
}

void NPC::subscribe(std::shared_ptr<IFightObserver> observer)
{
   observers.push_back(observer);
}

void NPC::fight_notify(const std::shared_ptr<NPC> defender, bool win)
{
    for (auto &o : observers)
        o->on_fight(shared_from_this(), defender, win);
}

bool NPC::is_close(const std::shared_ptr<NPC> &other, size_t distance) const
{
    std::shared_lock lock1(mtx);
    auto pos = other->position();
    auto kill_dist = get_kill_distance();

    if (std::pow(x - pos.first, 2) + std::pow(y - pos.second, 2) <= std::pow(kill_dist, 2))
        return true;
    else
        return false;
}

NpcType NPC::get_type() const {
    std::shared_lock lock(mtx);
    return  type;
}

std::pair<int, int> NPC::position() const {
    std::shared_lock lock(mtx);
    return {x, y};
}


void NPC::save(std::ostream &os)
{
    os << x << std::endl;
    os << y << std::endl;
    os << name << std::endl;
}

std::ostream &operator<<(std::ostream &os, NPC &npc)
{
    std::shared_lock lock(npc.mtx);  
    os << npc.name << " {x:" << npc.x << ", y:" << npc.y << "}";
    return os;
}

bool NPC::is_alive() const {
    std::shared_lock lock(mtx);
    return alive;
}

void NPC::must_die() {
    std::lock_guard lock(mtx); 
    alive = false;
}

void NPC::move(int shift_x, int shift_y, int max_x, int max_y) {
    std::lock_guard lock(mtx); 

    if ((x + shift_x >= 0) && (x + shift_x <= max_x))
        x += shift_x;
    if ((y + shift_y >= 0) && (y + shift_y <= max_y))
        y += shift_y;
}

int NPC::throw_cube() const {
    return rand() % 6 + 1;
}

int NPC::get_kill_distance() const {
    std::shared_lock lock(mtx);
    return kill_distance;
}

int NPC::get_move_distance() const {
    std::shared_lock lock(mtx);
    return move_distance;
}