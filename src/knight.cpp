#include "../include/knight.hpp"
#include "../include/druid.hpp"
#include "../include/elf.hpp"
#include <memory>

Knight::Knight(int x, int y, const std::string&name) : NPC(KnightType, x, y, name) {
    move_distance = 30;
    kill_distance = 10;
}
Knight::Knight(std::istream &is) : NPC(KnightType, is) {
    move_distance = 30;
    kill_distance = 10;
}

void Knight::print()
{
    std::cout << *this;
}

void Knight::save(std::ostream &os)
{
    os << KnightType << std::endl;
    NPC::save(os);
}


bool Knight::fight(std::shared_ptr<Druid> other)
{
    fight_notify(other, false);
    return false;
}

bool Knight::fight(std::shared_ptr<Knight> other)
{
    fight_notify(other, false);
    return false;
}

bool Knight::fight(std::shared_ptr<Elf> other)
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

bool Knight::accept(std::shared_ptr<NPC> other) {
    return other->fight(std::static_pointer_cast<Knight>(shared_from_this()));
}

std::ostream &operator<<(std::ostream &os, Knight &knight)
{
    os << "knight: " << *static_cast<NPC *>(&knight) << std::endl;
    return os;
}