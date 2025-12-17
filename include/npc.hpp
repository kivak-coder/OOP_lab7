#pragma once
#include <iostream>
#include <memory>
#include <cstring>
#include <shared_mutex>
#include <string>
#include <set>
#include <math.h>
#include <vector>

// type for npcs
struct NPC;
struct Knight;
struct Druid;
struct Elf;
using set_t = std::set<std::shared_ptr<NPC>>;

enum NpcType
{
    Unknown = 0,
    KnightType = 1,
    DruidType = 2,
    ElfType = 3
};

struct IFightObserver{
    virtual void on_fight(const std::shared_ptr<NPC> attacker,const std::shared_ptr<NPC> defender,bool win) = 0;
};

struct NPC : public std::enable_shared_from_this<NPC>
{
        mutable std::shared_mutex mtx;
        NpcType type;
        int x{0};
        int y{0};
        std::string name;
        bool alive{true};
        int move_distance{0};
        int kill_distance{0};
        std::vector<std::shared_ptr<IFightObserver>> observers;

        NPC(NpcType t, int _x, int _y, const std::string& name);
        NPC(NpcType t, std::istream &is);

        void subscribe(std::shared_ptr<IFightObserver>observer );
        void fight_notify(const std::shared_ptr<NPC> defender,bool win);
        virtual bool is_close(const std::shared_ptr<NPC> &other, size_t distance) const;

        virtual bool fight(std::shared_ptr<Knight> other) = 0;
        virtual bool fight(std::shared_ptr<Druid> other) = 0;
        virtual bool fight(std::shared_ptr<Elf> other) = 0;

        virtual bool accept(std::shared_ptr<NPC> other) = 0;

        virtual void print() = 0;

        virtual void save(std::ostream &os);

        friend std::ostream &operator<<(std::ostream &os, NPC &npc);

        std::pair<int, int> position() const;
        NpcType get_type() const;

        bool is_alive() const;
        void must_die(); 
        void move(int shift_x, int shift_y, int max_x, int max_y);
        int throw_cube() const;
        int get_kill_distance() const;
        int get_move_distance() const;
};