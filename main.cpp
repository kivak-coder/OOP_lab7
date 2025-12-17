#include "include/npc.hpp"
#include "include/elf.hpp"
#include "include/knight.hpp"
#include "include/druid.hpp"
#include <cerrno>
#include <fstream>
#include <memory>
#include <mutex>
#include <optional>
#include <ostream>
#include <queue>
#include <sstream>
#include <string>
#include <thread>
#include <array>

std::mutex prime_mutex;
using namespace std::chrono_literals;
bool game_running{true};


std::string generate_elf_name(int index) {
    static const std::vector<std::string> prefixes = {"Fire", "Ice", "Storm", "Shadow", "Ancient", 
                                                      "Golden", "Crystal", "Obsidian", "Thunder", "Night"};

    return prefixes[index % prefixes.size()];
}

std::string generate_knight_name(int index) {
    static const std::vector<std::string> first_names = {"Arthur", "Lancelot", "Galahad", "Percival", 
                                                         "Gawain", "Tristan", "Bedivere", "Kay", 
                                                         "Gareth", "Bors", "Ector", "Mordred"};

    return first_names[index % first_names.size()];
}

std::string generate_druid_name(int index) {
    static const std::vector<std::string> names = {"Skydancer", "Cloudchaser", "Stormrider", "Moonbeam",
                                                   "Starlight", "Windwhisper", "Sunflare", "Rainbowmane",
                                                   "Thunderhoof", "Silverwing", "Dreamweaver", "Aurora"};
    return names[index % names.size()];
}


// Text Observer
class TextObserver : public IFightObserver
{
private:
    TextObserver(){};

public:
    static std::shared_ptr<IFightObserver> get()
    {
        static TextObserver instance;
        return std::shared_ptr<IFightObserver>(&instance, [](IFightObserver *) {});
    }

    void on_fight(const std::shared_ptr<NPC> attacker, const std::shared_ptr<NPC> defender, bool win) override
    {
        if (win)
        {
            std::cout << std::endl
                      << "Murder --------" << std::endl;
            attacker->print();
            defender->print();
        }
    }
};

class FileObserver : public IFightObserver
{
private:

    FileObserver(){};
    std::ofstream log_file;

public:
    static std::shared_ptr<IFightObserver> get()
    {
        static FileObserver instance;
        return std::shared_ptr<IFightObserver>(&instance, [](IFightObserver *) {});
    }

    void on_fight(const std::shared_ptr<NPC> attacker, const std::shared_ptr<NPC> defender, bool win) override
    {

        if (!log_file.is_open()) {
            log_file.open("log.txt", std::ios::app);
        }

        if (win)
        {
            log_file << std::endl << "Murder --------" << std::endl;            
            log_file << "Attacker: " << attacker->name 
                     << " at (" << attacker->x << ", " << attacker->y << ")" << std::endl;
            log_file << "Defender: " << defender->name 
                     << " at (" << defender->x << ", " << defender->y << ")" << std::endl;
            
        }
        log_file.flush();
    }
};



// Фабрики -----------------------------------
std::shared_ptr<NPC> factory(std::istream &is)
{
    std::shared_ptr<NPC> result;
    int type{0};
    if (is >> type)
    {
        switch ((int)type)
        {
        case ElfType:
            result = std::make_shared<Elf>(is);
            break;
        case KnightType:
            result = std::make_shared<Knight>(is);
            break;
        case DruidType:
            result = std::make_shared<Druid>(is);
            break;
        }
    }
    else {
        std::cerr << "unexpected NPC type:" << type << std::endl;
        return nullptr;
    }

    if (result) {
        result->subscribe(TextObserver::get());
        result->subscribe(FileObserver::get());
    }

    return result;
}



std::shared_ptr<NPC> factory(NpcType type, int x, int y)
{
    std::cout << "Type:" << (int)type << std::endl;
    std::shared_ptr<NPC> result;
    std::string name;
    static int index = 0;
    switch (type)
    {
    case ElfType:
        name = generate_elf_name(index);
        result = std::make_shared<Elf>(x, y, name);
        break;
    case KnightType:
        name = generate_knight_name(index + 1);
        result = std::make_shared<Knight>(x, y, name);
        break;
    case DruidType:
        name = generate_druid_name(index + 2);
        result = std::make_shared<Druid>(x, y, name);
        break;
    default:
        return nullptr;
        break;
    }
    if (result) {
        result->subscribe(TextObserver::get());
        result->subscribe(FileObserver::get());
    }

    ++index;

    return result;
}

// save array to file
void save(const set_t &array, const std::string &filename)
{
    std::ofstream fs(filename); 
    fs << array.size() << std::endl;
    for (auto &n : array)
        n->save(fs);
    fs.flush(); 
    fs.close(); 
}

set_t load(const std::string &filename)
{
    set_t result;
    std::ifstream is(filename); 
    if (is.good() && is.is_open())
    {
        int count;
        is >> count;
        is.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        for (int i = 0; i < count; ++i) {
            auto npc = factory(is);
            if (!npc) {
                std::cerr << "Failed to load npc" << std::endl;
            }
            result.insert(npc);
        }
        is.close();
   
    }
    else
        std::cerr << "Error: " << std::strerror(errno) << std::endl;
    return result;
}

