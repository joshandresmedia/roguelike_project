 /* Roguelike.cpp
   Single-file, buildable C++17 example demonstrating Map and RNG primitives,
   with a small self-test (assertions) and ASCII map output.

   Compile (macOS / Linux):
     clang++ -std=c++17 -O2 -Wall Roguelike.cpp -o roguelike
     ./roguelike
*/

#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <utility>
#include <algorithm>
#include <cassert>
#include <cstdint>

enum class Tile : unsigned char { Wall = 0, Floor = 1, Stairs = 2, Potion = 3 };

struct Rect { int x, y, w, h; };

class RNG {
public:
    static RNG& global() { static RNG inst; return inst; }
    int i(int lo, int hi) { std::uniform_int_distribution<int> d(lo, hi); return d(eng); }
    bool chance(double p) { std::uniform_real_distribution<double> d(0.0, 1.0); return d(eng) < p; }
private:
    RNG() {
        uint64_t seed = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        eng.seed(seed);
    }
    std::mt19937_64 eng;
};

class Map {
public:
    Map(int w, int h) : W(w), H(h), t(w * h, Tile::Wall) {}
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < W && y < H; }
    Tile& at(int x, int y) { return t[y * W + x]; }
    Tile atc(int x, int y) const { return t[y * W + x]; }
    void fill(Tile val) { std::fill(t.begin(), t.end(), val); }
    void carveRoom(const Rect& r) {
        for (int y = r.y; y < r.y + r.h; ++y) 
            for (int x = r.x; x < r.x + r.w; ++x)
                if (in(x, y)) at(x, y) = Tile::Floor;
    }
    void carveHTunnel(int x1, int x2, int y) {
        if (x1 > x2) std::swap(x1, x2);
        for (int x = x1; x <= x2; ++x) if (in(x, y)) at(x, y) = Tile::Floor;
    }
    void carveVTunnel(int y1, int y2, int x) {
        if (y1 > y2) std::swap(y1, y2);
        for (int y = y1; y <= y2; ++y) if (in(x, y)) at(x, y) = Tile::Floor;
    }
    std::pair<int,int> randomFloor() const {
        for (int attempts = 0; attempts < 10000; ++attempts) {
            int x = RNG::global().i(1, W-2);
            int y = RNG::global().i(1, H-2);
            if (atc(x,y) == Tile::Floor) return {x,y};
        }
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                if (atc(x,y) == Tile::Floor) return {x,y};
        return {1,1};
    }
    int W, H;
private:
    std::vector<Tile> t;
};

static void run_self_tests() {
    Map m(20, 20);
    m.fill(Tile::Wall);
    Rect r{2,2,5,5};
    m.carveRoom(r);

    for (int y = 2; y < 7; ++y)
        for (int x = 2; x < 7; ++x)
            assert(m.atc(x,y) == Tile::Floor && "carveRoom must create floors inside rect");

    m.fill(Tile::Wall);
    m.carveHTunnel(2, 8, 5);
    for (int x = 2; x <= 8; ++x) assert(m.atc(x,5) == Tile::Floor);

    m.fill(Tile::Wall);
    m.carveVTunnel(3, 9, 4);
    for (int y = 3; y <= 9; ++y) assert(m.atc(4,y) == Tile::Floor);

    std::cout << "Self-tests passed\n";
}

int main() {
    run_self_tests();

    Map map(40, 20);
    map.fill(Tile::Wall);

    Rect r1{2, 2, 8, 5};
    Rect r2{15, 3, 7, 6};
    map.carveRoom(r1);
    map.carveRoom(r2);
    map.carveHTunnel(8, 15, 4);

    auto [px, py] = map.randomFloor();

    // Set terminal to raw mode for arrow key input
    system("stty raw -echo");
    while (true) {
        // Clear screen (ANSI escape code)
        std::cout << "\033[2J\033[1;1H";
        for (int y = 0; y < map.H; ++y) {
            for (int x = 0; x < map.W; ++x) {
                if (x == px && y == py) { std::cout << '@'; continue; }
                Tile t = map.atc(x,y);
                char c = (t == Tile::Wall ? '#' : (t == Tile::Floor ? '.' : '?'));
                std::cout << c;
            }
            std::cout << '\n';
        }
        std::cout << "\nMove with arrow keys, q to quit: ";
        std::cout.flush();
        char c = getchar();
        if (c == 'q' || c == 'Q') break;
        int dx = 0, dy = 0;
        if (c == '\033') { // ANSI escape sequence
            char c1 = getchar();
            if (c1 == '[') {
                char c2 = getchar();
                if (c2 == 'A') dy = -1; // Up
                else if (c2 == 'B') dy = 1; // Down
                else if (c2 == 'C') dx = 1; // Right
                else if (c2 == 'D') dx = -1; // Left
            }
        }
        int nx = px + dx, ny = py + dy;
        if (map.in(nx, ny) && map.atc(nx, ny) == Tile::Floor) {
            px = nx; py = ny;
        }
    }
    // Restore terminal mode
    system("stty sane");
    std::cout << "Goodbye!\n";
    return 0;
}
