#include "../include/druid.hpp"
#include "../include/knight.hpp"
#include "../include/elf.hpp"
#include <memory>

Elf::Elf(int x, int y, const std::string& name) : NPC(ElfType, x, y, name) {
    move_distance = 10;
    kill_distance = 50;
}
Elf::Elf(std::istream &is) : NPC(ElfType, is) {
    move_distance = 10;
    kill_distance = 50;
}

void Elf::print()
{
    std::cout << *this;
}


bool Elf::fight(std::shared_ptr<Elf> other) 
{
    fight_notify(other, false);
    return false;
}

bool Elf::fight(std::shared_ptr<Knight> other) 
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

bool Elf::fight(std::shared_ptr<Druid> other) 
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

bool Elf::accept(std::shared_ptr<NPC> other) {
    return other->fight(std::static_pointer_cast<Elf>(shared_from_this()));
}

void Elf::save(std::ostream &os) 
{
    os << ElfType << std::endl;
    NPC::save(os);
}

std::ostream &operator<<(std::ostream &os, Elf &elf)
{
    os << "elf: " << *static_cast<NPC *>(&elf) << std::endl;
    return os;
}