// print to screen
std::ostream &operator<<(std::ostream &os, const set_t &array)
{
    for (auto &n : array) {
        if (n) {
            n->print();
        }
    }
    return os;
}
   

set_t fight(const set_t &array, size_t distance)
{
    set_t dead_list;

    for (const auto &attacker : array)
        for (const auto &defender : array)
            if ((attacker != defender) && (attacker->is_close(defender, attacker->get_kill_distance())))
            {
                bool success{false};
                success = defender->accept(attacker);
                if (success)
                    dead_list.insert(defender);
            }

    return dead_list;
}

struct print : std::stringstream // че тут происзодит?????????????
{
    ~print()
    {
        static std::mutex mtx;
        std::lock_guard<std::mutex> lck(prime_mutex);
        std::cout << this->str();
        std::cout.flush();
    }
};

struct FightEvent {
    std::shared_ptr<NPC> attacker;
    std::shared_ptr<NPC> defender;
};

class FightManager {
    private:
        std::queue<FightEvent> events;
        FightManager() {};
        std::mutex mtx;
    public:
        static FightManager &get() {
            static FightManager instance;
            return  instance;
        }

        void add_event(FightEvent && event) {
            std::lock_guard<std::mutex> lck(mtx);
            events.push(event);
        }

        void operator()() {
            while (game_running) {
                std::optional<FightEvent> event;
                if (!events.empty()) {
                    std::lock_guard<std::mutex> lck(mtx);
                    event = events.front();
                    events.pop();
                }

                if (event) {
                    if (event->attacker->is_alive() && event->defender->is_alive()) {
                        if (event->defender->accept(event->attacker)) {
                            event->defender->must_die();
                        }
                    }
                }
            std::this_thread::sleep_for(100ms);
            }
        }
};

int main()
{
    set_t array; // монстры

    const int MAX_X{100};
    const int MAX_Y{100};

    // Гененрируем начальное распределение монстров
    std::cout << "Generating ..." << std::endl;
    for (size_t i = 0; i < 50; ++i)
        array.insert(factory(NpcType(std::rand() % 3 + 1),
                             std::rand() % MAX_X,
                             std::rand() % MAX_Y));
    std::cout << "Saving ..." << std::endl;

    save(array, "npc.txt");

    std::cout << "Loading ..." << std::endl;
    array = load("npc.txt");

    std::cout << "Fighting ..." << std::endl
              << array;

    auto game_start = std::chrono::steady_clock::now();

    std::thread fight_thread(std::ref(FightManager::get()));

    std::thread move_thread([&array, MAX_X, MAX_Y]() {
        while (game_running) {
            for (const std::shared_ptr<NPC> & npc : array)  {
                if (npc->is_alive())
                    npc->move(std::rand() % (2 * npc->get_move_distance() + 1) - npc->get_move_distance(), 
                std::rand() % (2 * npc->get_move_distance() + 1) - npc->get_move_distance(), MAX_X, MAX_Y);
            }

            for (const std::shared_ptr<NPC> & npc : array) {
                for (const std::shared_ptr<NPC> & other : array) {
                    if (other != npc && npc->is_alive() && other->is_alive() && npc->is_close(other, npc->get_kill_distance())) 
                        FightManager::get().add_event({npc, other});
                }
            }
            std::this_thread::sleep_for(10ms);
        }
    });   

    while (game_running) {
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - game_start);
        
        if (elapsed.count() >= 30) {
            game_running = false;
            break;
        }
            
        const int grid{20}, step_x{MAX_X / grid}, step_y{MAX_Y / grid};
        std::array<char, grid * grid> fields{0}; 
        fields.fill(0);

        for (const std::shared_ptr<NPC> & npc : array) {
            const auto [x, y] = npc->position();
            int i = std::max((x / step_x) % MAX_X - 1, 0);
            int j = std::max((y / step_y) % MAX_Y - 1, 0);

            if (npc->is_alive()) {
                switch (npc->get_type())
                {
                case DruidType:
                    fields[i + grid * j] = 'D';
                    break;
                case KnightType:
                    fields[i + grid * j] = 'K';
                    break;
                case ElfType:
                    fields[i + grid * j] = 'E';
                    break;

                default:
                    break;
                }
            }
            else
                fields[i + grid * j] = '.';
        }
        std::lock_guard<std::mutex> lck(prime_mutex);
        for (int j = 0; j < grid; ++j)
        {
            for (int i = 0; i < grid; ++i)
            {
                char c = fields[i + j * grid];
                if (c != 0)
                    std::cout << "[" << c << "]";
                else
                    std::cout << "[ ]";
            }
            std::cout << std::endl;
        }
        std::cout << std::endl;
        std::this_thread::sleep_for(1s);
    };

    move_thread.join();
    fight_thread.join();

    std::cout << "\n=== Game Over! Survivors after 30 seconds: ===\n";
    int survivor_count = 0;
    for (const auto& npc : array) {
        if (npc->is_alive()) {
            npc->print();
            survivor_count++;
        }
    }
    std::cout << "Total survivors: " << survivor_count << std::endl;

    return 0;
}
