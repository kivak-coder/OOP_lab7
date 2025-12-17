#include "../include/knight.hpp"
#include "../include/druid.hpp"
#include "../include/elf.hpp"
#include <memory>

Druid::Druid(int x, int y, const std::string& name) : NPC(DruidType, x, y, name) {
    move_distance = 10;
    kill_distance = 10;
}

Druid::Druid(std::istream &is) : NPC(DruidType, is) {
    move_distance = 10;
    kill_distance = 10;
}

void Druid::print()
{
    std::cout << *this;
}

void Druid::save(std::ostream &os)
{
    os << DruidType << std::endl;
    NPC::save(os);
}


bool Druid::fight(std::shared_ptr<Druid> other)
{    
    int def = throw_cube();
    int att = throw_cube();
    if (att > def) {
        fight_notify(other, true);
        return true;
    } else {
        fight_notify(other, false);
        return false;
    }
}

bool Druid::fight(std::shared_ptr<Knight> other)
{
    fight_notify(other, false);
    return false;
}

bool Druid::fight(std::shared_ptr<Elf> other)
{
    fight_notify(other, false);
    return false;
}

bool Druid::accept(std::shared_ptr<NPC> other) {
    return other->fight(std::static_pointer_cast<Druid>(shared_from_this()));
}

std::ostream &operator<<(std::ostream &os, Druid &druid)
{
    os << "druid: " << *static_cast<NPC *>(&druid) << std::endl;
    return os;
}