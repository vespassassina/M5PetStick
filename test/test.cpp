#include "../core/game.h"
#include <cassert>
#include <cstdio>
#include <vector>
static void run(Game &g, Input in, float s) { for (float t = 0; t < s; t += .05f) update(g, in, .05f); }
static void press(Game &g, bool a) { Input i; (a ? i.a : i.b) = true; update(g, i, .05f); update(g, Input{}, .05f); }
static Game island() { Game g; press(g, true); run(g, {}, 5); return g; }
int main() {
  { Game g; press(g, false); press(g, false); assert(g.species == 2); press(g, false); assert(g.species == 0);
    press(g, false); press(g, true); assert(g.screen == Screen::Hatch); run(g, {}, 5);
    assert(g.screen == Screen::Island && g.species == 1); }
  { Game g = island(); g.hunger = 60; press(g, true); assert(apple_count(g) == 1); run(g, {}, 30);
    assert(apple_count(g) == 0 && g.hunger < 40); }
  { Game g = island(); Input n; n.hour = 23; run(g, n, 1); assert(g.asleep); float x = g.x; run(g, n, 20); assert(g.x == x); }
  { Game g = island(); float x = g.x; Input i; i.tilt = 1; run(g, i, 1); assert(g.x > x + 10);
    run(g, i, 60); assert(g.x < WORLD - 40); }
  { Game g = island(); Input i; i.shake = true; update(g, i, .05f); assert(apple_count(g) >= 2);
    for (int k = 0; k < 20; k++) update(g, i, .05f); assert(apple_count(g) <= MAX_APPLES); }
  { Game g = island(); g.hunger = 10; elapse(g, 3600 * 5); assert(g.hunger > 40); elapse(g, 1e9f); assert(g.hunger == 100);
    elapse(g, -500); assert(g.hunger == 100); }
  { Game g = island(); Input i; i.a = i.b = true; run(g, i, 3.2f); assert(g.screen == Screen::Eggs);
    run(g, i, 1); assert(g.screen == Screen::Eggs); }
  { std::vector<uint16_t> a(W * H), b(W * H); Game g = island(); render(g, {}, a.data()); g.species = 1;
    render(g, {}, b.data()); assert(a != b); }
  puts("all tests passed");
}
