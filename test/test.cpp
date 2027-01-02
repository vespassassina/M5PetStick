#include <map>
#include <memory>
#include <set>
#include "../core/pack.h"
#include "../core/photo.h"
#include "../core/brain.h"
#include "../core/claude.h"
#include "../core/clock.h"
#include "../core/game.h"
#include "../core/outside.h"
#include "../core/draw.h"
#include "../core/feast.h"
#include "../core/emote.h"
#include "../core/hub.h"
#include "../core/save.h"
#include "../core/qr.h"
#include "../core/sense.h"
#include "../core/voice.h"
#include "../core/beam.h"
#include "../core/radar.h"
#include "../core/addons.h"
#include "../core/cardputer.h"
#include "../core/voice_stream.h"
#include "../core/inner.h"
#include "../core/web.h"
#include "../core/outside.h"
#include <cmath>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <map>
#include <string>
#include <vector>
#define CHECK(c) do { if (!(c)) { printf("FAILED line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
static void run(Game &g, Input in, float s) { for (float t = 0; t < s; t += .05f) update(g, in, .05f); }
static void press(Game &g, bool a, Input i = {}) { Input up = i; (a ? i.a : i.b) = true; update(g, i, .05f); update(g, up, .05f); }
static Game island() { Game g; press(g, true); run(g, {}, 5); g.id = 0; g.x = g.goal = 416; g.hunger = g.energy = g.fun = g.love = 30; g.lonely = 0; return g; }
static void use(Game &g, Tool t, Input i = {}) { g.tool = t; g.going = false; g.tools = 3; g.sub = true; press(g, true, i); }
static Input at(int hour) { Input i; i.hour = hour; return i; }
static bool says_name(const Game &g, const char *s) { return menu_name(g) && std::string(menu_name(g)) == s; }
static std::vector<uint16_t> pic(const Game &g, Input i = {}) { std::vector<uint16_t> v(W * H); render(g, i, v.data()); return v; }

static void feasts() {  // docs/specs/festivals.md: the winter calendar, every day of two years
  static constexpr int LEN[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  int seen[int(Feast::Count)] = {}, most[int(Feast::Count)] = {};
  Feasting was;
  for (int y : {2027, 2028})
    for (int mo = 1; mo <= 12; mo++)
      for (int d = 1; d <= LEN[mo - 1] + (mo == 2 && y % 4 == 0); d++) {
        const Feasting f = feasting({y, mo, d, 12, 0}, true);
        const int md = mo * 100 + d, easter = y == 2027 ? 328 : 416;
        const Feast want = md >= easter - 7 && md <= easter ? Feast::Easter : md >= 1024 && md <= 1031 ? Feast::Halloween
                         : md >= 1129 && md <= 1206 ? Feast::Nicholas : md >= 1207 && md <= 1225 ? Feast::Christmas
                         : md >= 1227 || md <= 101 ? Feast::NewYear : md >= 102 && md <= 106 ? Feast::Befana : md >= 207 && md <= 214 ? Feast::Valentine : md >= 320 && md <= 331 ? Feast::Spring
                         : md >= 1120 && md <= 1128 ? Feast::Harvest : Feast::None;
        CHECK(f.which == want);
        CHECK(want == Feast::None ? f.up == 0 : f.up >= 1 && f.up <= 7);
        if (want != Feast::None && f.which == was.which) CHECK(f.up == was.up + 1 || (f.up == 7 && was.up == 7));  // a thing a day
        if (f.which != was.which && want != Feast::None && !(y == 2027 && md == 101) && !(want == Feast::Spring && md > 320)) CHECK(f.up == 1);  // spring comes back after Easter
        CHECK(f.eve == (md == 213 || md == 1127 || md == 1031 || md == 1205 || md == 1224 || md == 1231 || md == 105));
        CHECK(f.today == (md == easter || md == 214 || md == 1128 || md == 1031 || md == 1206 || md == 1224 || md == 1225 || md == 1231 || md == 101 || md == 106));
        most[int(f.which)] = std::max(most[int(f.which)], f.up); seen[int(f.which)]++; was = f;
      }
  CHECK(most[int(Feast::Halloween)] == 7 && seen[int(Feast::Halloween)] == 16 && most[int(Feast::Easter)] == 7 && seen[int(Feast::Easter)] == 16);
  CHECK(feasting({2026, 4, 5, 12, 0}, true).today && feasting({2025, 4, 20, 12, 0}, true).today && feasting({2038, 4, 25, 12, 0}, true).today);
  CHECK(most[int(Feast::Nicholas)] == 7 && most[int(Feast::Christmas)] == 7 && seen[int(Feast::Befana)] == 10);
  CHECK(feasting({2027, 12, 25, 12, 0}, false).which == Feast::None);  // no date, no feast
}
static void decorating() {  // once a day he carries the box out; not at night, in a storm, or without a date
  Game g = island();
  Input in = at(12);
  in.dated = true;
  in.now = {2027, 12, 10, 12, 0};
  run(g, in, 1);
  CHECK(g.carry > 0);
  run(g, in, 20);
  CHECK(g.carry <= 0);
  run(g, in, 60);
  CHECK(g.carry <= 0);  // once a day
  in.now.d = 11;
  in.sky = Sky::Storm;
  run(g, in, 1);
  CHECK(g.carry <= 0);
  in.sky = Sky::Clear;
  run(g, in, 1);
  CHECK(g.carry > 0);
  Game night = island();
  Input late = at(23);
  late.dated = true;
  late.now = {2027, 12, 10, 23, 0};
  run(night, late, 5);
  CHECK(night.carry <= 0);
  in.now = {2027, 8, 10, 12, 0};
  Game summer = island();
  run(summer, in, 5);
  CHECK(summer.carry <= 0);
}

static Input on(int y, int mo, int d, int h, int mi = 0) { Input i = at(h); i.dated = true; i.now = {y, mo, d, h, mi}; return i; }
static Game again(const Game &g) {  // switched off and on
  uint8_t buf[SAVE_SIZE]; Game h; int64_t when = 0; pack(g, 0, buf); CHECK(unpack(buf, sizeof buf, h, when)); return h;
}
static void visiting_feasts() {  // F3..F6: a visitor on the eve, one present a feast, and he still sleeps
  for (auto [mo, d] : {std::pair{12, 5}, std::pair{12, 24}, std::pair{1, 5}}) {
    Game g = island();
    Input eve = on(2027, mo, d, 17);
    run(g, eve, 20);
    CHECK(visitor(g, eve) == Feast::None);  // not before 18:00
    eve = on(2027, mo, d, 18);
    run(g, eve, 1);
    CHECK(visitor(g, eve) != Feast::None && !g.gifts);
    const int shells = g.shop.shells;
    press(g, true, eve);
    CHECK(g.gifts && g.shop.shells == shells + 15);
    CHECK(visitor(g, eve) == Feast::None);  // said hello, and off they go
    Game h = again(g);
    const int had = h.shop.shells;
    run(h, on(2027, mo, d + 1, 8), 5);
    CHECK(h.shop.shells < had + 15 && h.gifts == g.gifts);  // once, and not again after a restart

    Game missed = island();
    run(missed, on(2027, mo, d, 12), 20);
    run(missed, on(2027, mo, d + 1, 5), 2);
    const int before = missed.shop.shells;
    CHECK(!missed.gifts);  // asleep: it waits for the morning
    run(missed, on(2027, mo, d + 1, 8), 20);
    CHECK(missed.gifts && missed.shop.shells >= before + 15);
    const int after = missed.shop.shells;
    run(missed, on(2027, mo, d + 1, 9), 5);
    CHECK(missed.shop.shells < after + 15);
  }
  Game g = island();  // a year on, there is a present again
  run(g, on(2027, 1, 6, 8), 20);
  const int shells = g.shop.shells;
  run(g, on(2028, 1, 6, 8), 20);
  CHECK(g.shop.shells >= shells + 15);
  for (auto [mo, d] : {std::pair{12, 5}, std::pair{12, 24}, std::pair{12, 31}, std::pair{1, 5}}) {  // F5
    Game n = island();
    run(n, on(2027, mo, d, 21, 30), 60);
    CHECK(n.asleep && visitor(n, on(2027, mo, d, 21, 30)) == Feast::None);
  }
  Diary diary; Tells tells; Game p = island();
  diary_watch(diary, tells, p, 1000);
  run(p, on(2027, 1, 6, 8), 20);
  CHECK(diary_watch(diary, tells, p, 2000));
  bool said = false;
  for (int i = 0; i < diary.count; i++) said |= diary.e[i].kind == uint8_t(Tale::Present);
  CHECK(said);
  Diary d2; Tells fresh; Game q = island();  // switched on that morning: the line is there all the same
  run(q, on(2027, 1, 6, 8), 20);
  CHECK(diary_watch(d2, fresh, q, 3000) && d2.count == 1 && d2.e[0].kind == uint8_t(Tale::Present));
}

static void other_seasons() {  // Valentine, spring, harvest and your birthday
  auto born = [](Input i, int mo, int d) { i.owner_mo = uint8_t(mo); i.owner_day = uint8_t(d); return i; };
  // your birthday: ready a week before, over the month's end and the year's, and it wins over any feast
  CHECK(feasting({2027, 4, 25, 12, 0}, true, 5, 3).which == Feast::None);
  Feasting f = feasting({2027, 4, 26, 12, 0}, true, 5, 3);
  CHECK(f.which == Feast::Birthday && f.up == 1 && !f.eve && !f.today);
  f = feasting({2027, 5, 2, 12, 0}, true, 5, 3); CHECK(f.up == 7 && f.eve && !f.today);
  f = feasting({2027, 5, 3, 12, 0}, true, 5, 3); CHECK(f.up == 7 && f.today && !f.eve);
  CHECK(feasting({2027, 5, 4, 12, 0}, true, 5, 3).which == Feast::None);
  f = feasting({2027, 12, 30, 12, 0}, true, 1, 2); CHECK(f.which == Feast::Birthday && f.up == 5);
  CHECK(feasting({2027, 12, 24, 12, 0}, true, 12, 28).which == Feast::Birthday);
  CHECK(feasting({2027, 3, 28, 12, 0}, true, 3, 30).which == Feast::Birthday);
  // a visitor on the eve, one present, asleep at half past nine
  for (auto [mo, d, bmo, bday] : {std::tuple{2, 13, 0, 0}, std::tuple{11, 27, 0, 0}, std::tuple{5, 2, 5, 3}}) {
    Game g = island();
    const Input eve = born(on(2027, mo, d, 18), bmo, bday);
    run(g, born(on(2027, mo, d, 17), bmo, bday), 20);
    CHECK(visitor(g, born(on(2027, mo, d, 17), bmo, bday)) == Feast::None);
    run(g, eve, 1);
    CHECK(visitor(g, eve) != Feast::None);
    const int shells = g.shop.shells;
    press(g, true, eve);
    CHECK(g.shop.shells == shells + 15 && visitor(g, eve) == Feast::None && visitor(again(g), eve) == Feast::None);
    CHECK(left_by(g, born(on(2027, mo, d + 1, 8), bmo, bday)) != Feast::None);
    for (int k = 0; k < EGGS; k++) CHECK(!egg_found(g, eve.now, k));  // a present is no egg

    Game missed = island();
    run(missed, born(on(2027, mo, d, 12), bmo, bday), 20);
    const int before = missed.shop.shells;
    run(missed, born(on(2027, mo, d + 1, 8), bmo, bday), 20);
    CHECK(missed.shop.shells >= before + 15);

    Game n = island();
    const Input late = born(on(2027, mo, d, 21, 30), bmo, bday);
    run(n, late, 60);
    CHECK(n.asleep && visitor(n, late) == Feast::None);
  }
  Game g = island();  // spring brings butterflies, no visitor
  run(g, on(2027, 3, 20, 18), 5);
  CHECK(visitor(g, on(2027, 3, 20, 18)) == Feast::None && owed(g, on(2027, 3, 21, 8)) == Feast::None);
}

static void ghosts_and_bunny() {  // F3, F4, F7: trick or treat at the door, the bunny on Easter morning
  Game g = island();
  run(g, on(2027, 10, 31, 17), 20);
  CHECK(visitor(g, on(2027, 10, 31, 17)) == Feast::None);
  Input eve = on(2027, 10, 31, 18);
  run(g, eve, 1);
  CHECK(visitor(g, eve) == Feast::Halloween);
  const int shells = g.shop.shells;
  press(g, true, eve);
  CHECK(g.shop.shells == shells + 15 && visitor(g, eve) == Feast::None && left_by(g, on(2027, 11, 1, 8)) == Feast::Halloween);
  CHECK(visitor(again(g), eve) == Feast::None);
  run(g, on(2027, 10, 31, 21, 30), 60);
  CHECK(g.asleep);

  Game missed = island();
  run(missed, on(2027, 10, 31, 12), 20);
  const int before = missed.shop.shells;
  run(missed, on(2027, 11, 1, 5), 2);
  CHECK(!missed.gifts);
  run(missed, on(2027, 11, 1, 8), 20);
  CHECK(missed.gifts && missed.shop.shells >= before + 15);

  Game b = island();  // the bunny comes in the morning, not the night before
  run(b, on(2027, 3, 27, 18), 20);
  CHECK(visitor(b, on(2027, 3, 27, 18)) == Feast::None && !b.gifts);
  const Input morning = on(2027, 3, 28, 8);
  run(b, morning, 20);
  CHECK(visitor(b, morning) == Feast::Easter);
  press(b, true, morning);
  CHECK(b.gifts >> int(Feast::Easter) & 1);
  CHECK(visitor(b, morning) == Feast::None && left_by(b, on(2027, 3, 28, 13)) == Feast::Easter);

  Game late = island();
  run(late, on(2027, 3, 28, 12), 20);
  CHECK(late.gifts >> int(Feast::Easter) & 1);  // missed at noon: present and pawprints
}

static void egg_hunt() {  // F7: five eggs on Easter Sunday, found by walking him
  Game g = island();
  Input in = on(2027, 3, 28, 14);
  run(g, in, 30);
  int found = 0;
  for (int k = 0; k < EGGS; k++) found += egg_found(g, in.now, k);
  CHECK(found <= 1);  // he does not hunt by himself (one may lie where he stands)
  const int shells = g.shop.shells;
  for (float tilt : {-.9f, .9f, -.9f}) { in.tilt = tilt; run(g, in, 14); }
  for (int k = 0; k < EGGS; k++) CHECK(egg_found(g, in.now, k));
  CHECK(g.shop.shells >= shells + 10);
  const Game h = again(g);
  for (int k = 0; k < EGGS; k++) CHECK(egg_found(h, in.now, k));  // not again after a restart
  CHECK(!egg_found(h, {2028, 4, 16, 14, 0}, 0));                 // next year they are hidden again
  Game other = island();
  Input may = on(2027, 5, 2, 14);
  for (float tilt : {-.9f, .9f}) { may.tilt = tilt; run(other, may, 14); }
  CHECK(!egg_found(other, may.now, 0));
}

static void eggs() {
  Game g; press(g, false); press(g, false); CHECK(g.species == 2); for (int k = 0; k < SPECIES - 2; k++) press(g, false); CHECK(g.species == 0);
  press(g, false); press(g, true); CHECK(g.screen == Screen::Hatch); run(g, {}, 5);
  CHECK(g.screen == Screen::Island && g.species == 1);
  g.rng = 777; Input i; i.a = i.b = true; run(g, i, 3.2f); CHECK(g.screen == Screen::Island && g.l.ship);  // never lost by two buttons
  run(g, i, 5); CHECK(g.l.ship); run(g, {}, .1f); run(g, i, 3.2f); CHECK(!g.l.ship && g.screen == Screen::Island);
}
static void sleep() {  // S2.1
  Game g = island(); Input i = at(23); run(g, i, 60); CHECK(g.asleep); float x = g.x;
  i.tilt = 1; run(g, i, 20); CHECK(g.x == x);
  g = island(); i = {}; i.tilt = 1; x = g.x; run(g, i, 1); CHECK(g.x > x + 10); run(g, i, 60); CHECK(g.x < WORLD - 40);
}
static void walks() {  // S2.2
  Game a = island(), b = a; a.rng = 1; b.rng = 99; bool differ = false;
  for (int k = 0; k < 1200; k++) { update(a, {}, .05f); update(b, {}, .05f); differ |= a.x != b.x; }
  CHECK(differ);
}
static void drives() {  // S2.3
  Game g = island(); CHECK(want(g) == Want::None);
  g.hunger = 61; CHECK(want(g) == Want::Food); g.fun = 70; CHECK(want(g) == Want::Play);
  g.love = 80; CHECK(want(g) == Want::Love); g.energy = 90; CHECK(want(g) == Want::Rest);
  run(g, {}, 40); CHECK(g.nap && g.asleep); float e = g.energy; run(g, {}, 60); CHECK(g.energy < e);
  g = island(); g.hunger = 70; run(g, {}, 30); CHECK(std::fabs(g.x - 130) < 50 || std::fabs(g.x - 455) < 50);
  g = island(); g.love = 80; run(g, {}, 5); float x = g.x; run(g, {}, 20); CHECK(g.x == x && g.front);
  g = island(); auto calm = pic(g); for (float *d : {&g.hunger, &g.energy, &g.fun, &g.love}) { *d = 80; CHECK(pic(g) != calm); *d = 30; }
  // a day left alone stays in range and it has slept
  g = island(); elapse(g, 24 * 3600, 8); CHECK(g.energy < 60 && g.hunger <= 100 && g.fun <= 100 && g.love <= 100);
}
static void food() {  // S2.4
  Game g = island(); g.hunger = 60; use(g, Tool::Apple); CHECK(apple_count(g) == 1); run(g, {}, 30);
  CHECK(apple_count(g) == 0 && g.hunger < 40);
  g.hunger = 10; g.apples[0] = {g.x, 108, true}; run(g, {}, 10); CHECK(apple_count(g) == 1);  // not hungry, not thrown: he leaves it
  g = island(); Input i; i.shake = true; run(g, i, 1); CHECK(apple_count(g) == 0);  // S7.6
}
static void go(Game &g, Go what, Input i = {});
static void fetching() {  // S4.12: you throw it, he goes
  Game g = island(); const float x0 = g.x; use(g, Tool::Apple); CHECK(apple_count(g) == 1); run(g, {}, 1); CHECK(std::fabs(g.apples[0].x - x0) > 60);
  run(g, {}, 2); CHECK(apple_count(g) == 0 && g.fed == 1 && std::fabs(g.x - x0) > 50);  // he runs
  for (float x : {60.f, 660.f}) { g = island(); g.x = g.goal = x; g.dir = x < 300 ? -1 : 1; use(g, Tool::Apple); run(g, {}, 3); CHECK(g.fed == 1 && std::fabs(g.x - x) > 50); }  // towards the room
  for (Tool t : {Tool::Apple, Tool::Ball}) for (int k = 0; k < 9; k++) {  // whatever he was at
    g = island(); g.hunger = 5; Input i;
    if (k == 0) i.tilt = .5f;
    if (k == 1) g.dance = 5;
    if (k == 2) { g.hobby = Hobby::Paint; g.hobby_t = 20; }
    if (k == 3) { g.aside = Aside::Wave; g.aside_t = 5; }
    if (k == 4) g.greet = 2;
    if (k == 5) g.hug = 3;
    if (k == 6) { g.party = 12; g.feast = true; }
    if (k == 7) { g.inside = true; g.x = g.goal = SOFA; g.doing = 12; }
    if (k == 8) { g.inside = true; g.x = g.goal = BED; g.nap = g.asleep = true; g.energy = 90; }
    use(g, t, i); run(g, i, 5); CHECK(t == Tool::Apple ? g.fed == 1 : g.fetched == 1);
    if (k == 6) CHECK(g.party > 0);  // the feast goes on
  }
  g = island(); g.inside = true; g.x = g.goal = BED; run(g, at(23), 2); CHECK(g.asleep); use(g, Tool::Apple, at(23)); run(g, at(23), 9); CHECK(g.asleep && g.fed == 0 && apple_count(g) == 1);  // let him sleep
}
static void stuffed() {  // S4.12: too much
  Game g = island(); g.hunger = 5; auto feed = [&] { use(g, Tool::Apple); run(g, {}, 4.5f); };
  feed(); CHECK(g.fed == 1 && g.stuffed == 0); feed(); CHECK(g.fed == 2 && g.stuffed > 0 && g.front);
  g.tools = 0; g.talk = 0; Game thin = g; thin.stuffed = 0; CHECK(pic(g) != pic(thin));
  const float x = g.x; use(g, Tool::Apple); CHECK(g.refuse > 0 && apple_count(g) == 0); run(g, {}, 4); CHECK(g.x == x && g.fed == 2);
  g.apples[0] = {g.x, 108, true, false, false}; g.apples[1] = {g.x + 20, 108, true, false, false}; run(g, {}, 4); CHECK(g.fed == 2 && apple_count(g) == 2);  // he leaves them
  go(g, Go::Dance); CHECK(g.dance == 0 && g.refuse > 0);
  Game b = g; b.refuse = 0; use(b, Tool::Ball); run(b, {}, 3); CHECK(b.ball.on); run(b, {}, 12); CHECK(b.fetched == 1);  // slow, but he goes
  run(g, {}, STUFFED); CHECK(g.stuffed == 0 && g.fed == 2); go(g, Go::Dance); CHECK(g.dance > 0);
  g = island(); g.hunger = 90; feed(); feed(); CHECK(g.stuffed == 0 && g.hunger < 40);  // hungry is another matter
  g.stuffed = 20; elapse(g, 3600, 12); CHECK(g.stuffed == 0);
}
static void emotes() {  // S4.13
  Game g = island(); emote(g, Emote::Love, "hi\n\x01 there, my very best friend"); CHECK(!strcmp(g.says, "hi there, my ver") && g.emote_t > 0);
  emote(g, Emote(200), nullptr); CHECK(g.emote == Emote::None && g.emote_t == 0 && !g.says[0]);
  for (int e = 1; e < int(Emote::Count); e++) for (float z : {0.f, 1.f}) for (float x : {60.f, 300.f, 660.f}) { g = island(); g.x = x; g.zoom = z; g.tools = 0; auto was = pic(g); emote(g, Emote(e), "WWWWWWWWWWWWWWWW"); CHECK(pic(g) != was); emote(g, Emote(e), ""); CHECK(pic(g) != was); }
  bool cool = false; std::string last; g = island();
  for (int k = 0; k < 40; k++) {  // never the same twice running
    use(g, Tool::Hand); CHECK(g.emote_t > 0); const std::string now = std::to_string(int(g.emote)) + g.says; CHECK(now != last); last = now;
    if (g.emote == Emote::Shades && !cool) { cool = true; const float x = g.x; g.goal = x + 90; run(g, {}, 3); CHECK(g.x == x && g.front); }  // he stands and looks at you
    run(g, {}, 1);
  }
  CHECK(cool);
  for (int k = 0; k < 40; k++) { g = island(); g.t = k * .37f; g.hobby = Hobby::Guitar; g.hobby_t = 20; use(g, Tool::Hand); CHECK(g.emote != Emote::Shades); }  // not with his hands full
  g = island(); Game h = g; use(g, Tool::Hand); CHECK(g.rng == h.rng);  // his dice stay as they were
  g = island(); use(g, Tool::Ball); CHECK(g.emote_t > 0); run(g, {}, 6); CHECK(g.fetched == 1);
  g = island(); g.inside = true; g.x = g.goal = BED; run(g, at(23), 2); use(g, Tool::Hand, at(23)); CHECK(g.asleep && g.emote_t == 0);  // asleep he says nothing
  g = island(); elapse(g, 60, 12); welcome(g, 7200, 12); CHECK(g.emote_t > 0);
}
static void petting() {  // S2.5
  Game g = island(); g.love = 80; use(g, Tool::Hand); CHECK(g.love < 60 && g.heart > 0);
  g = island(); run(g, at(23), 60); g.love = 80; use(g, Tool::Hand, at(23));
  CHECK(g.love > 79 && g.heart == 0 && g.smile > 0);
}
static void moods() {  // he needs his human
  Game g = island(); CHECK(g.lonely == 0 && g.bond == 60 && feeling(g) == Feeling::Fine);
  // left alone he gets lonely and can not mend it himself; too long and he loves you less
  elapse(g, 24 * 3600, 12); const float day = g.lonely; CHECK(day > 15); elapse(g, 48 * 3600, 12); CHECK(g.lonely > day && g.lonely > 60);
  for (int i = 0; i < 4; i++) elapse(g, 48 * 3600, 12);
  CHECK(g.lonely == 100 && g.bond < 30);
  // petting mends it, both ways
  g = island(); g.lonely = 80; g.bond = 20; CHECK(feeling(g) == Feeling::Sad); use(g, Tool::Hand); CHECK(g.lonely < 60 && g.bond > 20);
  g = island(); g.lonely = 80; CHECK(feeling(g) == Feeling::Lonely); auto sad = pic(g); Game fine = g; fine.lonely = 0; CHECK(sad != pic(fine));
  bool told = false; for (int k = 0; k < 300; k++) { g.sound = Sound::None; run(g, {}, .1f); told |= g.emote == Emote::Tear; } CHECK(told);  // and he says so
  g = island(); g.lonely = 50; use(g, Tool::Ball); CHECK(g.lonely < 50);
  // one shake or two and he does not mind; keep at it and he is cross: no games until a pat
  g = island(); Input shake; shake.shake = true;
  for (int k = 0; k < 3; k++) { run(g, shake, .1f); run(g, {}, 4); CHECK(feeling(g) != Feeling::Angry); }
  run(g, shake, .1f); CHECK(feeling(g) == Feeling::Angry && g.bond < 60);
  // in a pocket it shakes on and on: he sleeps and holds nothing against you
  { Pocket p; bool in = false;
    for (int k = 0; k < 40; k++) in |= pocketed(p, k % 2 ? 2.2f : 0, 0, 1, .05f);
    CHECK(!in);  // two seconds: you shaking him
    for (int k = 0; k < 120; k++) in |= pocketed(p, k % 2 ? 2.2f : 0, 0, 1, .05f);
    CHECK(in);
    for (int k = 0; k < 40; k++) in = pocketed(p, 0, 0, 1, .05f);
    CHECK(!in);
    Pocket w; in = false;
    for (int k = 0; k < 400; k++) in |= pocketed(w, k % 2 ? .4f : 0, 0, 1, .05f);
    CHECK(!in);  // walking, no hard knocks
  }
  { Game g = island();
  for (int k = 0; k < 4; k++) { run(g, shake, .1f); run(g, {}, 4); }
  CHECK(feeling(g) == Feeling::Angry);
  Input bag = shake; bag.pocket = true;
  run(g, bag, .1f); CHECK(feeling(g) != Feeling::Angry && g.temper == 0 && g.bond == 60 && g.emote_t == 0);
  }
  run(g, {}, 4); use(g, Tool::Ball); CHECK(!g.ball.on && g.refuse > 0); run(g, {}, 3); use(g, Tool::Hand); CHECK(feeling(g) != Feeling::Angry);
  g = island(); g.temper = 70; run(g, {}, 20 * 60); CHECK(feeling(g) != Feeling::Angry);  // or time
  // tired: a pat tucks him in
  g = island(); g.energy = 70; CHECK(feeling(g) == Feeling::Tired); use(g, Tool::Hand); CHECK(g.nap);
  g = island(); g.hunger = 70; CHECK(feeling(g) == Feeling::Hungry); g.hunger = 30; g.fun = 70; CHECK(feeling(g) == Feeling::Bored);
  // unloved, he does not run to greet you
  g = island(); g.bond = 10; welcome(g, 900, 12); CHECK(g.greet == 0);
  // kept over a restart; older saves start content
  g = island(); g.lonely = 42; g.bond = 17; uint8_t b[SAVE_SIZE]; pack(g, 3, b); Game q; int64_t w;
  CHECK(b[0] == 17 && unpack(b, sizeof b, q, w) && q.lonely == 42 && q.bond == 17);
  b[0] = 14; q = Game{}; CHECK(unpack(b, sizeof b, q, w) && q.lonely == 0 && q.bond == 60);
}
static void switches() {  // bad moods and menu names can be turned off; both on unless told
  CHECK(Game{}.moods && Game{}.names);
  Game g = island(); g.moods = false; g.lonely = 80; g.bond = 10; CHECK(feeling(g) == Feeling::Fine);
  Game fine = g; fine.lonely = 0; fine.bond = 60; CHECK(pic(g) == pic(fine));
  g = island(); g.moods = false; Input shake; shake.shake = true; run(g, shake, .1f); CHECK(g.temper == 0 && g.bond == 60);
  run(g, {}, 4); g.temper = 90; use(g, Tool::Ball); CHECK(g.ball.on);
  g = island(); g.moods = false; g.bond = 10; welcome(g, 900, 12); CHECK(g.greet > 0);
  g = island(); g.moods = false; elapse(g, 48 * 3600, 12); CHECK(g.lonely == 0 && g.bond == 60);
  g = island(); g.moods = false; g.hunger = 70; CHECK(feeling(g) == Feeling::Hungry);  // wants stay
  g = island(); press(g, false); auto named = pic(g); g.names = false;
  CHECK(!std::equal(named.end() - W * 24, named.end(), pic(g).end() - W * 24));
  // settings: on by default, an older blob keeps its Wi-Fi and gets both on
  Settings s; CHECK(s.version == 3 && s.moods == 1 && s.names == 1 && valid(s));
  Settings old; old.version = 2; strcpy(old.ssid, "home"); old.weather = 0;
  Settings got; CHECK(load_settings(&old, offsetof(Settings, moods), got) && got.moods && got.names && !got.weather && !strcmp(got.ssid, "home"));
  s.moods = s.names = 0; CHECK(load_settings(&s, sizeof s, got) && !got.moods && !got.names);
  got = {}; CHECK(!load_settings(&s, 12, got) && got.moods);
  s.version = 9; CHECK(!load_settings(&s, sizeof s, got));
  Form f; CHECK(parse_form("moods=1", 7, f) && f.s.moods && !f.s.names);
  HubMsg m; const char *j = "{\"type\":\"set\",\"moods\":0,\"names\":0}"; CHECK(read_hub(j, strlen(j), m) && m.moods == 0 && m.names == 0);
  s = {}; CHECK(apply_set(m, s) && !s.moods && !s.names && !apply_set(m, s));
  const Stick k{83, "1.1.0", &s, -1}; char out[800]; g = island(); s = {}; CHECK(pet_json(g, k, out, sizeof out) > 0 && strstr(out, "\"moods\":1,\"names\":1"));
}
static void menu_names() {  // the bottom of the screen says what is picked
  Game g = island(); CHECK(!menu_name(g));
  press(g, false); CHECK(std::string(menu_name(g)) == "Food");
  auto named = pic(g); Game other = g; other.tool = Tool::Ball; CHECK(std::string(menu_name(other)) == "Play");
  CHECK(!std::equal(named.end() - W * 24, named.end(), pic(other).end() - W * 24));  // written at the bottom
  press(g, true); CHECK(std::string(menu_name(g)) == "Apple");
  g.back = true; CHECK(std::string(menu_name(g)) == "Back");
  g = island(); g.going = true; g.tools = 3; g.pick = Go::Door; CHECK(says_name(g, "Home")); g.sub = true; CHECK(std::string(menu_name(g)) == "House");
  g.pick = Go::Space; CHECK(std::string(menu_name(g)) == "Rocket");
  for (int w = 1; w < int(Go::Count); w++) { g.pick = Go(w); CHECK(std::strlen(menu_name(g)) > 0 && std::strlen(menu_name(g)) <= 18); }
  g.pick = Go::Guitar; g.trip = 100; CHECK(std::string(menu_name(g)) == "House");  // away, home is all there is
}
static void tools() {  // S2.6
  Game g = island(); CHECK(g.tools == 0);
  press(g, false); CHECK(g.tools > 0 && apple_count(g) == 0 && g.tool == Tool::Apple);  // B: first press only shows
  press(g, false); CHECK(g.tool == Tool::Hand); press(g, false); CHECK(g.tool == Tool::Ball);
  press(g, false); CHECK(g.tool == Tool::Apple && !g.sub); auto open = pic(g); run(g, {}, 3.2f); CHECK(g.tools == 0);
  press(g, false); CHECK(g.tools > 0 && g.tool == Tool::Apple);
  for (float x : {60.f, 360.f, 660.f}) for (int d : {-1, 1}) {
    g = island(); g.fun = 80; g.x = g.goal = x; g.dir = d; use(g, Tool::Ball); CHECK(g.ball.on);
    bool held = false; int k = 0; for (; k < 400 && g.ball.on; k++) { update(g, {}, .05f); held |= g.ball.held; }
    CHECK(held && k < 400 && g.fun < 55 && g.x == x);  // back where you threw it from
  }
}
static void greeting() {  // S2.7, S2.12
  Game g = island(); welcome(g, 300, 12); CHECK(g.greet == 0);
  welcome(g, 600, 12); CHECK(g.greet > 0); auto hi = pic(g); run(g, {}, 4); CHECK(g.greet == 0);
  g = island(); welcome(g, 900, 23); CHECK(g.greet == 0 && g.smile > 0);
  g = island(); welcome(g, 48 * 3600, 12); CHECK(g.grass == 1 && g.greet == 0);
  float x = g.x; run(g, {}, 9.5f); CHECK(g.sulk > 0 && g.x == x); run(g, {}, 1); CHECK(g.sulk == 0 && g.hug > 0);
  run(g, {}, 4); CHECK(g.hug == 0); run(g, {}, 90); CHECK(g.grass == 0);
  Game a = island(), b = a; elapse(a, 48 * 3600, 12); elapse(b, 48.f * 3600 * 30, 12);
  CHECK(a.hunger == b.hunger && a.fun == b.fun && a.love == b.love && a.energy == b.energy);
  float h = a.hunger; elapse(a, -500, 12); CHECK(a.hunger == h);
}
static void saving() {  // S2.8
  // A real version 1 save as the first firmware wrote it: Ember, hunger 42.5, 2026-12-29 12:00
  const uint8_t v1[16] = {1, 1, 0xAA, 0x55, 0, 0, 0x2A, 0x42, 0xC0, 0xA0, 0x33, 0x6B, 0, 0, 0, 0};
  Game g; int64_t when = 0; CHECK(unpack(v1, 16, g, when));
  CHECK(g.screen == Screen::Island && g.species == 1 && g.hunger == 42.5f && when == 0x6B33A0C0);
  g.hunger = 11; g.energy = 22; g.fun = 33; g.love = 44; g.x = 200; g.grass = .5f;
  uint8_t buf[SAVE_SIZE]; pack(g, 5000000000LL, buf);
  Game r; CHECK(unpack(buf, SAVE_SIZE, r, when) && when == 5000000000LL);
  CHECK(r.species == 1 && r.hunger == 11 && r.energy == 22 && r.fun == 33 && r.love == 44 && r.x == 200 && r.grass == .5f);
  // version 2, as the second firmware wrote it: nothing lost
  { uint8_t v2[40] = {2, 1, 0, 0}; float f[5] = {11, 22, 33, 44, 200}; memcpy(v2 + 4, f, 20); int64_t w = 7000; memcpy(v2 + 32, &w, 8);
    Game o; CHECK(unpack(v2, 40, o, when) && when == 7000 && o.species == 1 && o.hunger == 11 && o.love == 44 && o.x == 200 && !o.inside && o.kept == 1); }
  { Game o = g, q; o.life = 700000; o.fed = 12; o.petted = 65535; o.fetched = 3; o.kept = 0x55; o.seen = 2; o.inside = true; o.x = SOFA;
    uint8_t b[SAVE_SIZE]; pack(o, 9, b); CHECK(unpack(b, SAVE_SIZE, q, when) && q.life == 700000 && q.fed == 12 && q.petted == 65535 && q.fetched == 3 && q.kept == 0x55 && q.seen == 2 && q.inside && q.x == SOFA); }
  // broken saves: refused, or brought back in range, never a crash
  Game z; CHECK(!unpack(buf, SAVE_SIZE - 1, z, when) && !unpack(buf, 0, z, when) && !unpack(v1, 15, z, when));
  buf[1] = 9; CHECK(!unpack(buf, SAVE_SIZE, z, when)); buf[1] = 1; buf[0] = 18; CHECK(!unpack(buf, SAVE_SIZE, z, when));
  CHECK(z.screen == Screen::Eggs); buf[0] = 14;
  float nan = NAN, big = 1e30f; memcpy(buf + 4, &nan, 4); memcpy(buf + 20, &big, 4);
  CHECK(unpack(buf, SAVE_SIZE, z, when) && z.hunger >= 0 && z.hunger <= 100 && z.x <= WORLD); pic(z);
  // every action asks for a save
  g = island(); g.touched = false; run(g, {}, 1); CHECK(!g.touched);
  g.hunger = 60; use(g, Tool::Apple); CHECK(g.touched); g.touched = false; run(g, {}, 20); CHECK(g.touched);
  g.touched = false; use(g, Tool::Hand); CHECK(g.touched); g.fun = 90; use(g, Tool::Ball); g.touched = false;
  run(g, {}, 20); CHECK(g.touched);
}
static void sensing() {  // S2.9, S2.10
  Rest r; for (int k = 0; k < 20; k++) CHECK(!picked_up(r, .01f * (k % 2), 0, 1));
  CHECK(picked_up(r, .3f, .2f, .9f));
  Rest walk; for (int k = 0; k < 200; k++) CHECK(!picked_up(walk, .4f * (k % 2), .3f * (k % 3), 1));  // in a pocket
  Rest slow; for (int k = 0; k < 400; k++) CHECK(!picked_up(slow, .0005f * k, 0, 1));                 // drift
  CHECK(battery_percent(4200) == 100 && battery_percent(3000) == 0);
  for (int mv = 3000; mv < 4200; mv += 10) CHECK(battery_percent(mv) <= battery_percent(mv + 10));
  // the ground leans: left side up goes right, a stand is level after 20 s, a hand moves it again
  Lean l; bool m = false; CHECK(lean(l, .04f, .05f, m) == 0 && !m); CHECK(lean(l, .4f, .05f, m) > .4f && m); CHECK(lean(l, .4f, .05f, m) > .4f && !m);
  CHECK(lean(l, -.7f, .05f, m) == -1 && m); for (int k = 0; k < 410; k++) lean(l, -.7f, .05f, m); CHECK(lean(l, -.7f, .05f, m) == 0 && !m); CHECK(lean(l, .7f, .05f, m) == 1 && m);
  // a walk of 200 steps at three paces, a knock, a table, a shaky hand
  auto walked = [](float hz, float amp, float s) { Steps w; int n = 0; for (int k = 0; k < s * 20; k++) n += steps(w, .1f, .2f, .97f + amp * std::sin(6.2832f * hz * k * .05f), .05f); return n; };
  for (float hz : {1.4f, 1.8f, 2.3f}) { const int n = walked(hz, .3f, 200 / hz); CHECK(n >= 190 && n <= 204); }
  CHECK(walked(1.8f, .02f, 100) == 0); CHECK(walked(8, .3f, 60) < 60); CHECK(walked(.4f, .3f, 60) == 0);
  Steps kn; int hit = 0; for (int k = 0; k < 400; k++) hit += steps(kn, 0, 0, k % 60 ? 1 : 2, .05f); CHECK(hit == 0);
  CHECK(audible(0) && audible(9.9f) && !audible(10.1f));
  Game s = island(); Input tl; tl.tilt = .4f; const float x0 = s.x; run(s, tl, 1); const float far = s.x - x0; CHECK(far > 12);  // gentle tilt, real slide
  s.eat = 0; s.refuse = 2; s.x = s.goal = 200; run(s, tl, 1); CHECK(s.x > 212); run(s, {}, 1); const float rest = s.x; CHECK(s.slide == 0); (void)rest;
  Game sea = island(); sea.l.cities = 0; sea.trip = 600; Game foot = sea; Input st; st.steps = 1; update(sea, {}, .05f); update(foot, st, .05f); CHECK(std::fabs(sea.trip - foot.trip - 2) < .01f);
  Game g = island(); Input low; low.battery = 14; Input ok; ok.battery = 15; bool y = false;
  for (int k = 0; k < 300; k++) { update(g, low, .05f); y |= yawning(g, low); CHECK(!yawning(g, ok)); }
  CHECK(y && pic(g, low) != pic(g, ok));
}
static Clock ck(int y, int mo, int d, int h, int mi) { return {y, mo, d, h, mi}; }
static void clocks() {  // S2.11: the chip keeps winter time, the screen shows local time
  auto shows = [](Clock winter, Clock local) { Clock c = local_time(seconds(winter)); return c == local; };
  CHECK(shows(ck(2026, 12, 29, 14, 5), ck(2026, 12, 29, 14, 5)));
  CHECK(shows(ck(2027, 3, 28, 1, 59), ck(2027, 3, 28, 1, 59))); CHECK(shows(ck(2027, 3, 28, 2, 0), ck(2027, 3, 28, 3, 0)));
  CHECK(shows(ck(2027, 10, 31, 1, 59), ck(2027, 10, 31, 2, 59))); CHECK(shows(ck(2027, 10, 31, 2, 0), ck(2027, 10, 31, 2, 0)));
  CHECK(shows(ck(2027, 7, 31, 23, 30), ck(2027, 8, 1, 0, 30)));
  CHECK(seconds(ck(1970, 1, 2, 0, 0)) == 86400 && seconds(ck(2026, 12, 29, 0, 0)) == 1798502400);
  for (int m = 1; m <= 12; m++) { Clock c = ck(2027, m, 15, 9, 30); CHECK(local_time(from_local(c)) == c); }
  // on the stick: hold B 3 s, B changes, A goes on
  Game g = island(); Input i; i.now = ck(2026, 12, 31, 23, 59); i.b = true; run(g, i, 3.2f); CHECK(g.screen == Screen::Clock);
  CHECK(g.clock == i.now); run(g, i, 2); CHECK(g.clock == i.now); i.b = false; run(g, i, .1f);
  press(g, false, i); CHECK(g.clock.h == 0 && g.clock.d == 31); press(g, true, i); press(g, false, i); CHECK(g.clock.mi == 0);
  press(g, true, i); press(g, false, i); CHECK(g.clock.d == 1); for (int k = 0; k < 30; k++) press(g, false, i);
  CHECK(g.clock.d == 31); press(g, true, i); press(g, false, i); press(g, false, i); CHECK(g.clock.mo == 2 && g.clock.d == 28);
  press(g, true, i); press(g, false, i); CHECK(g.clock.y == 2027 && !g.clock_set); pic(g, i);
  i.b = true; run(g, i, 2); i.b = false; CHECK(g.clock.y > 2032); press(g, true, i);
  CHECK(g.clock_set && g.screen == Screen::Island);
}
static bool form(const char *s, Form &f) { return parse_form(s, strlen(s), f); }
static void supply() {
  Supply s; CHECK(plugged(s, true, 3700)); CHECK(plugged(s, true, 4150)); CHECK(plugged(s, true, 4060)); CHECK(!plugged(s, true, 3990));
  CHECK(!plugged(s, false, 4150)); CHECK(plugged(s, true, 3900)); CHECK(plugged(s, true, 0) == false);
}
static void form_brain() {
  const char *T = "0123456789abcdef0123456789abcdef";
  Form f; CHECK(form("brain=192.168.1.5%3A8080&code=abcd+efgh", f));
  CHECK(!strcmp(f.brain.host, "192.168.1.5") && f.brain.port == 8080 && !strcmp(f.code, "ABCD-EFGH") && !f.brain.token[0]);
  char u[80]; CHECK(brain_url(f.brain, u, sizeof u) && !strcmp(u, "192.168.1.5:8080"));
  strcpy(f.brain.token, T);
  CHECK(form("bright=1", f) && f.brain.host[0] && !strcmp(f.brain.token, T) && !f.code[0]);        // not sent: as it was
  CHECK(form("brain=http%3A%2F%2F192.168.1.5%3A8080%2F&code=", f) && !strcmp(f.brain.token, T));    // the same one
  Form g = f; CHECK(form("brain=192.168.1.5%3A8081&code=", g) && !g.brain.token[0]);               // another: the token stays home
  g = f; CHECK(form("brain=https%3A%2F%2F192.168.1.5%3A8080&code=", g) && !g.brain.token[0]);
  g = f; CHECK(form("code=WXYZ-2345", g) && !g.brain.token[0] && !strcmp(g.code, "WXYZ-2345"));    // paired again
  g = f; CHECK(form("brain=&code=", g) && !g.brain.host[0] && !g.brain.token[0]);                  // forgotten
  for (const char *bad : {"brain=a%20b", "brain=x&code=ABC", "brain=&code=ABCD-EFGH", "brain=x%3A99999", "code=ABCD%0AEFG"}) {
    g = f; CHECK(!form(bad, g)); CHECK(!memcmp(&g, &f, sizeof f));
  }
  Brain b; CHECK(brain_url(b, u, sizeof u) && !u[0]);
  for (const char *a : {"brain.lan", "https://brain.lan", "https://brain.lan:80", "brain.lan:443"}) {
    CHECK(parse_brain(a, b) && brain_url(b, u, sizeof u) && !strcmp(u, a));
  }
  CHECK(!brain_url(b, u, 5));
}
static void forms() {  // the setup page posts this; anyone near the stick could too
  Form f; CHECK(form("ssid=My+Net%26co&pass=p%40ss%2Bword&place=Krak%C3%B3w&sound=1&bright=3&sleep=120&utc=1798502400&off=3600", f));
  CHECK(!strcmp(f.s.ssid, "My Net&co") && !strcmp(f.s.pass, "p@ss+word") && !strcmp(f.s.place, "Krak\xC3\xB3w"));
  CHECK(f.s.sound && f.s.bright == 3 && f.s.sleep == 120 && f.utc == 1798502400 && f.offset == 3600);
  CHECK(form("ssid=My+Net%26co&pass=&bright=1&sleep=30", f));                // empty = as before
  CHECK(!strcmp(f.s.pass, "p@ss+word") && !f.s.sound && f.s.bright == 1 && f.utc == 0);
  CHECK(form("ssid=Other&pass=&bright=1&sleep=30", f) && !f.s.pass[0]);      // another network: an open one
  Form old = f; const std::string x(200, 'x');
  for (std::string bad : {"ssid=" + x, "pass=" + x, "place=" + x, std::string("ssid=a%00b"), std::string("ssid=a%0Ab"), std::string("ssid=a%4"),
                          std::string("ssid=a%zz"), std::string("bright=9"), std::string("bright=0"), std::string("sleep=1"), std::string("sleep=99999999999999999999"),
                          std::string("pass=short"), std::string("utc=-5"), std::string("utc=1x"), std::string("off=999999")}) {
    CHECK(!form(bad.c_str(), f)); CHECK(!memcmp(&f, &old, sizeof f));        // refused whole
  }
  for (const char *odd : {"", "&", "=", "&&==", "ssid", "%", "what=1"}) form(odd, f);
  char b[8]; CHECK(!json_text("abcdefgh", b, sizeof b)); char c[64]; CHECK(json_text("a\"b\\c\n", c, sizeof c) && !strcmp(c, "\"a\\\"b\\\\c\\u000a\""));
  char u[32]; CHECK(url_text("S\xC3\xA3o P&1", u, sizeof u) && !strcmp(u, "S%C3%A3o%20P%261")); CHECK(!url_text("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", u, sizeof u));
  Settings s; CHECK(valid(s)); memset(s.ssid, 'x', 33); CHECK(!valid(s)); s = {}; s.version = 9; CHECK(!valid(s)); s = {}; s.bright = 0; CHECK(!valid(s));
}
static void weather() {
  const char *w = R"({"utc_offset_seconds":-18000,"current_units":{"time":"iso8601","weather_code":"wmo code"},"current":{"time":"2026-12-29T21:15","interval":900,"weather_code":61},"daily_units":{"sunrise":"iso8601","sunset":"iso8601"},"daily":{"time":["2026-12-29"],"sunrise":["2026-12-29T08:17"],"sunset":["2026-12-29T15:59"]}})";
  Report r; CHECK(parse_weather(w, r)); CHECK(r.sky == Sky::Rain && r.rise == 8 * 60 + 17 && r.set == 15 * 60 + 59 && r.offset == -18000);
  const std::string full = w; for (size_t n = 0; n + 60 < full.size(); n++) parse_weather(full.substr(0, n).c_str(), r);  // cut off: no crash
  auto sun = [&](const char *a, const char *b) { return parse_weather((std::string(R"("utc_offset_seconds":0,"current":{"weather_code":0},"daily":{"sunrise":[")") + a + R"("],"sunset":[")" + b + "\"]}").c_str(), r); };
  CHECK(sun("2026-12-29T00:00", "2026-12-29T00:00")); CHECK(r.rise > 24 * 60 && r.set > 24 * 60);  // polar night
  CHECK(sun("2026-12-29T00:00", "2026-12-30T00:00")); CHECK(r.rise <= -30 && r.set > 24 * 60);     // polar day
  CHECK(!sun("2026-12-29T99:00", "2026-12-29T10:00") && !sun("x", "y"));
  CHECK(!parse_weather("", r) && !parse_weather(R"({"error":true,"reason":"weather_code"})", r));
  CHECK(sky_of(0) == Sky::Clear && sky_of(2) == Sky::Clouds && sky_of(3) == Sky::Overcast && sky_of(48) == Sky::Fog && sky_of(55) == Sky::Rain);
  CHECK(sky_of(75) == Sky::Snow && sky_of(81) == Sky::Rain && sky_of(86) == Sky::Snow && sky_of(99) == Sky::Storm);
  Settings s; const char *p = R"({"results":[{"id":1,"name":"Berl\"in","latitude":52.52437,"longitude":-13.41053,"country":"Germany"}]})";
  CHECK(parse_place(p, s) && std::fabs(s.lat - 52.52f) < .001f && std::fabs(s.lon + 13.41f) < .001f && s.located && !strcmp(s.found, "Berl\\\"in"));
  Settings k = s; CHECK(!parse_place(R"({"generationtime_ms":0.08})", s) && !parse_place(R"({"results":[{"name":"X","latitude":999,"longitude":1}]})", s));
  { const char *cut = R"({"results":[{"id":1,"name":"Lyon","latitude":45.74846,"longitude":4.84671,"postcodes":["69001","69)"; Settings c; CHECK(parse_place(cut, c) && c.located && !strcmp(c.found, "Lyon")); }
  { Form c; strcpy(c.s.place, "Lyon"); c.s.located = 1; c.s.rise = 300; c.s.set = 1300; CHECK(parse_form("place=", 6, c) && !c.s.located && c.s.rise == 420 && c.s.set == 1140); }  // no town: the plain sun again
  CHECK(!memcmp(&k, &s, sizeof s));
  // the clock of any place, from the one the chip keeps
  const int64_t utc = seconds({2026, 12, 29, 20, 0});
  CHECK(zone_shift(utc, 3600) == 0 && zone_shift(utc, -18000) == -6 * 3600); CHECK(zone_shift(seconds({2027, 7, 1, 12, 0}), 7200) == 0);
}
static void portal() {  // every name leads to the stick
  uint8_t q[128] = {0x12, 0x34, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 3, 'a', 'p', 'p', 2, 'i', 't', 0, 0, 1, 0, 1, 0, 0, 41, 9, 9};
  uint8_t p[128]; const uint8_t ip[4] = {192, 168, 4, 1};
  memcpy(p, q, 128); size_t n = dns_answer(p, 29, sizeof p, ip);
  CHECK(n == 24 + 16 && p[0] == 0x12 && (p[2] & 0x80) && p[7] == 1 && p[11] == 0 && !memcmp(p + n - 4, ip, 4));
  memcpy(p, q, 128); p[21] = 28; CHECK(dns_answer(p, 29, sizeof p, ip) == 24 && p[7] == 0);  // no IPv6: an empty answer
  memcpy(p, q, 128); CHECK(!dns_answer(p, 29, 30, ip)); p[2] = 0x81; CHECK(!dns_answer(p, 29, sizeof p, ip));
  for (size_t len = 0; len < 24; len++) { memcpy(p, q, 128); CHECK(!dns_answer(p, len, sizeof p, ip)); }
  for (int k = 0; k < 20000; k++) { for (auto &v : p) v = rand(); dns_answer(p, rand() % 129, sizeof p, ip); }
}
static void codes() {
  uint8_t m[QR * QR]; CHECK(!qr(std::string(54, 'x').c_str(), m)); CHECK(qr("WIFI:T:WPA;S:M5PetStick;P:12345678;;", m));
  CHECK(m[0] && m[6 * QR] && !m[7 * QR] && m[22 * QR + 22] && !m[21 * QR + 22]);
}
static void setup() {  // hold A 3 s
  Game g = island(); Input i; i.a = true; run(g, i, 3.2f); CHECK(g.screen == Screen::Setup); run(g, i, 5); CHECK(g.screen == Screen::Setup);
  uint8_t m[QR * QR]; qr("x", m); i.a = false; auto plain = pic(g, i); i.qr = m; i.code = 12345678; CHECK(pic(g, i) != plain);
  { Game b = g; Input j; j.link = Link::Busy; run(b, j, 1); j.b = true; run(b, j, .2f); CHECK(b.screen == Screen::Setup); j.b = false; run(b, j, .2f); j.link = Link::Bad; j.b = true; run(b, j, .2f); CHECK(b.screen == Screen::Island); }  // connecting: a press waits
  run(g, i, 1); i.link = Link::Bad; run(g, i, 60); CHECK(g.screen == Screen::Setup); i.link = Link::Ok; run(g, i, 5); CHECK(g.screen == Screen::Setup);
  run(g, i, 6); CHECK(g.screen == Screen::Island);                                      // it worked: back to the pet
  i = {}; i.a = true; run(g, i, 3.2f); i.a = false; run(g, i, 601); CHECK(g.screen == Screen::Island);  // forgotten
  i.a = true; run(g, i, 3.2f); i.a = false; run(g, i, 1); press(g, false); CHECK(g.screen == Screen::Island);
  g = island(); i = {}; i.b = true; run(g, i, 2.5f); i.a = true; run(g, i, 2); CHECK(g.screen == Screen::Island);  // new egg needs its own 3 s
}
static void home() {  // S3.1, S3.2: he lives, we follow
  // bedtime: he walks home and gets into bed, from anywhere
  for (float x : {60.f, 360.f, 660.f}) {
    Game g = island(); g.x = g.goal = x; Input n = at(22); update(g, n, .05f); CHECK(!g.asleep && !g.inside);
    run(g, n, 60); CHECK(g.inside && g.asleep && g.x == BED);
    run(g, at(8), 1); CHECK(!g.asleep && g.inside);           // morning: he gets up at home
  }
  // away at night, or a restart: he is in bed at once
  Game g = island(); elapse(g, 50, 23); run(g, at(23), .1f); CHECK(g.asleep && g.inside && g.x == BED);
  g = island(); g.inside = true; g.x = g.goal = SOFA; Input t; t.tilt = 1; run(g, t, 60); CHECK(g.x <= ROOM && g.inside);
  // each thing feeds its want, once it is bad enough that you did not come
  struct { float Game::*want; float spot; } feeds[] = {{&Game::hunger, STOVE}, {&Game::fun, SOFA}, {&Game::love, FIRE}};
  for (auto &f : feeds) {
    g = island(); g.*f.want = 90; bool there = false;
    for (int k = 0; k < 1600; k++) { update(g, {}, .05f); there |= g.inside && g.doing > 0 && g.x == f.spot; }
    CHECK(there && g.*f.want < 60);
  }
  g = island(); g.hunger = 70; run(g, {}, 20); CHECK(g.hunger > 69);  // before that it is yours to feed him
  // a day with no input: every want met, in and out
  g = island(); bool in = false, out = false, did[3] = {}; float worst = 0;
  for (int k = 0; k < 14 * 3600 * 5; k++) {
    update(g, at(7 + k / 18000), .2f); in |= g.inside; out |= !g.inside;
    if (g.doing > 0) for (int s = 0; s < 3; s++) did[s] |= g.x == feeds[s].spot;
    worst = std::max({worst, g.hunger, g.fun, g.love, g.energy});
  }
  CHECK(in && out && did[0] && did[1] && did[2] && worst < 95);
  // rain keeps him in more than sun does
  int wet = 0, dry = 0; Game a = island(), b = a; Input r; r.sky = Sky::Storm;
  for (int k = 0; k < 72000; k++) { a.hunger = a.fun = a.love = a.energy = b.hunger = b.fun = b.love = b.energy = 30; update(a, r, .05f); update(b, {}, .05f); wet += a.inside; dry += b.inside; }
  CHECK(wet > dry * 3 / 2 && dry > 0);
  // food and ball work indoors, and nothing crosses the wall
  g = island(); g.inside = true; g.x = g.goal = SOFA; g.hunger = 60; use(g, Tool::Apple); CHECK(g.apples[0].in); run(g, {}, 15); CHECK(g.hunger < 40);
  g = island(); g.hunger = 60; g.apples[0] = {200, 108, true, true}; run(g, {}, 20); CHECK(g.hunger > 59);
  for (float x : {40.f, 240.f, BED}) { g = island(); g.inside = true; g.fun = 80; g.x = g.goal = x; use(g, Tool::Ball); run(g, {}, 20); CHECK(!g.ball.on && g.fun < 55); }
}
static void growing() {
  Game g = island(); CHECK(home_level(g) == 0 && age(g) == 0); auto small = pic(g);
  int last = 0; Game h = g; h.inside = true; h.x = h.goal = FIRE;
  std::vector<std::vector<uint16_t>> seen{pic(h)};
  for (int d = 1; d <= 75; d++) {
    elapse(g, 24 * 3600, 12); CHECK(home_level(g) >= last);
    if (home_level(g) > last) { h.life = g.life; seen.push_back(pic(h)); CHECK(seen.back() != seen[seen.size() - 2]); }
    last = home_level(g);
  }
  CHECK(last == 3 && age(g) == 2);
  Game c = island(); for (int m = 0; m < 3; m++) elapse(c, 30.f * 24 * 3600, 12); CHECK(age(c) == 2);  // he grows while you are gone
  // new things at home are shown off once
  g = island(); g.life = 5 * 86400; g.inside = true; g.x = g.goal = SOFA; run(g, {}, .1f); CHECK(g.party > 0); run(g, {}, 25); CHECK(g.party == 0 && g.seen == home_level(g));
}
static void mementos() {
  Game g = island(); CHECK(g.kept == 1);  // his eggshell
  g.fed = 9; g.hunger = 60; use(g, Tool::Apple); run(g, {}, 20); CHECK(g.kept & 1 << int(Keep::Apple)); CHECK(g.fed == 10);
  g = island(); g.petted = 19; use(g, Tool::Hand); run(g, {}, .1f); CHECK(g.kept & 1 << int(Keep::Heart) && g.found > 0);
  run(g, {}, 6); CHECK(g.found == 0);
  g = island(); g.fetched = 9; g.fun = 80; use(g, Tool::Ball); run(g, {}, 20); CHECK(g.kept & 1 << int(Keep::Ball));
  g = island(); Input s; s.sky = Sky::Snow; run(g, s, 1); CHECK(g.kept & 1 << int(Keep::Snow));
  g = island(); s.sky = Sky::Storm; run(g, s, 1); CHECK(g.kept & 1 << int(Keep::Storm));
  g = island(); g.life = 7 * 86400; run(g, {}, 1); CHECK(g.kept & 1 << int(Keep::Photo));
  g = island(); g.life = 30 * 86400; run(g, {}, 20); CHECK(g.kept & 1 << int(Keep::Star));
  g.inside = true; g.x = g.goal = SHELF; g.moving = false; auto full = pic(g); g.kept = 1; CHECK(pic(g) != full);
}
static void happy_tunes() {  // joy is not one tune: it takes turns, and what you do together has its own
  auto next = [](Game &g, Sound s) { inner::say(g, s); CHECK(g.talk == voice_length(g.sound)); return g.sound; };
  Game g = island();
  for (auto [s, kinds] : {std::pair{Sound::Happy, 4}, {Sound::Dance, 3}, {Sound::Purr, 2}}) {
    std::vector<Sound> got; for (int i = 0; i < kinds * 3; i++) got.push_back(next(g, s));
    for (size_t i = 1; i < got.size(); i++) CHECK(got[i] != got[i - 1]);
    CHECK(int(std::set<Sound>(got.begin(), got.end()).size()) == kinds);
  }
  CHECK(next(g, Sound::No) == Sound::No && next(g, Sound::No) == Sound::No);
  auto petted = [](Game &p) { p.tools = 3; p.tool = Tool::Hand; p.sub = true; p.love = 80; p.wasA = false; p.sound = Sound::None; Input a; a.a = true; update(p, a, .05f); return p.sound; };
  bool purred = false, sang = false;
  g = island();
  for (int i = 0; i < 40; i++) {
    g.t += .37f; const Sound s = petted(g);
    if (g.emote == Emote::Music) { CHECK(s == Sound::Sing); sang = true; } else if (s == Sound::Purr || s == Sound::Purr2) purred = true;
  }
  CHECK(purred && sang);
}

static void talking() {  // every meaning sounds different; asleep he is silent
  std::vector<std::vector<int>> all;
  for (int s = 1; s < int(Sound::Count); s++) {
    std::vector<int> v; bool sweeps = false; const float len = voice_length(Sound(s)); CHECK(len > .1f && len < 4);
    for (float t = 0; t < len; t += .01f) { const int hz = voice(Sound(s), 0, 0, t); CHECK(hz == 0 || (hz >= 200 && hz <= 6000)); if (!v.empty() && hz && v.back() && hz != v.back()) sweeps = true; v.push_back(hz); }
    CHECK(sweeps && voice(Sound(s), 0, 0, len + .01f) == 0); for (auto &o : all) CHECK(o != v); all.push_back(v);
  }
  CHECK(voice_length(Sound::None) == 0 && voice(Sound::None, 0, 0, 0) == 0);
  CHECK(voice(Sound::Hello, 1, 0, .01f) < voice(Sound::Hello, 0, 0, .01f) && voice(Sound::Hello, 2, 0, .01f) > voice(Sound::Hello, 0, 0, .01f));
  auto says = [](Game g, float s, Input i = {}) { std::vector<int> n(size_t(Sound::Count), 0); for (float t = 0; t < s; t += .05f) { g.sound = Sound::None; update(g, i, .05f); n[int(g.sound)]++; } return n; };
  Game g = island(); g.hunger = 70; auto n = says(g, 60); CHECK(n[int(Sound::Hungry)] >= 2 && n[int(Sound::Hungry)] <= 6);
  g = island(); g.fun = 70; CHECK(says(g, 5)[int(Sound::Bored)] == 1);
  g = island(); g.love = 70; CHECK(says(g, 5)[int(Sound::Lonely)] == 1);
  g = island(); CHECK(says(g, 120)[int(Sound::Chat)] >= 2);
  g = island(); run(g, at(23), 60); CHECK(g.asleep); n = says(g, 300, at(23)); CHECK(n[0] == 6000 || n[0] == 6001);
  CHECK(says(island(), 60, at(23))[int(Sound::Night)] == 1);
  g = island(); g.tools = 3; g.tool = Tool::Hand; g.sub = true; g.love = 80; Input a; a.a = true; update(g, a, .05f); CHECK(g.talk > 0);
}
static void corners() {
  for (bool in : {false, true}) for (float tilt : {-1.f, 1.f}) {  // tilted to the wall, he can leave it again
    Game g = island(); g.inside = in; g.x = g.goal = 200; Input i; i.tilt = tilt; run(g, i, 45);
    const float x = g.x; float far = 0;
    for (int k = 0; k < 2400; k++) { g.hunger = g.energy = g.fun = g.love = 30; g.lonely = 0; update(g, {}, .05f); if (g.inside != in) far = 99; else far = std::max(far, std::fabs(g.x - x)); }
    CHECK(far > 10);
  }
  Game g = island(); g.inside = g.cross = true; g.x = g.goal = 60; Input s; s.sky = Sky::Storm;
  bool out = false; for (int k = 0; k < 200; k++) { update(g, s, .05f); out |= !g.inside; } CHECK(!out);  // a storm changes his mind
  g = island(); g.inside = true; g.x = g.goal = BED; g.party = 3; run(g, at(23), 5); CHECK(g.asleep && g.party == 0);
  g = island(); uint8_t b[SAVE_SIZE]; pack(g, 1, b); const uint32_t old = 0xFFFFFFFF; memcpy(b + 28, &old, 4);  // a broken age
  int64_t w; CHECK(unpack(b, sizeof b, g, w) && g.life < 4e9);
}
static void tap(Game &g, Input i = {}) { Input up = i; i.c = true; update(g, i, .05f); update(g, up, .05f); }
static void go(Game &g, Go what, Input i) { g.going = g.sub = true; g.back = false; g.pick = what; g.tools = 3; press(g, true, i); }
static Game sailing() { Game g = island(); g.x = g.goal = JETTY - 20; go(g, Go::Boat); run(g, {}, 3); CHECK(g.trip > 0); return g; }
static Game aged(float days);
static void bottom() {  // the third button: what you two do, in two levels
  // C shows the groups, and goes round them
  Game g = island(); tap(g); CHECK(g.tools > 0 && g.going && !g.sub && says_name(g, "Home"));
  for (const char *n : {"Play", "Friends", "Travel", "Town", "Home"}) { tap(g); CHECK(!g.sub && says_name(g, n)); }
  // A goes in, C goes round what is there, the arrow included
  tap(g); const auto groups = pic(g); press(g, true); CHECK(g.sub && g.sweep > 0 && says_name(g, "Play"));
  run(g, {}, .5f); CHECK(g.sweep == 0 && g.tools > 0 && pic(g) != groups && g.dance == 0);
  tap(g); CHECK(says_name(g, "Dance")); tap(g); CHECK(says_name(g, "Fishing")); tap(g); CHECK(g.back && says_name(g, "Back")); tap(g); CHECK(!g.back && says_name(g, "Play") && g.pick == Go::Play);
  // A on the arrow goes back to the groups
  for (int k = 0; k < 3; k++) tap(g);
  press(g, true); CHECK(!g.sub && !g.back && g.tools > 0 && g.sweep > 0 && says_name(g, "Play"));
  // in a group A does it, and C comes back to its group
  press(g, true); CHECK(says_name(g, "Fishing"));  // as it was left, like the tools
  tap(g); tap(g); tap(g); CHECK(says_name(g, "Dance")); press(g, true); CHECK(g.dance > 0 && g.tools == 0);
  run(g, {}, 8); tap(g); CHECK(!g.sub && says_name(g, "Play")); press(g, true); CHECK(says_name(g, "Dance"));
  // left alone it closes, and nothing is done
  g = island(); tap(g); tap(g); run(g, {}, 4); CHECK(g.tools == 0 && g.dance == 0 && g.errand == Go::None);
  // B is still the other menu, from either level
  g = island(); tap(g); press(g, true); const Tool was = g.tool; press(g, false); CHECK(!g.going && !g.sub && g.tool == was); press(g, false); CHECK(g.tool != was);
  // every thing is in one group, and the groups are as agreed
  int seen = 0; Game all = aged(70); all.l.ship = true; Input i = at(23); i.photos = 1; i.claude = Claude::Idle;
  for (int k = 0; k < int(Group::Count); k++) { Go out[int(Go::Count)]; const int n = row(all, i, Group(k), out); for (int j = 0; j < n; j++) CHECK(group_of(out[j]) == Group(k)); seen += n; }
  int can_n = 0; for (int w = 1; w < int(Go::Count); w++) can_n += can(all, i, Go(w));
  CHECK(seen == can_n && group_of(Go::Door) == Group::Home && group_of(Go::Guitar) == Group::Play && group_of(Go::Visit) == Group::Friends && group_of(Go::Boat) == Group::Travel && group_of(Go::School) == Group::Town);
  // the house, both ways
  g = island(); go(g, Go::Door); CHECK(g.tools == 0); run(g, {}, 5); CHECK(g.inside);
  go(g, Go::Door); run(g, {}, 20); CHECK(!g.inside && g.errand == Go::None);
  Input s; s.sky = Sky::Storm; g = island(); g.inside = true; g.x = g.goal = 100;
  for (Go w : {Go::Door, Go::Boat, Go::Fish}) { g.refuse = 0; go(g, w, s); CHECK(g.refuse > 0 && g.errand == Go::None); }  // not in a storm
  g = island(); g.inside = true; g.x = g.goal = 300; go(g, Go::Door); run(g, {}, 1); CHECK(g.errand == Go::Door);  // it breaks on the way to the door
  bool out = false; for (int k = 0; k < 400; k++) { update(g, s, .05f); out |= !g.inside; } CHECK(!out && g.errand == Go::None);
  // a dance is fun, once at a time
  g = island(); g.fun = 50; go(g, Go::Dance); CHECK(g.dance > 0); const float d = g.dance; go(g, Go::Dance); CHECK(g.dance < d);
  const float x = g.x; run(g, {}, 8); CHECK(g.dance == 0 && g.fun > 30 && g.fun < 40 && std::fabs(g.x - x) < 90);
  // asleep he stays asleep, and silent; tired he says no
  g = island(); run(g, at(23), 60); CHECK(g.asleep);
  for (Go w : {Go::Door, Go::Boat, Go::Dance, Go::Fish}) { g.sound = Sound::None; go(g, w, at(23)); run(g, at(23), 5); CHECK(g.asleep && g.sound == Sound::None && g.trip == 0); }
  g = island(); g.energy = 70; go(g, Go::Boat); CHECK(g.refuse > 0); run(g, {}, 5); CHECK(g.trip == 0);
  g = island(); g.screen = Screen::Clock; tap(g); CHECK(g.screen == Screen::Island && !g.clock_set);
}
static void sea() {
  Game g = island(); g.inside = true; g.x = g.goal = 100; go(g, Go::Boat); auto home = pic(g); run(g, {}, 40);  // out of the house, to the boat
  CHECK(g.trip > 0 && !g.inside && g.trip <= 600 && pic(g) != home);  // the first trip is short
  CHECK(asking(g) && g.way[0] != g.way[1] && g.way[0] < 4 && g.way[1] < 4);
  auto q = pic(g); Game up = g, down = g; press(up, false); tap(down);
  CHECK(up.place == g.way[0] && down.place == g.way[1] && !asking(up) && pic(up) != q);
  const int32_t before = up.finds; run(up, {}, 620);
  CHECK(up.trip == 0 && up.finds != before && up.card > 0 && (up.card - 1) / 3 == up.place && !up.inside && up.fun <= 15);
  auto card = pic(up); press(up, true); CHECK(up.card == 0 && up.tools == 0 && pic(up) != card);
  // nobody answers: he picks. Nothing is asked for at sea
  g = sailing(); g.hunger = g.fun = g.love = 59; run(g, {}, 500); CHECK(g.trip > 0 && g.place < 4 && want(g) == Want::None);
  // called back: soon home, no find, no harm
  g = sailing(); press(g, false); tap(g); CHECK(g.tools > 0 && g.going && says_name(g, "House")); press(g, true); CHECK(g.early); run(g, {}, 20);
  CHECK(g.trip == 0 && g.finds == 0 && g.card == 0 && !g.early);
  // a storm breaks on the way to the boat: he turns back
  Input storm; storm.sky = Sky::Storm; g = island(); go(g, Go::Boat); run(g, {}, 1); CHECK(g.errand == Go::Boat);
  run(g, storm, 30); CHECK(g.trip == 0 && g.inside && g.errand == Go::None);
  // away, stick dark
  g = sailing(); const float t = g.trip; elapse(g, 60, 12); CHECK(std::fabs(g.trip - (t - 60)) < 1);
  g.love = 95; elapse(g, 3600, 12); CHECK(g.trip == 0 && g.card > 0 && g.finds != 0);
  g = sailing(); elapse(g, 12 * 3600, 23); CHECK(g.trip == 0 && g.card > 0 && g.inside && g.x == BED);
  g = sailing(); elapse(g, 10 * 24 * 3600.f, 12); welcome(g, 10 * 24 * 3600.f, 12); CHECK(g.trip == 0 && g.card > 0); press(g, true); run(g, {}, 20); CHECK(g.sulk == 0);
  // night falls at sea: he sleeps there, silent, and still comes home to bed
  g = sailing(); run(g, at(21), 1); CHECK(g.asleep); auto silent = true;
  while (g.trip > 0) { g.sound = Sound::None; update(g, at(21), .05f); silent &= g.sound == Sound::None; }
  CHECK(silent); press(g, true, at(21)); run(g, at(21), 60); CHECK(g.asleep && g.inside && g.x == BED);
  // twelve trips, twelve different finds, all on the island; a thirteenth harms nothing
  g = island(); auto bare = pic(g); (void)bare; int n = 0;
  for (int k = 0; k < 13; k++) {
    g.hunger = g.energy = g.fun = g.love = 30; g.lonely = 0; g.x = g.goal = JETTY; g.inside = false; go(g, Go::Boat); run(g, {}, 26);  // a party for the house may come first
    CHECK(g.trip > 0 && (k == 0 || (g.trip > 1300 && g.trip <= 7200)));
    elapse(g, 7300, 12); CHECK(g.trip == 0 && g.card > 0); press(g, true); CHECK(g.card == 0);
    n = 0; for (int i = 0; i < FINDS; i++) n += g.finds >> i & 1; CHECK(n == std::min(k + 1, FINDS));
  }
  for (int i = 0; i < FINDS; i++) {  // each one can be seen
    Game h = island(); h.x = h.goal = FIND_AT[i]; h.x += 40; h.t = 1; auto none = pic(h); h.finds = 1 << i; CHECK(pic(h) != none);
    h.card = i + 1; h.place = i / 3; auto one = pic(h); h.card = (i + 1) % FINDS + 1; CHECK(pic(h) != one);
  }
  // a power cut at sea
  g = sailing(); press(g, false); g.finds = 0x805; uint8_t b[SAVE_SIZE]; pack(g, 7, b); Game r; int64_t w = 0;
  CHECK(unpack(b, sizeof b, r, w) && w == 7 && std::fabs(r.trip - g.trip) < .01f && r.span == g.span && r.place == g.place && r.finds == 0x805 && r.way[0] == g.way[0] && r.way[1] == g.way[1]);
  run(r, {}, 620); CHECK(r.trip == 0 && r.card > 0);
  pack(r, 7, b); CHECK(unpack(b, sizeof b, g, w) && g.card == r.card);
  // version 3, the one on the stick: its first 48 bytes
  g = island(); g.fed = 12; g.life = 5000; pack(g, 9, b); b[0] = 3; CHECK(unpack(b, 48, r, w) && w == 9 && r.fed == 12 && r.life == 5000 && r.trip == 0 && r.finds == 0 && r.card == 0);
  // garbage does no harm
  srand(5);
  for (int k = 0; k < 3000; k++) {
    pack(island(), 9, b); for (int i = 48; i < int(SAVE_SIZE); i++) b[i] = rand(); if (!unpack(b, sizeof b, r, w)) continue;
    CHECK(r.trip >= 0 && r.trip <= 7200 && r.card <= FINDS + CITIES + 1 && r.place < CITY + CITIES && r.way[0] < CITY + CITIES && r.way[1] < CITY + CITIES && r.way[0] != NOWHERE && r.way[1] != NOWHERE && (r.way[0] > NOWHERE) == (r.way[1] > NOWHERE) && (r.place == NOWHERE || (r.place > NOWHERE) == flies(r)) && r.finds < 1 << FINDS);
    CHECK(r.form <= 2 && r.trophies < 16); for (auto v : r.habit) CHECK(v <= 100); for (auto v : r.trait) CHECK(v >= -100);
    pic(r); elapse(r, 8000, 12); CHECK(r.trip == 0); pic(r);
  }
}
static Game at_pond(Input in = {}) { Game g = island(); g.x = g.goal = POND - 30; go(g, Go::Fish, in); run(g, in, 2); CHECK(fishing(g)); return g; }
static void heave(Game &g, int n) { for (int k = 0; k < n; k++) { run(g, {}, .5f); press(g, true); } }
static void until_bite(Game &g, Input in = {}) { for (int k = 0; k < 400 && g.bite <= 0; k++) update(g, in, .05f); CHECK(g.bite > 0); }
static std::vector<uint16_t> part(const std::vector<uint16_t> &p, int x, int y, int w, int h) { std::vector<uint16_t> o; for (int j = y; j < y + h; j++) o.insert(o.end(), p.begin() + j * W + x, p.begin() + j * W + x + w); return o; }
static void fish() {  // S4.5
  Game g = at_pond(); CHECK(g.casts == 3 && g.x == POND);
  press(g, true); CHECK(g.casts == 3 && g.caught == 0);  // too early: nothing lost
  g.sound = Sound::None; until_bite(g); CHECK(g.sound == Sound::Bite);
  Game still = g; still.bite = 0; for (int y : {0, 80}) CHECK(part(pic(g), 0, y, W, 55) != part(pic(still), 0, y, W, 55));  // the bubble, the bobber
  const float h = g.hunger; press(g, true); press(g, true); CHECK(g.pulls == 1 && g.caught == 0);  // one heave at a time
  heave(g, 2); CHECK(g.caught == 1 && g.haul && g.haul_t > 0 && g.trophies && g.hunger < h && g.casts == 2);
  until_bite(g); run(g, {}, 19.5f); CHECK(g.bite > 0 && g.lost == 0); run(g, {}, .7f); CHECK(g.caught == 1 && g.casts == 1 && g.lost > 0);  // it got away, he sits down
  until_bite(g); heave(g, 3); CHECK(g.caught == 2 && g.casts == 0); run(g, {}, 3); CHECK(!fishing(g) && g.haul_t == 0);
  // from home, through the door
  g = island(); g.inside = true; g.x = g.goal = STOVE; go(g, Go::Fish); run(g, {}, 20); CHECK(fishing(g));
  // either other button stops, and does nothing else
  g = at_pond(); const Tool was = g.tool; press(g, false); CHECK(g.casts == 0 && g.tool == was && g.tools == 0);
  g = at_pond(); tap(g); CHECK(g.casts == 0 && g.tools == 0);
  // storm, night, sleep, absence
  Input st; st.sky = Sky::Storm; g = at_pond(); run(g, st, 1); CHECK(g.casts == 0);
  g = at_pond(); run(g, at(22), 1); CHECK(g.casts == 0); g = at_pond(); elapse(g, 700, 12); CHECK(g.casts == 0 && g.bite == 0);
  // he eats first, then goes back
  g = at_pond(); g.hunger = 50; g.apples[0] = {POND + 60, 108, true}; run(g, {}, 7); CHECK(!g.apples[0].on && fishing(g));
  // better fish with a better island, never one too good for it
  auto kinds = [](uint16_t finds) { int all = 0; for (int k = 0; k < 150; k++) { Game p = at_pond(); p.rng = k * 7919 + 1; p.finds = finds; p.bite = 9; heave(p, 3); all |= p.trophies; } return all; };
  CHECK(kinds(0) == 3 && kinds(3) == 7 && kinds(0x1f) == 15 && kinds(0xfff) == 15);
  // practice: quicker bites
  auto wait = [](uint16_t caught) { float all = 0; for (int k = 0; k < 200; k++) { Game p = at_pond(); p.rng = k * 7919 + 1; p.caught = caught; p.bite = .01f; update(p, {}, .05f); all += p.line; } return all; };
  CHECK(wait(5) < wait(0) * .9f && wait(15) < wait(5) * .9f);
}
static void character() {  // S4.1, S4.2, S4.3
  Game g = island(); int moods = 0;
  for (int k = 0; k < 40; k++) { Game p; p.rng = k * 99991 + 7; press(p, true); run(p, {}, 5); for (int v : p.trait) { CHECK(v >= -100 && v <= 100); moods |= v > 30 ? 1 : v < -30 ? 2 : 4; } }
  CHECK(moods == 7);
  // petted for a dance he dances more, at most double
  g.trait[1] = 0; const float before = liking(g, Act::Dance); go(g, Go::Dance); run(g, {}, 1); use(g, Tool::Hand); CHECK(g.habit[int(Act::Dance)] == 20 && g.learnt > 0);
  CHECK(liking(g, Act::Dance) > before); use(g, Tool::Hand); run(g, {}, 7);
  for (int k = 0; k < 9; k++) { g.last = Act::Dance; g.taught = 3; use(g, Tool::Hand); } g.trait[1] = 0; CHECK(g.habit[int(Act::Dance)] == 100 && liking(g, Act::Dance) == 2 * before);  // dancing turns him lively too
  // one lesson each time he does it, and none once you were away or he sailed
  g = island(); g.inside = true; g.x = g.goal = SOFA; g.doing = 9; run(g, {}, .5f); for (int k = 0; k < 5; k++) use(g, Tool::Hand);
  CHECK(g.doing > 0 && g.habit[int(Act::Sofa)] == 20); g.doing = 0; run(g, {}, .1f); g.x = g.goal = SOFA; g.doing = 9; run(g, {}, .5f); use(g, Tool::Hand); CHECK(g.habit[int(Act::Sofa)] == 40);
  g = island(); g.last = Act::Fire; g.taught = 4; elapse(g, 3 * 3600, 12); CHECK(g.taught == 0);
  g = island(); g.taught = 0; use(g, Tool::Hand); for (int v : g.habit) CHECK(v == 0);  // too late
  // and it shows in a day's life: one who learnt the fire sits there more
  auto fires = [](int habit) { int n = 0; Game p = island(); p.inside = true; p.x = p.goal = 100; for (int8_t &t : p.trait) t = 0; p.habit[int(Act::Fire)] = habit;
    for (int k = 0; k < 400000; k++) { p.hunger = p.energy = p.fun = p.love = 30; update(p, {}, .05f); n += p.inside && p.doing > 0 && p.x == FIRE; } return n; };
  CHECK(fires(100) > fires(0) * 1.3f);
  // grown: what you did together decides, once
  for (int k = 0; k < 4; k++) {
    g = island(); g.life = 72 * 86400 - 5; g.l.stage = Teen; g.seen = 3; g.kept = 255; g.trips = k == 1 ? 7 : k == 2 ? 5 : 0; g.caught = k == 2 ? 6 : k == 3 ? 20 : 0; CHECK(g.form == 0);
    run(g, {}, 8); CHECK(g.form == (k == 1 || k == 2 ? 1 : 2) && g.party > 0); run(g, {}, 8); g.trips = 99; const int was = g.form; run(g, {}, 20); CHECK(g.form == was);
  }
  for (int sp = 0; sp < SPECIES; sp++) { Game p = island(); p.species = sp; p.life = 73 * 86400; p.form = 1; auto one = pic(p); p.form = 2; CHECK(pic(p) != one); }
  // a better cook eats more, a better sailor is back sooner
  auto left = [](uint16_t cooked) { Game p = island(); p.cooked = cooked; p.inside = true; p.x = p.goal = STOVE; p.hunger = 87; run(p, {}, 14); return p.hunger; };
  CHECK(left(5) < left(0) - 3 && left(15) < left(5) - 3);
  auto span = [](uint16_t trips) { Game p = island(); p.rng = 5; p.finds = 1; p.trips = trips; p.x = p.goal = JETTY; go(p, Go::Boat); run(p, {}, 1); CHECK(p.trip > 0); return p.span; };
  CHECK(span(5) < span(0) && span(15) < span(5));
  Game c = island(); c.trips = 0; c.x = c.goal = JETTY; go(c, Go::Boat); run(c, {}, 1); press(c, false); elapse(c, 700, 12); CHECK(c.trips == 1);
  // it survives a restart, whole
  g = island(); g.trait[0] = -100; g.trait[1] = 7; g.trait[2] = 100; g.form = 2; g.cooked = 6; g.caught = 15; g.trips = 300; g.trophies = 9; for (int i = 0; i < 6; i++) g.habit[i] = i * 20;
  uint8_t b[SAVE_SIZE]; pack(g, 3, b); Game q; int64_t w; CHECK(b[0] == 17 && unpack(b, sizeof b, q, w) && q.form == 2 && q.cooked == 6 && q.caught == 15 && q.trips == 300 && q.trophies == 9 && !q.touched);
  CHECK(!memcmp(q.trait, g.trait, 3) && !memcmp(q.habit, g.habit, 6));
  // version 4, the one on the stick
  g.finds = 0x805; g.life = 5000; g.card = 1; pack(g, 3, b); b[0] = 4; q = Game{}; q.rng = 77;
  CHECK(unpack(b, 64, q, w) && w == 3 && q.life == 5000 && q.finds == 0x805 && q.trips == 3 && q.form == 0 && q.caught == 0 && q.touched && (q.trait[0] || q.trait[1] || q.trait[2]) && q.card == 1);
  CHECK(!unpack(b, 80, q, w));
}
static void nature() {  // S4.4
  auto near = [](float a, float b) { const float d = std::fabs(a - b); return std::fmin(d, 1 - d) < .03f; };
  CHECK(near(moon_phase(ck(2024, 4, 8, 18, 21)), 0) && near(moon_phase(ck(2025, 3, 14, 6, 55)), .5f) && near(moon_phase(ck(2026, 8, 12, 17, 37)), 0));  // eclipses
  CHECK(season(1, false) == 0 && season(4, false) == 1 && season(7, false) == 2 && season(10, false) == 3 && season(12, false) == 0 && season(1, true) == 2 && season(10, true) == 1);
  Game g = island(); int was = -1; for (int f : {0, 1, 3, 0x1f, 0xff, 0xfff}) { g.finds = f; CHECK(island_level(g) >= was); was = island_level(g); } CHECK(was == 4);
  Input i; for (int d = 1; d < 29; d++) { i.now.d = d; CHECK(wind(i) >= 0 && wind(i) <= 1); } i.sky = Sky::Storm; CHECK(wind(i) == 1);
  std::vector<std::vector<uint16_t>> looks; g = island(); g.x = g.goal = 200;
  for (int mo : {1, 4, 7, 10}) { Input m; m.now.mo = mo; looks.push_back(pic(g, m)); } for (int a = 0; a < 4; a++) for (int c = 0; c < a; c++) CHECK(looks[a] != looks[c]);
  Input south; south.now.mo = 1; south.south = true; CHECK(pic(g, south) != looks[0]);
  Input n = at(23); n.now.d = 3; n.now.h = 23; n.now.mo = 12; g.t = 0; auto full = part(pic(g, n), 180, 0, 45, 35); n.now.d = 11; CHECK(full != part(pic(g, n), 180, 0, 45, 35));  // t = 0: no wind in it
}
static Frame frame(const std::string &s, Mail &m, bool cut = false) { return read_frame(s.data(), s.size(), m, cut); }
static void brain() {  // S5.1, S5.3, S5.7
  Brain b; CHECK(!valid(b));
  CHECK(parse_brain(" 192.168.1.5:8080 ", b) && valid(b) && !strcmp(b.host, "192.168.1.5") && b.port == 8080 && !b.tls);
  strcpy(b.token, "0123456789abcdef0123"); CHECK(valid(b));
  CHECK(parse_brain("https://brain.lan/", b) && b.tls && b.port == 443 && !*b.token);  // another brain, another token
  CHECK(parse_brain("http://a", b) && b.port == 80);
  for (const char *bad : {"", "http://", "a b", "a:0", "a:70000", "a:", "a/path", "a:80x", "me@a", "a\r\nX: y", "http://http://a"}) { Brain n = b; CHECK(!parse_brain(bad, n) && !memcmp(&n, &b, sizeof b)); }
  CHECK(!parse_brain(std::string(80, 'a').c_str(), b));
  char c[10]; CHECK(desk_code("abcd efgh", c) && !strcmp(c, "ABCD-EFGH")); CHECK(desk_code("AB2D-EFGH", c)); 
  for (const char *bad : {"", "ABCD", "ABCDEFGHJ", "ABCD-EF\"H", "ABCDEFG"}) CHECK(!desk_code(bad, c));
  // a server found on the network, not typed
  Brain f; const char *here = "petstick!1 8095 ABCD-EFGH";
  CHECK(found_reply(here, strlen(here), "192.168.1.9", f, c) && valid(f) && !strcmp(f.host, "192.168.1.9") && f.port == 8095 && !f.tls && !*f.token && !strcmp(c, "ABCD-EFGH"));
  for (const char *bad : {"", "petstick?1", "petstick!1 ", "petstick!1 0 ABCD-EFGH", "petstick!1 70000 ABCD-EFGH", "petstick!1 80", "petstick!1 80 ", "petstick!1 80 ABCD", "petstick!1 80 ABCD-EFGH x", "petstick!1 -1 ABCD-EFGH", "petstick!2 80 ABCD-EFGH", "petstick!1 80 AB\"D-EFGH"}) {
    Brain n = f; CHECK(!found_reply(bad, strlen(bad), "10.0.0.1", n, c) && !memcmp(&n, &f, sizeof f));
  }
  Brain no; CHECK(!found_reply(here, strlen(here), "a b", no, c));
  CHECK(!found_reply(here, strlen(here) - 1, "10.0.0.1", no, c));  // only what came counts
  const char *ok = R"({"desk":"d1","name":"Pip","token":"0123456789abcdef0123456789abcdef0123456789abcdef"})";
  CHECK(pair_reply(ok, strlen(ok), b) && strlen(b.token) == 48);
  Brain k = b;
  for (const char *bad : {"", "{}", "[]", R"({"token":""})", R"({"token":"short"})", R"({"token":"0123456789abcdef01\r\nX: y"})", R"({"a":{"token":"0123456789abcdef0123"}})", R"({"token":"0123456789abcdef0123")"})
    CHECK(!pair_reply(bad, strlen(bad), b) && !memcmp(&b, &k, sizeof b));
  Mail m;
  CHECK(frame(R"({"type":"ping"})", m) == Frame::Ping);
  CHECK(frame(R"({"at":17,"id":"m-1","text":"Hi \"you\"\n\u00e9\ud83d\ude00!","type":"text"})", m) == Frame::Text && !strcmp(m.id, "m-1") && !strcmp(m.text, "Hi \"you\"\ne!"));
  CHECK(frame("{\"id\":\"1\",\"text\":\"caf\xc3\xa9 \xe2\x80\x9cok\xe2\x80\x9d \xf0\x9f\x98\x80\",\"type\":\"text\"}", m) == Frame::Text && !strcmp(m.text, "cafe \"ok\""));
  CHECK(frame(R"({"id":"1","text":"\ud83d\ude00","type":"text"})", m) == Frame::Text && !strcmp(m.text, "..."));
  CHECK(frame(R"({"id":"1","text":" /stackchan ","type":"text"})", m) == Frame::Visit);
  CHECK(frame(R"({"id":"1","text":"a","data":{"type":"ping","x":[1,"]"]},"type":"text"})", m) == Frame::Text);
  std::string big = R"({"at":1,"id":"1","text":")" + std::string(4000, 'x') + R"(","type":"text"})";
  CHECK(frame(big, m) == Frame::Text && strlen(m.text) == MAIL - 1 && !strcmp(m.text + MAIL - 4, "..."));
  CHECK(frame(R"({"at":1,"id":"1","text":"whole","ty)", m) == Frame::Text);  // the buffer ended there
  std::string faces = R"({"at":1,"id":"1","text":"Hi )"; while (faces.size() < 4096) faces += "\xf0\x9f\x98\x80"; faces.resize(4096);
  CHECK(frame(faces, m, true) == Frame::Text && !strcmp(m.text, "Hi..."));  // cut before the text ended
  CHECK(frame(big.substr(0, 4000), m, true) == Frame::Text && strlen(m.text) == MAIL - 1 && !strcmp(m.text + MAIL - 4, "..."));
  CHECK(frame(R"({"id":"1","text":"a\ud83)", m, true) == Frame::Text && !strcmp(m.text, "a..."));
  CHECK(frame(R"({"id":"1","te)", m, true) == Frame::Other && frame(R"({"at":1,"data":"QUJD)", m, true) == Frame::Other);
  CHECK(frame(R"({"id":"1","text":"a)" + std::string(600, ' ') + R"(","type":"text"})", m) == Frame::Text && !strcmp(m.text, "a..."));
  for (const char *bad : {"", "{", "x", "null", "[]", R"({"id":"1","text":"no type"})", R"({"id":"1","text":"half)", R"({"text":"a","type":"text"})", R"({"id":"a\"b","text":"a","type":"text"})",
                          R"({"caption":"c","data":"QUJD","id":"1","mime":"image/png","type":"image"})", R"({"id":"1","text":"\u12"})", R"({"id":1,"text":"a","type":"text"})"})
    CHECK(frame(bad, m) == Frame::Other);
  char e[96]; CHECK(event_json(int(Moment::Returned), 12, e, sizeof e) && !strcmp(e, R"({"type":"event","event":"pet_returned","data":{"ago":12}})"));
  CHECK(!event_json(99, 0, e, sizeof e) && !event_json(0, 0, e, 10));
  int w = 0; for (int want : {1, 2, 4, 8, 16, 30, 30}) CHECK((w = back_off(w)) == want);
}
static void paging() {  // S5.3
  char l[COLS + 1];
  CHECK(pages("") == 1 && pages("hello") == 1 && !line("", 0, 0, l));
  const char *t = "The robot says hello to you\nand me";
  CHECK(line(t, 0, 0, l) && !strcmp(l, "The robot says")); CHECK(line(t, 0, 1, l) && !strcmp(l, "hello to you"));
  CHECK(line(t, 0, 2, l) && !strcmp(l, "and me") && !line(t, 0, 3, l));
  CHECK(line("123456789012345678 b", 0, 0, l) && strlen(l) == 18 && line("123456789012345678 b", 0, 1, l) && !strcmp(l, "b"));
  std::string x(MAIL - 1, 'x'); size_t n = 0; for (int p = 0; p < pages(x.c_str()); p++) for (int r = 0; r < LINES; r++) if (line(x.c_str(), p, r, l)) n += strlen(l);
  CHECK(n == x.size() && pages(x.c_str()) == 5);
}

static void box() {  // S5.3
  Box b; CHECK(valid(b) && b.n == 0); pop_mail(b); CHECK(b.n == 0);
  for (const char *t : {"1", "2", "3", "4", "5"}) put_mail(b, t);
  CHECK(b.n == 4 && !strcmp(b.text[0], "2") && !strcmp(b.text[3], "5"));
  Box o = b; put_mail(o, "6", true); CHECK(o.n == 4 && !strcmp(o.text[0], "2") && !strcmp(o.text[1], "4") && !strcmp(o.text[3], "6"));  // never the one he reads
  pop_mail(b); CHECK(b.n == 3 && !strcmp(b.text[0], "3"));
  put_mail(b, std::string(900, 'x').c_str()); CHECK(valid(b) && strlen(b.text[3]) == MAIL - 1);
  Box w = b; w.n = 5; CHECK(!valid(w)); w = b; w.version = 2; CHECK(!valid(w)); w = b; memset(w.text[1], 'x', MAIL); CHECK(!valid(w));
}
static bool told(const Game &g, Moment m) { return g.moments >> int(m) & 1; }
static void moments() {  // S5.4
  Game g; press(g, true); CHECK(!g.moments); run(g, {}, 5); CHECK(g.moments == 1 << int(Moment::Hatched));
  g = island(); g.moments = 0; go(g, Go::Boat); run(g, {}, 40); CHECK(told(g, Moment::Sailed) && !told(g, Moment::Returned));
  Game back = g; run(back, {}, 620); CHECK(back.trip == 0 && told(back, Moment::Returned) && told(back, Moment::Found));
  back = g; back.early = true; elapse(back, 700, 12); CHECK(told(back, Moment::Returned) && !told(back, Moment::Found));
  g = island(); g.moments = 0; run(g, {}, 5); CHECK(!g.moments); g.life = 73 * 86400; g.seen = 3; run(g, {}, 5); CHECK(told(g, Moment::Grew));
  g = island(); g.moments = 0; g.life = 5 * 86400; g.inside = true; g.x = g.goal = 200; run(g, {}, 2); CHECK(told(g, Moment::Grew));
}
static void big_days() {  // S24: what the phone hears of
  Game g = island(); g.moments = 0; g.l.sweet = 3; g.l.dates = DATES; family(g, false);
  CHECK(told(g, Moment::Wed) && !told(g, Moment::Party) && !told(g, Moment::Grew));
  g.moments = 0; g.life += 20 * 86400; g.today += 20; family(g, false);
  CHECK(told(g, Moment::Baby) && !told(g, Moment::Hatched));
  g = island(); g.moments = 0; leave(g); CHECK(told(g, Moment::Space));
  g = island(); CHECK(!call_home(g));
  go(g, Go::Boat); run(g, {}, 40); CHECK(g.trip > 30 && call_home(g) && g.early && g.trip <= 15 && !call_home(g));
  HubMsg m; const char *c = "{\"type\":\"come\"}"; CHECK(read_hub(c, strlen(c), m) && m.kind == HubMsg::Come);
  Input eve; eve.now.y = 2026; eve.now.mo = 12; eve.now.d = 31; eve.hour = 20; g = island(); g.moments = 0; run(g, eve, 2); CHECK(told(g, Moment::Party));
  char out[120];
  for (int i = 0; i < int(Moment::Count); i++) CHECK(event_json(i, 5, out, sizeof out) > 0);
}
static void mail() {  // S5.3
  std::string five(MAIL - 1, 'x'); Input none, i; i.mail = "Hi there"; i.unread = 1;
  Game g = island(); g.sound = Sound::None; g.talk = 0; auto calm = pic(g); update(g, i, .05f); CHECK(g.sound == Sound::Mail && g.heard == 1);
  g.sound = Sound::None; CHECK(pic(g, i) != pic(g)); run(g, i, 3); CHECK(g.sound != Sound::Mail);  // once
  i.unread = 2; g.talk = 0; g.sound = Sound::None; update(g, i, .05f); CHECK(g.sound == Sound::Mail); i.unread = 1; run(g, i, .1f); CHECK(g.heard == 1);
  Game r = g; press(r, true, i); CHECK(r.screen == Screen::Mail && !r.mail_read && r.tools == 0); auto open = pic(r, i); CHECK(open != pic(g, i));
  press(r, false, i); CHECK(r.screen == Screen::Island && r.mail_read);
  i.mail = five.c_str(); r = g; press(r, true, i); for (int p = 0; p < 4; p++) { auto was = pic(r, i); press(r, p % 2, i); CHECK(r.screen == Screen::Mail && !r.mail_read && pic(r, i) != was); }
  press(r, true, i); CHECK(r.screen == Screen::Island && r.mail_read);
  r = g; press(r, true, i); update(r, none, .05f); CHECK(r.screen == Screen::Island && !r.mail_read);  // it went away
  r = g; press(r, false, i); CHECK(r.screen == Screen::Island && r.tools > 0); r.tool = Tool::Hand; press(r, true, i); press(r, true, i); CHECK(r.screen == Screen::Island && r.heart > 0);  // the row goes first
  r = g; r.card = 1; press(r, true, i); CHECK(r.screen == Screen::Island && r.card == 0); press(r, true, i); CHECK(r.screen == Screen::Mail);
  r = at_pond(); press(r, true, i); CHECK(r.screen == Screen::Island);
  r = g; Input held = i; held.a = true; run(r, held, 2.5f); CHECK(r.screen == Screen::Mail && !r.mail_read);  // one press, one step
  run(r, held, 1); CHECK(r.screen == Screen::Setup && !r.mail_read);  // held on: the settings, as without mail
  r = g; press(r, true, i); r.t += 1; held.a = false; held.b = true; run(r, held, 3.5f); CHECK(r.screen == Screen::Clock);
  r = g; held.a = true; held.b = false; run(r, held, .1f); held.b = true; run(r, held, 3.5f); CHECK(r.screen == Screen::Island && r.l.ship);  // the ship
  // asleep: silent, and still there to read
  Input n = at(23); g = island(); run(g, n, 60); CHECK(g.asleep); g.sound = Sound::None; n.mail = "Hi"; n.unread = 1; run(g, n, 5); CHECK(g.sound == Sound::None && g.heard == 0);
  Input bare = at(23); CHECK(pic(g, n) != pic(g, bare)); press(g, true, n); CHECK(g.screen == Screen::Mail && g.sound == Sound::None);
  // at sea
  i.mail = "Hi"; g = sailing(); run(g, i, 3); CHECK(asking(g) && pic(g, i) == pic(g));  // one bubble at a time
  r = g; CHECK(asking(r)); press(r, true, i); CHECK(r.screen == Screen::Island); press(r, false, i); run(r, i, 3); CHECK(!asking(r) && pic(r, i) != pic(r)); press(r, true, i); CHECK(r.screen == Screen::Mail);
  // at the end of the island the bubble stays in the picture
  g = island(); g.x = g.goal = WORLD - 10; auto with = pic(g, i), without = pic(g); CHECK(with != without);
  for (int y = 0; y < H; y++) CHECK(with[y * W + W - 1] == without[y * W + W - 1]);
}
static void visit() {  // S5.5
  Game g = island(); g.love = g.fun = 50; g.invited = true; auto alone = pic(g); update(g, {}, .05f);
  CHECK(!g.invited && g.guest > 55 && !g.guest_in && std::fabs(std::fabs(g.guest_x - g.x) - 46) < 1); run(g, {}, 5); CHECK(pic(g) != alone);
  CHECK((g.dir > 0) == (g.guest_x > g.x)); run(g, {}, 56); CHECK(g.guest == 0 && g.love < 35 && g.fun < 35 && g.touched && g.heart > 0);
  for (float x : {60.f, 660.f}) { g = island(); g.x = g.goal = x; g.invited = true; update(g, {}, .05f); CHECK(g.guest_x >= 60 && g.guest_x <= WORLD - 60 && std::fabs(g.guest_x - x) > 40); }
  g = island(); g.inside = true; g.x = g.goal = 200; g.invited = true; update(g, {}, .05f); CHECK(g.guest > 0 && g.guest_in);
  Game out = g; out.inside = false; out.x = out.goal = 300; Game no = out; no.guest = 0; out.dir = no.dir = 1; CHECK(pic(out) == pic(no));  // it is indoors
  Game s = g; elapse(s, 60, 12); CHECK(s.guest == 0);
  s = g; go(s, Go::Boat); run(s, {}, 40); CHECK(s.trip > 0 && s.guest == 0);
  g = island(); run(g, at(23), 60); g.invited = true; run(g, at(23), 5); CHECK(g.invited && g.guest == 0); run(g, at(9), 10); CHECK(!g.invited && g.guest > 0);  // it waits for him
  g = sailing(); g.invited = true; run(g, {}, 10); CHECK(g.invited && g.guest == 0);
  g = island(); g.invited = true; update(g, at(23), .05f); CHECK(!g.asleep && g.invited && g.guest == 0);  // not at bedtime
  g = island(); run(g, at(23), 60); CHECK(g.asleep); g.guest = 30; update(g, at(23), .05f); CHECK(g.guest == 0);
}

static bool hear(const std::string &s, Said &o) { return claude_line(s.data(), s.size(), o); }
static void claude() {  // S6.1, S6.2
  Said s;
  CHECK(hear(R"({"total":3,"running":1,"waiting":2,"msg":"say \"hi\"","entries":["a",{"b":[1]}],"tokens":184502,"prompt":{"id":"x","running":9}})", s));
  CHECK(s.beat && s.total == 3 && s.running == 1 && s.waiting == 2 && !*s.cmd);
  CHECK(hear(R"({"total":0,"running":0,"waiting":0})", s) && s.beat && s.total == 0);
  CHECK(hear(R"({"evt":"turn","role":"assistant","content":[{"type":"text","text":"x"}]})", s) && !s.beat && !*s.cmd);
  CHECK(hear(R"({"time":[1775731234,-25200]})", s) && !s.beat);
  CHECK(hear(R"({"running":-4,"total":99999999999999,"waiting":1})", s) && s.running == 0 && s.total == 9999);
  CHECK(hear(R"({"running":1.5,"total":1,"waiting":0})", s) && !s.beat);
  CHECK(!hear(R"({"running":1,"total":1,"waiting":0)", s) && !hear("", s) && !hear("[]", s) && !hear(R"({} {})", s));
  // Answers
  char out[256];
  const Self me{"Claude-1A2B", 87, true, 12, 50000};
  CHECK(hear(R"({"cmd":"status"})", s) && !strcmp(s.cmd, "status"));
  CHECK(claude_answer(s, me, out, sizeof out) == int(strlen(out)) && strstr(out, R"("ack":"status","ok":true)") && strstr(out, R"("name":"Claude-1A2B")") && strstr(out, R"("sec":true)") && strstr(out, R"("pct":87)") && out[strlen(out) - 1] == '\n');
  for (const char *c : {"name", "owner", "unpair"}) {
    CHECK(hear(std::string("{\"cmd\":\"") + c + "\",\"name\":\"D\"}", s) && claude_answer(s, me, out, sizeof out) > 0);
    CHECK(std::string(out) == std::string("{\"ack\":\"") + c + "\",\"ok\":true,\"n\":0}\n");
  }
  for (const char *c : {"char_begin", "permission", "a\\\"b", "averyveryverylongcommand"}) CHECK(hear(std::string("{\"cmd\":\"") + c + "\"}", s) && !claude_answer(s, me, out, sizeof out));
  CHECK(hear(R"({"cmd":"status"})", s) && claude_answer(s, me, out, 20) == 0);
  // Pieces
  static char buf[CLAUDE_LINE];
  Reader r{buf};
  std::vector<std::string> got;
  auto keep = [&](const char *p, size_t n) { got.push_back(std::string(p, n)); };
  r.feed("{\"a\"", 4, keep); r.feed(":1}\n\n{\"b\":2}\n{", 14, keep);
  CHECK(got.size() == 2 && got[0] == "{\"a\":1}" && got[1] == "{\"b\":2}" && r.n == 1);
  const std::string big(CLAUDE_LINE + 5, 'x'), after = "\nok\n";
  r.feed(big.data(), big.size(), keep); CHECK(got.size() == 2);
  r.feed(after.data(), after.size(), keep); CHECK(got.size() == 3 && got[2] == "ok");
  // What it means
  Watch w;
  auto see = [&](int run, int wait, double now, double age = 0) { Said k; k.beat = true; k.total = 2; k.running = run; k.waiting = wait; return follow(w, k, age, now); };
  CHECK(see(0, 0, 0, -1) == Claude::Off && see(0, 0, 1) == Claude::Idle && see(1, 0, 2) == Claude::Working);
  CHECK(see(0, 1, 3) == Claude::Waiting && see(1, 1, 4) == Claude::Waiting);  // it stopped to ask: not done
  CHECK(see(1, 0, 5) == Claude::Working && see(0, 0, 6) == Claude::Done && see(0, 0, 9) == Claude::Done && see(0, 0, 20) == Claude::Idle);
  CHECK(see(2, 0, 21) == Claude::Working && see(1, 0, 22) == Claude::Done && see(1, 0, 40) == Claude::Working);  // one of two
  CHECK(see(0, 0, 41) == Claude::Done && see(0, 1, 42) == Claude::Waiting);  // you come first
  CHECK(see(1, 0, 60) == Claude::Working && see(1, 0, 61, 31) == Claude::Off);  // gone quiet
  CHECK(see(0, 0, 62) == Claude::Idle);  // what it missed is not news
}
static void asked() {  // S6.11: Claude's question first, and a short A listens
  Ask ask = {}; strcpy(ask.id, "req_1"); strcpy(ask.tool, "Bash"); strcpy(ask.hint, "rm -rf build");
  Input in; in.ask = &ask;
  Game g = island(); press(g, true, in); CHECK(g.screen == Screen::Ask && !g.decision && !g.talking);
  auto one = pic(g, in); CHECK(one != pic(island(), {}));
  press(g, true, in); CHECK(!g.decision);  // too soon: a press was not meant for it
  run(g, in, .6f); press(g, true, in); CHECK(g.decision == 1 && !strcmp(g.answered, "req_1") && pic(g, in) != one);
  run(g, in, 2); CHECK(g.screen == Screen::Island); press(g, true, in); CHECK(g.screen == Screen::Island);  // not asked twice
  strcpy(ask.id, "req_2"); g = island(); press(g, true, in); run(g, in, .6f); press(g, false, in); CHECK(g.decision == -1);
  g = island(); press(g, true, in); run(g, in, .6f); strcpy(ask.id, "req_3"); update(g, in, .05f); press(g, true, in); CHECK(!g.decision && !strcmp(g.asking, "req_3"));  // another one came
  run(g, in, .6f); Input later = in; later.c = true; update(g, later, .05f); update(g, in, .05f); CHECK(g.screen == Screen::Island && !g.decision);
  press(g, true, in); CHECK(g.screen == Screen::Ask); run(g, {}, .1f); CHECK(g.screen == Screen::Island);  // answered on the computer
  ask.cut = true; g = island(); press(g, true, in); auto cut = pic(g, in); ask.cut = false; CHECK(pic(g, in) != cut);
  // voice
  g = island(); press(g, true); CHECK(g.talking && g.talk_dirty && g.tools == 0);
  press(g, true); CHECK(!g.talking);  // again: done
  press(g, true); run(g, {}, 4); CHECK(g.talking); run(g, {}, 2); CHECK(!g.talking);
  g = island(); press(g, false); CHECK(g.tools > 0 && !g.talking); press(g, true); CHECK(!g.talking);  // in the row A picks
  g = island(); Input a; a.a = true; run(g, a, 1); run(g, {}, .1f); CHECK(!g.talking);  // held: not a tap
}
static void buddy() {  // S6.10: the whole protocol
  Said s;
  CHECK(hear(R"({"total":2,"running":1,"waiting":1,"msg":"approve: Bash","entries":["10:42 git push","10:41 ran tests"],"tokens":184502,"tokens_today":31200,"prompt":{"id":"req_abc","tool":"Bash","hint":"rm -rf /tmp/x"}})", s) && s.beat);
  CHECK(!strcmp(s.ask.id, "req_abc") && !strcmp(s.ask.tool, "Bash") && !strcmp(s.ask.hint, "rm -rf /tmp/x") && !s.ask.cut);
  CHECK(!strcmp(s.msg, "approve: Bash") && s.lines == 2 && !strcmp(s.entries[0], "10:42 git push") && !strcmp(s.entries[1], "10:41 ran tests") && s.tokens == 184502 && s.today == 31200);
  CHECK(hear(R"({"total":1,"running":1,"waiting":0,"entries":[]})", s) && !*s.ask.id && !s.lines && !s.tokens);
  CHECK(hear(std::string(R"({"total":1,"running":0,"waiting":1,"prompt":{"id":"a","tool":"Bash","hint":")") + std::string(400, 'x') + R"("}})", s) && s.ask.cut && strlen(s.ask.hint) == sizeof s.ask.hint - 1);
  CHECK(hear(std::string(R"({"total":1,"running":0,"waiting":1,"prompt":{"id":")") + std::string(100, 'i') + R"(","tool":"Bash"}})", s) && !*s.ask.id);  // an id cut short answers nobody
  CHECK(hear(R"({"total":1,"running":0,"waiting":1,"prompt":{"id":"a\"b","tool":"Bash"}})", s) && !*s.ask.id);
  CHECK(hear(R"({"time":[1775731234,-25200]})", s) && !s.beat && s.time == 1775731234 && s.tz == -25200);
  CHECK(hear(R"({"cmd":"owner","name":"Ada \"the\" first"})", s) && !strcmp(s.name, "Ada the first"));
  char out[384];
  Self me{"Claude-1A2B", 87, true, 12, 50000};
  me.mv = 4012; me.appr = 3; me.deny = 1; me.lvl = 2; me.owner = "Ada";
  CHECK(hear(R"({"cmd":"status"})", s) && claude_answer(s, me, out, sizeof out) > 0);
  for (const char *k : {R"("owner":"Ada")", R"("bat":{"pct":87,"mV":4012,"mA":0,"usb":true})", R"("sys":{"up":12,"heap":50000})", R"("stats":{"appr":3,"deny":1,"vel":0,"nap":0,"lvl":2})"}) CHECK(strstr(out, k));
  CHECK(claude_decide("req_abc", true, out, sizeof out) > 0 && std::string(out) == "{\"cmd\":\"permission\",\"id\":\"req_abc\",\"decision\":\"once\"}\n");
  CHECK(claude_decide("req_abc", false, out, sizeof out) > 0 && strstr(out, R"("decision":"deny")"));
  CHECK(!claude_decide("", true, out, sizeof out) && !claude_decide("a", true, out, 10));
}

// S6.13: the character the Claude app sends, and the screen that shows it
struct RamFlash : Flash {  // like the real one: a write only clears bits
  std::vector<uint8_t> m = std::vector<uint8_t>(0x80000, 0);
  uint32_t size() const override { return uint32_t(m.size()); }
  bool erase(uint32_t at) override { if (at % SECTOR || at + SECTOR > m.size()) return false; memset(&m[at], 0xff, SECTOR); return true; }
  bool write(uint32_t at, const void *p, uint32_t n) override { if (at + n > m.size()) return false; for (uint32_t i = 0; i < n; i++) m[at + i] &= ((const uint8_t *)p)[i]; return true; }
  bool read(uint32_t at, void *p, uint32_t n) override { if (at + n > m.size()) return false; memcpy(p, &m[at], n); return true; }
};
struct TestGif {  // a writer for the reader to be tried on
  std::vector<uint8_t> b;
  int w, h;
  void word(int v) { b.push_back(uint8_t(v)); b.push_back(uint8_t(v >> 8)); }
  TestGif(int w, int h) : w(w), h(h) {
    for (char c : std::string("GIF89a")) b.push_back(uint8_t(c));
    word(w); word(h);
    b.push_back(0xF7); b.push_back(0); b.push_back(0);
    for (int i = 0; i < 256; i++) { b.push_back(uint8_t(i)); b.push_back(uint8_t(i)); b.push_back(uint8_t(i)); }
  }
  void frame(const std::vector<uint8_t> &px, int x, int y, int fw, int fh, int cs, int clear = -1, int dispose = 1) {
    b.insert(b.end(), {0x21, 0xF9, 4, uint8_t(dispose << 2 | (clear >= 0))}); word(cs); b.push_back(uint8_t(clear < 0 ? 0 : clear)); b.push_back(0);
    b.push_back(0x2C); word(x); word(y); word(fw); word(fh); b.push_back(0); b.push_back(8);
    std::vector<uint8_t> out;
    uint32_t hold = 0; int held = 0, width = 9, next = 258;
    auto emit = [&](int code) { hold |= uint32_t(code) << held; held += width; while (held >= 8) out.push_back(uint8_t(hold)), hold >>= 8, held -= 8; };
    std::map<int, int> dict;
    emit(256);
    int prefix = px[0];
    for (size_t i = 1; i < px.size(); i++) {
      auto it = dict.find(prefix << 8 | px[i]);
      if (it != dict.end()) { prefix = it->second; continue; }
      emit(prefix);
      dict[prefix << 8 | px[i]] = next;
      if (next == 1 << width && width < 12) width++;
      if (++next == 4096) { emit(256); dict.clear(); width = 9; next = 258; }
      prefix = px[i];
    }
    emit(prefix);
    if (next == 1 << width && width < 12) width++;
    emit(257);
    if (held) out.push_back(uint8_t(hold));
    for (size_t i = 0; i < out.size(); i += 255) {
      const size_t n = std::min<size_t>(255, out.size() - i);
      b.push_back(uint8_t(n)); b.insert(b.end(), out.begin() + i, out.begin() + i + n);
    }
    b.push_back(0);
  }
  std::string done() { b.push_back(0x3B); return std::string(b.begin(), b.end()); }
};
static uint16_t grey(int v) { return draw::C(uint32_t(v) << 16 | v << 8 | v); }
static std::string solid(int v, int cs = 10) { TestGif g(4, 4); g.frame(std::vector<uint8_t>(16, uint8_t(v)), 0, 0, 4, 4, cs); return g.done(); }
static std::string base64(const std::string &s) {
  static const char *const A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string o; uint32_t v = 0; int bits = 0;
  for (unsigned char c : s) { v = v << 8 | c; bits += 8; while (bits >= 6) bits -= 6, o += A[v >> bits & 63]; }
  if (bits) o += A[v << (6 - bits) & 63];
  while (o.size() % 4) o += '=';
  return o;
}
static std::string say_line(Pack &p, const std::string &l) { char out[128]; const int n = p.line(l.data(), l.size(), out, sizeof out); return std::string(out, n); }
static bool ok(const std::string &r) { return r.find("\"ok\":true") != std::string::npos; }
static bool send_file(Pack &p, const std::string &name, const std::string &body) {
  if (!ok(say_line(p, "{\"cmd\":\"file\",\"path\":\"" + name + "\",\"size\":" + std::to_string(body.size()) + "}"))) return false;
  for (size_t i = 0; i < body.size(); i += 300) {
    const std::string r = say_line(p, "{\"cmd\":\"chunk\",\"d\":\"" + base64(body.substr(i, 300)) + "\"}");
    if (r != "{\"ack\":\"chunk\",\"ok\":true,\"n\":" + std::to_string(std::min(body.size(), i + 300)) + "}\n") return false;
  }
  return say_line(p, "{\"cmd\":\"file_end\"}") == "{\"ack\":\"file_end\",\"ok\":true,\"n\":" + std::to_string(body.size()) + "}\n";
}
static bool send_pack(Pack &p, const std::string &manifest, const std::vector<std::pair<std::string, std::string>> &files) {
  if (say_line(p, "{\"cmd\":\"char_begin\",\"name\":\"bufo\",\"total\":5000}") != "{\"ack\":\"char_begin\",\"ok\":true,\"n\":0}\n") return false;
  if (!send_file(p, "manifest.json", manifest)) return false;
  for (auto &f : files) if (!send_file(p, f.first, f.second)) return false;
  return ok(say_line(p, "{\"cmd\":\"char_end\"}"));
}
static const char *const MANIFEST = "{\"name\":\"Bufo\",\"colors\":{\"body\":\"#6B8E23\",\"bg\":\"#000000\",\"text\":\"#FFFFFF\",\"textDim\":\"#808080\",\"ink\":\"#000000\"},"
    "\"states\":{\"idle\":[\"a.gif\",\"gone.gif\",\"b.gif\"],\"busy\":\"b.gif\"}}";

static void gifs() {
  std::vector<uint8_t> noise(160 * 120);  // enough to fill the table more than once
  uint32_t r = 7;
  for (auto &v : noise) r = r * 1103515245 + 12345, v = uint8_t(r >> 16 & ((r & 1) ? 255 : 3));
  TestGif w(160, 120);
  w.frame(noise, 0, 0, 160, 120, 5);
  w.frame({200, 9, 9, 200}, 1, 1, 2, 2, 20, 9, 2);  // see-through in the middle, cleared after
  w.frame({50}, 0, 0, 1, 1, 0);
  const std::string s = w.done();
  std::unique_ptr<Gif> g(new Gif);
  CHECK(g->open((const uint8_t *)s.data(), s.size(), 0x1234) && g->w == 160 && g->h == 120);
  std::vector<uint16_t> c(160 * 120, 0x1234);
  int ms = 0;
  CHECK(g->frame(c.data(), ms) && ms == 50);
  bool same = true;
  for (size_t i = 0; i < noise.size(); i++) same &= c[i] == grey(noise[i]);
  CHECK(same);
  CHECK(g->frame(c.data(), ms) && ms == 200 && c[161] == grey(200) && c[162] == grey(noise[162]) && c[2 * 160 + 2] == grey(200));
  CHECK(g->frame(c.data(), ms) && ms == 100 && c[161] == 0x1234 && c[0] == grey(50));
  CHECK(!g->frame(c.data(), ms));
  g->rewind();
  CHECK(g->frame(c.data(), ms) && ms == 50);
  // cut short or scrambled: it may fail, it may not crash
  for (size_t n = 0; n < s.size(); n += n < 900 ? 1 : 97) {
    std::string cut = s.substr(0, n);
    if (g->open((const uint8_t *)cut.data(), cut.size(), 0)) { std::vector<uint16_t> k(size_t(g->w) * g->h); for (int i = 0; i < 4 && g->frame(k.data(), ms); i++) {} }
  }
  for (int t = 0; t < 400; t++) {
    std::string bad = s.substr(0, 2000);
    for (int i = 0; i < 6; i++) r = r * 1103515245 + 12345, bad[6 + r % (i < 3 ? 40 : bad.size() - 6)] = char(r >> 20);
    if (g->open((const uint8_t *)bad.data(), bad.size(), 0)) { std::vector<uint16_t> k(size_t(g->w) * g->h); for (int i = 0; i < 4 && g->frame(k.data(), ms); i++) {} }
  }
  CHECK(!g->open((const uint8_t *)"GIF89a\xff\xff\xff\xff\0\0\0", 13, 0));
}

static void folder() {
  std::unique_ptr<RamFlash> f(new RamFlash);
  std::unique_ptr<Pack> p(new Pack(*f));
  std::unique_ptr<PackDir> d(new PackDir);
  CHECK(say_line(*p, "{\"total\":2,\"running\":1,\"msg\":\"x\"}") == "" && say_line(*p, "{\"cmd\":\"status\"}") == "" && say_line(*p, "nonsense") == "");
  CHECK(!p->load(*d));
  CHECK(!ok(say_line(*p, "{\"cmd\":\"chunk\",\"d\":\"aGk=\"}")));
  CHECK(!ok(say_line(*p, "{\"cmd\":\"char_begin\",\"name\":\"x\",\"total\":9000000}")));
  const uint32_t before = p->turn;
  CHECK(send_pack(*p, MANIFEST, {{"a.gif", solid(10)}, {"b.gif", solid(20)}}));
  CHECK(p->turn != before && p->coming < 0 && p->load(*d) && d->count == 3 && !strcmp(d->name, "bufo"));
  std::string back(d->file[2].size, 0);
  f->read(d->file[2].at, &back[0], uint32_t(back.size()));
  CHECK(back == solid(20));
  // a new one wipes the old, and half of one is none
  CHECK(ok(say_line(*p, "{\"cmd\":\"char_begin\",\"name\":\"y\",\"total\":100}")) && p->coming == 0 && !p->load(*d));
  for (const char *bad : {"../x", "a/b", ".hidden", "a\\\\b", "", "a_name_far_too_long_to_be_one_of_them.gif"})
    CHECK(!ok(say_line(*p, std::string("{\"cmd\":\"file\",\"path\":\"") + bad + "\",\"size\":4}")));
  CHECK(ok(say_line(*p, "{\"cmd\":\"file\",\"path\":\"z\",\"size\":2}")));
  CHECK(!ok(say_line(*p, "{\"cmd\":\"chunk\",\"d\":\"" + base64("abc") + "\"}")));
  CHECK(!ok(say_line(*p, "{\"cmd\":\"chunk\",\"d\":\"!!!!\"}")) && !ok(say_line(*p, "{\"cmd\":\"file_end\"}")) && !ok(say_line(*p, "{\"cmd\":\"char_end\"}")) && !p->load(*d));
  p->stop();
  CHECK(p->coming < 0 && !ok(say_line(*p, "{\"cmd\":\"file_end\"}")));

  std::unique_ptr<Character> c(new Character);
  CHECK(send_pack(*p, MANIFEST, {{"a.gif", solid(10)}, {"b.gif", solid(20)}}) && p->load(*d));
  CHECK(character_read(MANIFEST, strlen(MANIFEST), *d, *c) && !c->text && !strcmp(c->name, "Bufo") && c->body == draw::C(0x6B8E23) && c->bg == 0);
  CHECK(c->n[int(Mood::Idle)] == 2 && c->n[int(Mood::Busy)] == 1 && c->n[int(Mood::Sleep)] == 0);
  const std::string words = "{\"mode\":\"text\",\"states\":{\"idle\":{\"frames\":[\"(o_o)\",\"(-_-)\"],\"delay\":100}}}";
  CHECK(character_read(words.data(), words.size(), *d, *c) && c->text && c->delay == 100 && c->n[int(Mood::Idle)] == 2);
  CHECK(!character_read("{}", 2, *d, *c) && !character_read("{\"states\":", 10, *d, *c));

  std::unique_ptr<Player> play(new Player(*f, *p));
  const PackFace *face = &play->tick(Mood::Idle, .05f);
  CHECK(face->px && face->w == 4 && face->px[0] == grey(10) && face->coming < 0);
  for (int i = 0; i < 103; i++) face = &play->tick(Mood::Idle, .05f);  // 5 s: the next of them
  CHECK(face->px && face->px[0] == grey(20));
  CHECK(play->tick(Mood::Busy, .05f).px[0] == grey(20));
  CHECK(!play->tick(Mood::Sleep, .05f).px);
  say_line(*p, "{\"cmd\":\"char_begin\",\"name\":\"w\",\"total\":100}");
  CHECK(!play->tick(Mood::Idle, .05f).px && play->tick(Mood::Idle, .05f).coming == 0);
  CHECK(send_pack(*p, words, {}));
  CHECK(!strcmp(play->tick(Mood::Idle, .01f).words, "(o_o)"));
  CHECK(!strcmp(play->tick(Mood::Idle, .1f).words, "(-_-)"));
}

static void claude_screen() {
  Said said; said.beat = true; said.tokens = 49000; strcpy(said.msg, "writing tests");
  Input on = at(12); on.claude = Claude::Idle; on.said = &said;
  Game g = island();
  Go row_of[int(Go::Count)];
  auto has = [&](const Input &in) { const int n = row(g, in, row_of); return std::find(row_of, row_of + n, Go::Buddy) != row_of + n; };
  CHECK(has(on) && !has(at(12)));
  auto open = [&] { g.pick = Go::Buddy; g.going = g.sub = true; g.tools = 3; press(g, true, on); };
  open();
  CHECK(g.screen == Screen::Buddy && buddy_mood(g, on) == Mood::Idle);
  press(g, false, on);
  CHECK(g.screen == Screen::Island);
  open();
  on.shake = true; run(g, on, .1f); on.shake = false;
  CHECK(buddy_mood(g, on) == Mood::Dizzy);
  run(g, on, 3);
  said.tokens = 51000; run(g, on, .1f);
  CHECK(buddy_mood(g, on) == Mood::Celebrate);
  run(g, on, 4);
  said.running = 1;
  CHECK(buddy_mood(g, on) == Mood::Busy);
  said.running = 0;
  Ask ask = {}; strcpy(ask.id, "req_9"); strcpy(ask.tool, "Bash");
  on.ask = &ask;
  CHECK(buddy_mood(g, on) == Mood::Attention);
  press(g, true, on);  // A: his question first
  CHECK(g.screen == Screen::Ask);
  run(g, on, .6f); press(g, true, on);
  CHECK(g.decision == 1);
  run(g, on, 1.5f);
  CHECK(g.screen == Screen::Buddy);
  on.ask = nullptr;
  CHECK(buddy_mood(g, on) == Mood::Heart);
  CHECK(buddy_mood(g, at(12)) == Mood::Sleep);
}
static void colleague() {  // S6.4 to S6.8
  auto under = [](std::vector<uint16_t> v) { for (int y = 0; y < 16; y++) for (int x = W - 35; x < W; x++) v[y * W + x] = 0; return v; };  // all but the corner mark
  auto with = [](Claude k, int hour = 12) { Input i = at(hour); i.claude = k; return i; };
  auto count = [](Game &g, Input i, float s, Sound want) { int n = 0; for (float t = 0; t < s; t += .05f) { g.sound = Sound::None; update(g, i, .05f); n += g.sound == want; } return n; };
  // Content, he works along. A want, an errand or his bed come first
  Game g = island(); run(g, with(Claude::Working), 1); const float x = g.x; run(g, with(Claude::Working), 9);
  CHECK(g.work && g.x == x && g.front && !g.moving);
  Game h = g; update(h, with(Claude::Idle), .05f); CHECK(!h.work);
  h = g; h.hunger = 70; update(h, with(Claude::Working), .05f); CHECK(!h.work);
  h = g; h.errand = Go::Door; update(h, with(Claude::Working), .05f); CHECK(!h.work); run(h, with(Claude::Working), 30); CHECK(h.inside);
  h = g; update(h, with(Claude::Working, 23), .05f); CHECK(!h.work); run(h, with(Claude::Working, 23), 60); CHECK(h.asleep && !h.work);
  h = g; h.tools = 0; Input c = with(Claude::Working); c.c = true; update(h, c, .05f); CHECK(h.tools > 0);  // the buttons still work
  // It waits for you: he asks once for each time
  g = island(); run(g, {}, 5); g.chat = 1000;
  CHECK(count(g, with(Claude::Waiting), 20, Sound::Ask) == 1); g.chat = 1000;
  CHECK(count(g, with(Claude::Working), 2, Sound::Ask) == 0 && count(g, with(Claude::Waiting), 5, Sound::Ask) == 1);
  // Asleep: a sign, not a sound, nor later
  g = island(); run(g, at(23), 60); CHECK(g.asleep);
  CHECK(count(g, with(Claude::Waiting, 23), 5, Sound::Ask) == 0 && count(g, with(Claude::Done, 23), 5, Sound::Happy) == 0 && g.asleep && g.cheer == 0);
  CHECK(under(pic(g, with(Claude::Done, 23))) == under(pic(g, at(23))));  // asleep only the one that waits for you shows
  CHECK(under(pic(g, with(Claude::Waiting, 23))) != under(pic(g, at(23))) && under(pic(g, with(Claude::Working, 23))) == under(pic(g, at(23))));
  Input post = at(23); post.mail = "x"; post.unread = 1; Input both = post; both.claude = Claude::Waiting; CHECK(pic(g, both) == pic(g, with(Claude::Waiting, 23)));
  // Done: a hop, and gone
  g = island(); run(g, {}, 5); run(g, with(Claude::Working), 3); g.chat = 1000; g.talk = 0;
  g.turn = 0; CHECK(count(g, with(Claude::Done), 1, Sound::Happy) == 1 && g.cheer > 0); run(g, with(Claude::Done), 3); CHECK(g.cheer == 0);
  // Each looks different, at home, outside and at sea
  for (int where = 0; where < 3; where++) {
    g = island(); g.x = where == 1 ? SOFA : 380; g.inside = where == 1; if (where == 2) { g.trip = 300; g.span = 600; g.place = 1; }
    std::vector<std::vector<uint16_t>> all; for (int k = 0; k < 5; k++) { g.work = Claude(k) == Claude::Working && where < 2; all.push_back(under(pic(g, with(Claude(k))))); }
    for (int i = 0; i < 5; i++) for (int j = 0; j < i; j++) CHECK(all[i] != all[j] || (where == 2 && i == 2 && j == 1));
  }
  g = island(); g.trip = 300; g.span = 600; g.place = 1; g.chat = 1000; CHECK(count(g, with(Claude::Waiting), 5, Sound::Ask) == 1 && !g.work);
  // The code to type covers everything, and nothing happens under it
  g = island(); Input p; p.pair = 7; const auto seven = pic(g, p); CHECK(seven != pic(g)); p.pair = 700000; CHECK(seven != pic(g, p)); p.pair = 7;
  g.asleep = true; CHECK(seven == pic(g, p)); g.asleep = false; g.screen = Screen::Mail; CHECK(seven == pic(g, p)); g.screen = Screen::Island;
  h = g; p.a = p.b = true; run(h, p, 5); CHECK(h.screen == Screen::Island && h.tools == g.tools && h.x == g.x);
  // Off unless you say so; what was stored before still reads
  Settings s; CHECK(!s.claude && valid(s) && sizeof s == 256); Form f; CHECK(form("claude=1&bright=2", f) && f.s.claude == 1 && form("bright=2", f) && f.s.claude == 0);
}
static Game aged(float days) { Game g = island(); g.life = days * 86400; g.l.stage = uint8_t(stage(g)); g.seen = 3; g.kept = 255; if (days >= 72) g.form = 1; return g; }
static void walk_in(Game &g, Go what, Input i = {}) { go(g, what, i); CHECK(g.errand == what); for (int k = 0; k < 2000 && g.errand == what; k++) update(g, i, .05f); }
static bool in_row(const Game &g, Go what, Input i = {}) { Go r[int(Go::Count)]; const int n = row(g, i, r); for (int k = 0; k < n; k++) if (r[k] == what) return true; return false; }
static void stages() {
  const float at_day[] = {0, 4, 20, 48, 72, 240};
  for (int s = 1; s < 6; s++) {
    Game g = island(); g.life = at_day[s] * 86400 - 2; g.l.stage = s - 1; g.seen = 3; g.kept = 255; g.form = s == 5; CHECK(stage(g) == s - 1);
    run(g, {}, 1); CHECK(g.party == 0); g.moments = 0; run(g, {}, 3); CHECK(stage(g) == s && g.l.stage == s && g.party > 0 && g.moments & 1 << int(Moment::Grew));
    run(g, {}, 60); CHECK(g.party == 0); CHECK((g.l.ship == 1) == (s == 5));
  }
  Game g = island(); g.life = 73 * 86400; g.l.stage = Teen; g.l.stars = 10; run(g, at(23), 5); CHECK(g.l.stage == Teen);  // not at night
  run(g, {}, 30); CHECK(g.l.stage == Grown && g.l.caps == 1); g.life = 241 * 86400; run(g, {}, 30); CHECK(g.l.caps == 1);
  g = island(); g.life = 73 * 86400; g.l.stage = Teen; g.l.stars = 9; run(g, {}, 30); CHECK(g.l.caps == 0 && g.form);
}
static void school() {
  Game g = aged(10); CHECK(!in_row(g, Go::School)); g = aged(80); CHECK(!in_row(g, Go::School));
  int tops = 0, minus = 0;
  for (int k = 0; k < 60; k++) {
    g = aged(k % 2 ? 25 : 55); g.rng = 1000 + k * 77; CHECK(in_row(g, Go::School)); walk_in(g, Go::School); CHECK(g.scene == Scene::School);
    for (int q = 0; q < 3; q++) {
      CHECK(g.sum == q && g.told == 0 && (g.top == answer(g)) != (g.bottom == answer(g)));
      CHECK(answer(g) >= 1 && answer(g) <= (k % 2 ? 6 : 9) && g.some >= 1 && g.more >= 1 && g.top && g.bottom); if (k % 2) CHECK(!g.minus);
      minus += g.minus; const bool top = g.top == answer(g), wrong = q == 1; tops += top;
      Input i; (top != wrong ? i.b : i.c) = true; update(g, i, .05f); update(g, {}, .05f); CHECK(g.told > 0 && g.good == !wrong); run(g, {}, 2);
    }
    CHECK(g.scene == Scene::None && g.l.stars == 2 && g.x == SCHOOL && !g.inside && g.touched && !in_row(g, Go::School));
  }
  CHECK(tops > 60 && tops < 120 && minus > 20);
  Input next = {}; next.now.d++; CHECK(in_row(g, Go::School, next));
  Input am = at(9); g = aged(25); for (int k = 0; k < 4000 && g.scene == Scene::None; k++) update(g, am, .05f); CHECK(g.scene == Scene::School);  // by himself
  run(g, am, 40); CHECK(g.scene == Scene::None && g.l.lesson); const int had = g.l.stars; run(g, am, 200); CHECK(g.l.stars == had && g.scene == Scene::None);
  g = aged(25); walk_in(g, Go::School); run(g, at(22), .1f); CHECK(g.scene == Scene::None);
  g = aged(25); walk_in(g, Go::School); elapse(g, 60, 12); CHECK(g.scene == Scene::None);
  g = aged(25); g.pick = Go::School; g.going = g.sub = true; g.tools = 3; Input storm; storm.sky = Sky::Storm; press(g, true, storm); CHECK(g.refuse > 0 && g.errand == Go::None);
}
static void ship() {
  Game g = aged(80); CHECK(!in_row(g, Go::Space)); g.l.ship = 1; g.l.caps = 2; g.finds = 7; g.trophies = 3; g.life = 80 * 86400; g.species = 4; g.l.coat = 1; g.l.kid[0] = 9; g.l.kids = 1;
  walk_in(g, Go::Space); CHECK(g.boards > 0); Game keep = g;
  press(g, false); run(g, {}, 1); CHECK(g.boards == 0 && g.scene == Scene::None && g.screen == Screen::Island);  // B: out
  g = keep; run(g, {}, 70); CHECK(g.boards == 0 && g.scene == Scene::None);  // never by itself
  g = keep; run(g, at(22), 1); CHECK(g.boards == 0 && g.scene == Scene::None);
  g = keep; press(g, true); CHECK(g.scene == Scene::Space); run(g, {}, 1); press(g, false); CHECK(g.scene == Scene::None); run(g, {}, 20); CHECK(g.screen == Screen::Island && g.species == 4);
  g = keep; press(g, true); elapse(g, 500, 12); CHECK(g.screen == Screen::Island && g.scene == Scene::None);
  g = keep; press(g, true); run(g, {}, 10);
  CHECK(g.screen == Screen::Eggs && g.life == 0 && g.touched && g.l.nobody && g.l.pasts == 1 && g.l.past[0] == 17 && g.l.house == 3 && home_level(g) == 3 && g.l.caps == 2 && g.finds == 7 && g.trophies == 3 && g.kept == 255 && !g.l.ship);
  update(g, {}, .05f); CHECK(g.eggs == SPECIES + 1 && g.nest[0] == 9 && g.species == 2 && g.l.coat == 1);  // his child's looks first
  uint8_t b[SAVE_SIZE]; int64_t w; Game r; pack(g, 5, b); CHECK(unpack(b, sizeof b, r, w) && r.screen == Screen::Eggs && r.l.pasts == 1 && r.l.heir[0] == 9 && r.finds == 7);
  elapse(r, 90000, 12); CHECK(r.life == 0); run(r, {}, .1f); CHECK(r.nest[0] == 9); press(r, true); run(r, {}, 5); CHECK(r.screen == Screen::Island && r.l.nobody == 0 && r.l.heir[0] == NOBODY && stage(r) == Baby && r.l.house == 3 && r.party == 0);
  pack(r, 5, b); CHECK(unpack(b, sizeof b, g, w) && g.screen == Screen::Island);
  for (int k = 0; k < 10; k++) { g.species = k % 8; g.l.coat = 0; leave(g); } CHECK(g.l.pasts == PAST && g.l.past[7] == 4 && g.l.past[0] == 8);  // the oldest gives way
  Input ab; ab.a = ab.b = true; g = aged(245); g.l.ship = 1; run(g, ab, 4); CHECK(g.l.ship);  // an elder's stays
}
static Input day(int hour) { Input i = at(hour); i.now.d = 5; i.now.mo = 6; i.now.y = 2026; return i; }
static Game schooled(float days, Input i) { Game g = aged(days); g.l.lesson = today(g, i); return g; }
static void until_guest(Game &g, Input i, float most) { for (float t = 0; t < most && g.guest <= 0; t += .05f) { update(g, i, .05f); g.hunger = g.energy = g.fun = g.love = 30; g.lonely = 0; } }
static void company() {  // S8.1 to S8.3
  const Input i = day(14); Game g = schooled(25, i); CHECK(friends(g) == 0);
  g.l.lesson = 0; walk_in(g, Go::School, i); run(g, i, 40); CHECK(friends(g) == 1 && g.l.friends[0] / COATS != g.species);  // the first day always brings one
  Kin f = g.l.friends[0]; g.visitor = 1; g.goal = g.x; bool came = false; for (int k = 0; k < 60 && !came; k++) { g.guest = 0; g.visitor = 1; until_guest(g, i, 60); came = g.who == f; }
  CHECK(came && g.guest > 50 && g.visitor >= 3600 && g.visitor <= 10800); const int was = g.l.close[0]; g.touched = false;
  run(g, i, 62); CHECK(g.guest == 0 && g.l.close[0] == was + 1 && g.touched && apple_count(g) == 0);
  g.l.close[0] = 3; visit(g, false, f); g.guest = 31; g.hunger = 10; run(g, i, 2); CHECK(apple_count(g) == 2);  // an old friend brings something
  float lo = 1e9, hi = 0; g = schooled(25, i); visit(g, false, 9); for (int k = 0; k < 1100; k++) { update(g, i, .05f); lo = std::fmin(lo, g.guest_x); hi = std::fmax(hi, g.guest_x); } CHECK(hi - lo > 60 && lo >= 30 && hi <= WORLD - 30);  // they run about
  for (int k = 0; k < 40; k++) { g = schooled(25, i); g.rng = 3 + k * 7919; g.visitor = 1; until_guest(g, i, 20); CHECK(!g.by_ship && g.who != NOBODY); }  // nobody of his is in space yet
  // Never more than four, all of another kind
  for (int k = 0; k < 60; k++) { g = schooled(25, i); g.rng = 1 + k * 7919; CHECK(meet(g) / COATS != g.species); }
  g = schooled(25, i); for (int k = 0; k < 9; k++) meet(g); CHECK(friends(g) == 4 && meet(g) == NOBODY);
  for (int a = 0; a < 4; a++) { CHECK(g.l.friends[a] / COATS != g.species); for (int b = 0; b < a; b++) CHECK(g.l.friends[a] / COATS != g.l.friends[b] / COATS); }
  // Not at night, not in a storm, not when he is busy; and the robot still comes
  g = schooled(25, i); g.visitor = 1; run(g, at(23), 30); CHECK(g.guest == 0); Input st = i; st.sky = Sky::Storm; for (int k = 0; k < 9; k++) { g = schooled(25, i); g.rng = 1 + k * 7919; g.visitor = 1; until_guest(g, st, 20); CHECK(g.guest <= 0); }
  g = schooled(25, i); g.invited = true; run(g, i, 1); CHECK(g.guest > 0 && g.who == NOBODY); g.visitor = 1; run(g, i, 5); CHECK(g.who == NOBODY);
  // From space, now and then
  int ship = 0; for (int k = 0; k < 80; k++) { g = schooled(25, i); g.rng = 5 + k * 991; g.l.pasts = 1; g.l.past[0] = 22; g.visitor = 1; g.hunger = g.fun = 30; until_guest(g, i, 20); CHECK(g.guest > 0); if (g.by_ship) { ship++; CHECK(g.who == 22 && !g.inside); } }
  CHECK(ship > 8 && ship < 36);
}
static void parties() {  // S8.4
  const Input i = day(14); Game g = schooled(25, i); CHECK(in_row(g, Go::Party, i)); g.fun = g.love = 50; go(g, Go::Party, i); CHECK(g.party > 15 && g.feast); const float x = g.x;
  run(g, i, 10); CHECK(g.party > 5 && g.x == x); run(g, i, 12); CHECK(g.party == 0 && !g.feast && g.fun < 25 && g.love < 35);
  g = schooled(25, i); go(g, Go::Party, i); press(g, false, i); CHECK(g.party == 0 && !g.feast);  // B: enough
  g = schooled(25, i); go(g, Go::Party, i); elapse(g, 5, 14); CHECK(g.party == 0 && !g.feast);
  Input ny = i; ny.now = {2026, 12, 31, 18, 0}; ny.hour = 17; g = schooled(25, ny); run(g, ny, 3); CHECK(g.party == 0); ny.hour = 19; run(g, ny, 3); CHECK(g.party == 0); ny.hour = 20; run(g, ny, 3); CHECK(g.feast && g.l.year == 2026);
  run(g, ny, 30); CHECK(g.party == 0); run(g, ny, 60); CHECK(g.party == 0); ny.now.y = 2027; run(g, ny, 2); CHECK(g.feast);  // once a year
}
static void songs() {  // S4.11
  Song s;
  CHECK(read_song("x:d=4,o=5,b=120:a4,8p,c#.,d.6,2h", s) && s.count == 5 && s.n[0].hz == 440 && s.n[0].ms == 500 && s.n[1].hz == 0 && s.n[1].ms == 250);
  CHECK(s.n[2].hz == 554 && s.n[2].ms == 750 && s.n[3].hz == 1175 && s.n[3].ms == 750 && s.n[4].hz == 988 && s.n[4].ms == 1000);
  CHECK(read_song(" X : D=8, O=4 , B=60 :\r\n C , E,G, C5\n", s) && s.count == 4 && s.n[0].hz == 523 && s.n[3].hz == 1047 && s.n[0].ms == 500);  // up one octave, all of it
  CHECK(std::fabs(song_length(s) - 2) < .001f && song_hz(s, 0) == 523 && song_hz(s, .495f) == 0 && song_hz(s, .5f) == s.n[1].hz && song_hz(s, 2.1f) == 0 && song_hz(s, -1) == 0);
  CHECK(song_at(s, .1f) == 0 && song_at(s, 1.9f) == 3 && song_at(s, 2.1f) == -1);
  const char *bad[] = {"", "hello", "x:", "x::", "x:d=4", "x:d=3:a,a,a", "x:b=0:a,a", "x:b=99999999999999:a", "x:o=9:a", "x:d=4,b=100:a,j,b", "x::a9,a", "x::5a,a", "x::a a", "x:b=60:p,p,p", "x:b=900:a", "x:b=25,d=1:a,a,a,a,a,a,a,a,a,a", "x:d=:a", "x::\xff\xfe,a", "x::a#", "a=b&c"};
  for (const char *b : bad) { CHECK(!read_song(b, s) && s.count == 0 && song_length(s) == 0); }
  CHECK(!read_song(nullptr, s));
  std::string many = "x:d=32,b=900:"; for (int k = 0; k < NOTES; k++) many += k ? ",a" : "a";
  CHECK(read_song(many.c_str(), s) && s.count == NOTES); CHECK(!read_song((many + ",a").c_str(), s)); CHECK(!read_song((many + std::string(TUNE_TEXT, ' ')).c_str(), s));
  unsigned seed = 7;
  const std::string seedy = "x:d=8,o=5,b=200:e6,d#6,4a.,p,c";
  for (int k = 0; k < 20000; k++) { std::string t = seedy; for (int j = 0; j < 3; j++) { seed = seed * 1103515245 + 12345; t[(seed >> 8) % t.size()] = char(seed >> 20); } if (read_song(t.c_str(), s)) CHECK(s.count > 0 && s.count <= NOTES && song_length(s) <= 90.1f); }
  for (int k = 0; k < FREE_TUNES; k++) { const Song &f = free_tune(k); CHECK(f.count > 20 && song_length(f) > 8 && song_length(f) < 25); for (int j = 0; j < f.count; j++) CHECK(f.n[j].hz == 0 || (f.n[j].hz >= 395 && f.n[j].hz <= 5000)); }
  Input i = day(14); Game g = schooled(55, i);
  for (int k = 0; k < 9; k++) { g.l.hobby[int(Hobby::Guitar)] = uint8_t(k); play(g, Hobby::Guitar); CHECK(g.strum && g.song == &free_tune(k < 3 ? 0 : k < 6 ? k % 2 : k % 3)); }  // he learns
  Song own; CHECK(read_song("mine:d=4,b=60:c,d,e", own)); i.own = &own; g.strum = false; g.hobby_t = 0; go(g, Go::Guitar, i);
  CHECK(g.strum && g.song == &own && g.hobby_t > 2 && g.hobby_t <= 3.5f);
  own.count = 0; play(g, Hobby::Guitar, &own); CHECK(g.song != &own);
}
static void tune_box() {
  char t[TUNE_TEXT]; auto f = [&](const std::string &b) { return form_tune(b.data(), b.size(), t); };
  CHECK(f("ssid=a&place=b") == 0 && !*t); CHECK(f("x=1&tune=") == 1 && !*t); CHECK(f("ssid=a&tune=My+song%3Ad%3D4%2Cb%3D60%3Ac%2Cd&place=b") == 1 && !strcmp(t, "My song:d=4,b=60:c,d"));
  CHECK(f("tune=hello") == -1 && !*t); CHECK(f("tune=%C3%A8%3Ab%3D60%3Ac%2Cd") == -1); CHECK(f("tune=%0") == -1); CHECK(f("tune=a:b=60:c,d" + std::string(600, '+')) == -1); CHECK(f("neptune=1") == 0);
}
static void hobbies() {  // S8.5
  const Input i = day(14), eve = day(20); const Go all[] = {Go::Garden, Go::Kite, Go::Paint, Go::Guitar, Go::Stars, Go::Fly}; const int from[] = {1, 1, 2, 2, 3, 4};
  const float days[] = {1.f, 10, 25, 55, 80, 250};
  for (int s = 0; s < 6; s++) for (int h = 0; h < 6; h++) CHECK(in_row(schooled(days[s], eve), all[h], eve) == (s >= from[h]));
  CHECK(!in_row(schooled(55, i), Go::Stars, i));  // it takes a dark sky
  for (int h = 0; h < 5; h++) {
    Game g = schooled(55, eve); g.fun = 50; const Hobby is = h == 0 ? Hobby::Garden : h == 1 ? Hobby::Kite : h == 2 ? Hobby::Paint : h == 3 ? Hobby::Guitar : Hobby::Stars;
    if (h == 3) go(g, all[h], eve); else walk_in(g, all[h], eve);
    CHECK(g.hobby_t > 11 && g.hobby == is && g.inside == (h == 2)); g.touched = false; CHECK(g.strum == (h == 3)); run(g, eve, 14);
    CHECK(g.hobby_t == 0 && g.l.hobby[int(is)] == 1 && g.fun < 36 && g.touched && g.l.paints == (h == 2));
  }
  Game g = schooled(55, i); g.inside = true; CHECK(!outdoors(g, Go::Party)); g.inside = false; CHECK(outdoors(g, Go::Party));  // a storm spoils only the one outside
  CHECK(knack(g, Hobby::Kite) == 0); g.l.hobby[int(Hobby::Kite)] = 40; CHECK(knack(g, Hobby::Kite) == 2);
  Input st = i; st.sky = Sky::Storm; for (Go w : {Go::Garden, Go::Kite, Go::Fly}) { g = schooled(80, i); go(g, w, st); CHECK(g.refuse > 0 && g.errand == Go::None); }
  g = schooled(80, i); walk_in(g, Go::Kite, i); run(g, st, .2f); CHECK(g.hobby_t == 0);
  g = schooled(80, i); go(g, Go::Guitar, i); use(g, Tool::Ball, i); run(g, i, 1); CHECK(g.hobby_t == 0);  // a ball is better
  g = schooled(55, i); int took = 0; for (int k = 0; k < 24000; k++) { const float was = g.hobby_t; update(g, i, .05f); took += was == 0 && g.hobby_t > 0; g.hunger = g.energy = g.fun = g.love = 30; g.lonely = 0; g.visitor = 9e3; } CHECK(took >= 4 && took < 60);  // by himself
}
static void flying() {  // S8.6
  const Input i = day(14); Game g = schooled(80, i); g.fun = 60; walk_in(g, Go::Fly, i); CHECK(g.scene == Scene::Fly && g.height == 0); const Game start = g;
  run(g, i, 3); CHECK(g.height > .1f); Input up = i, down = i; up.tilt = -.6f; down.tilt = .6f; run(g, up, 5); CHECK(g.height > .95f); run(g, down, 9); CHECK(g.height > 0 && g.height < .1f && g.scene == Scene::Fly);
  float h = g.height; run(g, i, 4); CHECK(std::fabs(g.height - h) < .1f); run(g, i, 14); CHECK(g.scene == Scene::None && g.x == PLANE && !g.inside && g.l.hobby[int(Hobby::Fly)] == 1 && g.fun < 40 && g.touched);
  g = start; for (int k = 0; k < 2000 && g.scene == Scene::Fly; k++) { Input p = i; int n = 0; while (n < FLY_STARS - 1 && star_time(n) < g.scene_t) n++; p.tilt = std::fmax(-1, std::fmin(1, (g.height - star_height(n)) * 6)); update(g, p, .05f); }
  CHECK(g.right == FLY_STARS);  // a good pilot gets them all
  g = start; run(g, i, 5); press(g, false, i); run(g, i, 5); CHECK(g.scene == Scene::None && g.x == PLANE);  // B lands
  g = start; run(g, at(22), .1f); CHECK(g.scene == Scene::None);
  for (float off : {0.f, .3f}) { g = start; g.scene_t = star_time(2) - .1f; g.height = star_height(2) + (star_height(2) > .5f ? -off : off); g.climb = 0; run(g, i, .1f); CHECK((g.got >> 2 & 1) == (off == 0)); }  // flown past is not caught
  g = start; g.l.hobby[int(Hobby::Fly)] = 250; run(g, i, 40); CHECK(g.scene == Scene::None && g.l.hobby[int(Hobby::Fly)] == 250);
}
static Game aloft(int city, float days = 55) {  // half way, at the city he chose
  const Input i = day(14); Game g = schooled(days, i); g.x = g.goal = PLANE - 5; walk_in(g, Go::Trip, i); CHECK(g.trip > 0 && flies(g));
  g.way[0] = CITY + city; g.way[1] = CITY + (city + 1) % CITIES; run(g, i, 5); press(g, false, i); CHECK(g.place == CITY + city);
  while (!in_town(g)) update(g, i, .5f);
  return g;
}
static void trips() {  // S9.1 to S9.3
  const Input i = day(14); const float days[] = {1.f, 10, 25, 55, 80, 250};
  for (int s = 0; s < 6; s++) CHECK(in_row(schooled(days[s], i), Go::Trip, i) == (s >= Teen));
  Game g = schooled(55, i); g.finds = 0xfff; g.x = g.goal = PLANE - 5; walk_in(g, Go::Trip, i); CHECK(g.trip > 595 && g.span == 600 && g.x > PLANE - 2 && g.moments & 1 << int(Moment::Sailed));  // the first is short
  run(g, i, 5); CHECK(asking(g) && g.way[0] >= CITY && g.way[1] >= CITY && g.way[0] < CITY + CITIES && g.way[1] < CITY + CITIES && g.way[0] != g.way[1]);
  { Game d = g; tap(d, i); CHECK(d.place == g.way[1] && !in_town(d)); Game n = g; run(n, i, 200); CHECK(n.place == n.way[0] || n.place == n.way[1]); CHECK(in_town(n)); }  // nobody answers: he still gets there
  for (int c = 0; c < CITIES; c++) {
    g = aloft(c); CHECK(g.l.photo == 0); Game no = g; press(g, true, i); CHECK(g.l.photo == 1 && g.snap > 0 && g.heart == 0);
    g.trip = 2; run(g, i, 3); CHECK(g.trip == 0 && g.x == PLANE && !g.inside && g.card == FINDS + c + 1 && g.l.cities == 1 << c && g.finds == 0 && g.trips == 1 && g.moments & 1 << int(Moment::Found));
    no.trip = 2; run(no, i, 3); CHECK(no.l.cities == 1 << c && no.l.photo == 0);
    uint8_t b[SAVE_SIZE]; int64_t w; Game r; pack(g, 7, b); CHECK(unpack(b, sizeof b, r, w) && r.card == g.card && r.l.photo == 1 && r.l.cities == g.l.cities);
    press(g, true, i); CHECK(g.card == 0);
  }
  g = aloft(3); Game n = g; press(n, true, at(23)); CHECK(n.l.photo == 0 && n.snap == 0);  // he sleeps
  g.trip = g.span * .1f; CHECK(!in_town(g)); press(g, true, i); CHECK(g.l.photo == 0 && g.heart > 0);  // on the way he waves
  g = aloft(3); tap(g, i); CHECK(g.tools > 0); press(g, true, i); CHECK(g.early && !in_town(g)); while (g.trip > 0) update(g, i, .05f); CHECK(g.trip == 0 && g.card == 0 && g.l.cities == 0 && g.x == PLANE);  // home early: nothing
  uint8_t b[SAVE_SIZE]; int64_t w; Game r; g = aloft(5); pack(g, 7, b); CHECK(unpack(b, sizeof b, r, w) && r.place == g.place && r.way[0] == g.way[0] && r.way[1] == g.way[1] && in_town(r));
  elapse(r, 9000, 14); CHECK(r.trip == 0 && r.card == FINDS + 6 && r.l.cities == 32);
  g = schooled(55, i); int seen = 0;  // the new ones first: eight trips, eight cities, a ninth harms nothing
  for (int k = 0; k < 9; k++) {
    g.hunger = g.energy = g.fun = g.love = 30; g.lonely = 0; g.visitor = 9e3; g.card = 0; g.goal = g.x = PLANE - 5; g.inside = false; walk_in(g, Go::Trip, i); CHECK(k == 0 ? g.span == 600 : g.span > 1300 && g.span <= 7200);
    elapse(g, 7300, 14); CHECK(g.trip == 0 && g.card > FINDS && g.card <= FINDS + CITIES); seen |= 1 << (g.card - FINDS - 1); CHECK(g.l.cities == seen);
    int m = 0; for (int c = 0; c < CITIES; c++) m += seen >> c & 1; CHECK(m == std::min(k + 1, CITIES));
  }
  Input st = i; st.sky = Sky::Storm; g = schooled(55, i); go(g, Go::Trip, st); CHECK(g.refuse > 0 && g.errand == Go::None);
}
static void looks() {
  int gold = 0, seen = 0; for (int k = 0; k < 600; k++) { Game g; g.rng = 1 + k * 7919; lay(g); CHECK(g.eggs == SPECIES); for (int i = 0; i < SPECIES; i++) { CHECK(g.nest[i] / COATS == i); gold += g.nest[i] % COATS == GOLDEN; seen |= 1 << g.nest[i] % COATS; } }
  CHECK(seen == 15 && gold > 300 && gold < 500);
}
static void scenery() {  // each new thing can be seen, by day and by night, and nothing is drawn off the picture
  for (int hour : {12, 22}) {
    Input i; i.hour = hour;
    auto differ = [&](Game a, Game b) { return pic(a, i) != pic(b, i); };
    Game g = aged(20); g.x = g.goal = 300; g.l.stage = Grown;
    Game f = g; f.guest = 30; f.guest_x = 346; f.who = 4;
    Game r = f; r.who = NOBODY; CHECK(differ(f, r));  // a friend is not the robot
    r = f; r.who = 9; CHECK(differ(f, r));
    r = f; r.by_ship = true; r.life = f.life = 250 * 86400; CHECK(stage(r) == Elder && differ(f, r));
    r = f; r.guest = 32; f.guest = 32; r.l.friends[0] = 4; r.l.close[0] = 3; CHECK(differ(f, r));  // a present
    Game q = g; q.party = 10; r = q; r.feast = true; CHECK(differ(q, r));
    q = r; q.l.friends[0] = 4; CHECK(differ(q, r));  // they dance too
    Input y = i, z = i; y.now.mo = z.now.mo = 12; y.now.d = 31; z.now.d = 30; y.sky = z.sky = Sky::Rain;  // the wind changes with the date, not in rain. Fireworks, on one night only
    const auto a = pic(r, y), b = pic(r, z);
    int px = 0;
    for (size_t j = 0; j < a.size(); j++) px += a[j] != b[j];
    CHECK((px > 80) == (hour == 22));
    for (int k = 0; k < HOBBIES - 1; k++) { q = g; q.hobby = Hobby(k); q.hobby_t = 6; CHECK(differ(q, g)); r = q; r.hobby_t = 3; CHECK(differ(q, r) == (k != int(Hobby::Kite))); }  // you see it getting done
    q = g; q.hobby = Hobby::Kite; q.hobby_t = 6; Input t = i, u = i; t.tilt = .8f; u.tilt = -.8f; CHECK(pic(q, t) != pic(q, u));
    r = q; q.hunger = 95; CHECK(!differ(q, r));  // he asks for nothing while he plays
    q = g; q.x = GARDEN; r = q; r.l.hobby[int(Hobby::Garden)] = 1; CHECK(differ(q, r)); q = r; q.l.hobby[int(Hobby::Garden)] = 200; CHECK(differ(q, r));
    q = g; q.x = q.goal = PLANE; r = q; r.life = 25 * 86400; q.life = 55 * 86400; if (hour != 22) for (Game *a : {&q, &r}) { int red = 0; for (uint16_t v : pic(*a, i)) red += v == draw::C(0xe8483b); CHECK((red > 100) == (a == &q)); }
    for (float x : {90.f, 340.f, 430.f}) { q = g; q.inside = true; q.x = q.goal = x; r = q; r.l.paints = 4; CHECK(differ(q, r)); if (x > 400) { q.l.paints = 3; CHECK(differ(q, r)); q.l.paints = 2; r.l.paints = 3; CHECK(differ(q, r)); } }
    q = g; q.span = 600; q.trip = 330; q.place = q.way[0] = CITY; q.way[1] = CITY + 1;  // abroad: each city, the photo, the way there and home
    for (int k = 1; k < CITIES; k++) { r = q; r.place = CITY + k; CHECK(differ(q, r)); }
    r = q; r.l.photo = 1; CHECK(differ(q, r) == (hour == 12)); r.snap = .6f; CHECK(differ(q, r));
    q.trip = 500; r = q; r.trip = 440; CHECK(differ(q, r)); r.place = CITY + 1; q.trip = 440; CHECK(differ(q, r)); q.trip = 60; r = q; r.trip = 20; CHECK(differ(q, r));
    q.trip = 580; q.place = NOWHERE; q.way[0] = CITY; q.way[1] = CITY + 1; r = q; r.way[1] = CITY + 2; CHECK(differ(q, r)); r = q; r.way[0] = CITY + 2; CHECK(differ(q, r));
    for (int k = 0; k < CITIES; k++) { q = g; q.card = FINDS + k + 1; r = q; r.l.photo = 1; CHECK(differ(q, r)); q = g; q.inside = true; q.x = q.goal = 330; r = q; r.l.cities = 1 << k; CHECK(differ(q, r)); }
    q = g; q.scene = Scene::Fly; q.scene_t = 5; q.height = .5f; r = q; r.height = .7f; CHECK(differ(q, r)); r = q; r.got = 0xFFFFF; CHECK(differ(q, r)); r = q; r.right = 7; CHECK(differ(q, r)); r = q; r.scene_t = 31; CHECK(differ(q, r));
  }
  std::vector<std::vector<uint16_t>> icons;  // every place to go has its own picture
  for (int k = int(Go::None) + 1; k < int(Go::Count); k++) {
    std::vector<uint16_t> a(W * H);
    draw::Canvas c{a.data()};
    draw::go_icon(c, Go(k), 120, 60);
    CHECK(a != std::vector<uint16_t>(W * H));
    for (auto &b : icons) CHECK(a != b);
    icons.push_back(a);
  }
}
static Game loving(float days, int hour = 14) { Game g = schooled(days, day(hour)); g.l.stars = 0; g.l.friends[0] = 9 % (SPECIES * COATS); g.l.close[0] = FOND; g.species = 0; g.l.coat = 1; g.l.sweet = 9; return g; }
static Game married(float days, int kids = 0) {  // eggs hatched long ago
  Game g = loving(days); g.l.friends[0] = NOBODY; g.l.close[0] = 0; g.l.dates = DATES; g.l.wed = 1; g.l.kids = uint8_t(kids);
  for (int k = 0; k < kids; k++) { g.l.kid[k] = Kin(4 + k); g.l.kid_day[k] = uint16_t(3 + 3 * k); }
  if (kids < KIDS) { if (kids) g.l.kid_day[kids - 1] = uint16_t(days); else g.l.wed = uint16_t(days) + 1; }
  g.young = uint8_t(young(g)); gather(g); return g;
}
static void family_rules() {
  { Game a = married(20), b; a.l.pasts = 2; a.l.past[0] = 250; a.l.past[1] = 5; uint8_t buf[SAVE_SIZE]; int64_t when = 0;  // a star of no known kind
    pack(a, 1, buf); CHECK(unpack(buf, sizeof buf, b, when)); CHECK(b.l.pasts == 2 && b.l.past[0] == 0 && b.l.past[1] == 5); }
  Input i = day(14);
  int shape = 0, coat = 0;
  for (uint32_t seed = 1; seed < 40; seed++) {  // the shape of one, the coat of the other
    Game g = married(20); g.rng = seed * 2654435761u; g.l.wed = 18; g.l.kids = 0; g.l.sweet = 14; const Kin a = kin(g), b = g.l.sweet;
    CHECK(a / COATS != b / COATS && a % COATS != b % COATS); run(g, i, 1); CHECK(g.l.kids == 1);
    const Kin k = g.l.kid[0]; shape += k == a / COATS * COATS + b % COATS; coat += k == b / COATS * COATS + a % COATS;
  }
  CHECK(shape > 5 && coat > 5 && shape + coat == 39);
  Game g = married(20, 1); g.x = g.goal = 100; g.mate_x = g.kid_x[0] = 900; update(g, i, .05f);  // out of sight: with him at once
  CHECK(std::fabs(g.mate_x - g.x) < 60 && std::fabs(g.kid_x[0] - g.x) < 100);
  g = married(20); g.l.kids = 0; g.l.wed = 60000; run(g, i, 1); CHECK(g.l.wed <= 21);  // a broken day in a save
}
static void cut_short() {  // the screen goes dark in the middle
  Input i = day(14);
  for (float lit : {5.f, 30.f, 59.f}) {
    Game g = loving(20); go(g, Go::Date, i); for (int k = 0; k < 400 && g.guest <= 0; k++) update(g, i, .05f);
    CHECK(on_date(g)); run(g, i, lit); elapse(g, 3600, 15); CHECK(g.guest == 0 && g.l.dates == 1);  // it was a date all the same
    g.today++; elapse(g, 86400, 16); CHECK(g.l.dates == 1);  // and only one
  }
  Game g = loving(20); g.l.sweet = NOBODY; g.l.close[0] = 1; visit(g, false, g.l.friends[0]); run(g, i, 4); CHECK(g.guest > 0);
  elapse(g, 600, 15); CHECK(g.l.close[0] == 2);
  visit(g, false, g.l.friends[0]); run(g, i, 4); begin_scene(g, Scene::Fly); CHECK(g.l.close[0] == 3);  // he went flying
  for (Go what : {Go::Fish, Go::Kite}) {  // a stranger who could not come in is not a friend yet
    g = aged(20); for (int k = 0; k < FRIENDS; k++) g.l.friends[k] = NOBODY;
    if (what == Go::Fish) { g.casts = 3; g.x = g.goal = JETTY; } else play(g, Hobby::Kite);
    g.visitor = 0; for (int k = 0; k < 40; k++) company(g, i, .05f); CHECK(friends(g) == 0 && g.guest <= 0);
  }
  i.dated = false;  // the clock was never set: his own days count
  g = loving(20);
  for (int d = 0; d < 3; d++) {
    CHECK(can(g, i, Go::Date)); visit(g, false, g.l.sweet); update(g, i, .05f); elapse(g, 600, 15); CHECK(g.l.dates == d + 1); update(g, i, .05f); CHECK(d == 2 || !can(g, i, Go::Date)); g.life += 86400;
  }
}
static void graduates() {  // S7.4: at the party when he is grown, with ten stars
  Input i = day(14);
  for (int form : {0, 2}) for (int stars : {9, 10}) {  // form 2: he became someone before there was a school
    Game g = aged(71.9f); g.form = uint8_t(form); g.l.stars = uint8_t(stars); g.l.stage = Teen; g.l.caps = 0; g.life = 72.1 * 86400; g.x = g.goal = 300;
    run(g, i, 1); CHECK(g.party > 0 && g.l.caps == (stars >= 10) && g.form); if (form) CHECK(g.form == form);
    Game q = g; q.l.stars = 0; CHECK((pic(g, i) != pic(q, i)) == (stars >= 10));  // the cap on his head
    q = g; q.l.stage = Teen; q.life = 55 * 86400.; Game r = q; r.l.stars = 0; CHECK(pic(q, i) == pic(r, i));  // not before
  }
}
static void family_seen() {
  for (int hour : {12, 22}) {  // the one he loves, and the small ones
    Input i = day(hour); i.sky = Sky::Rain; auto differ = [&](Game a, Game b) { return pic(a, i) != pic(b, i); }; Game q, r; const Game m = [] { Game g = married(20); g.x = g.goal = 300; g.t = 3.3f; gather(g); return g; }();
    q = m; q.l.wed = 0; q.l.dates = 1; CHECK(differ(q, m)); r = q; q.guest = r.guest = 30; q.guest_x = r.guest_x = 346; q.who = 9; r.who = 13; q.l.sweet = 9; CHECK(differ(q, r)); r = q; r.l.sweet = 14; CHECK(differ(q, r));  // a date is no visit
    q = m; q.party = 12; q.feast = true; r = q; r.wedding = true; CHECK(differ(q, r));
    { auto veiled = [&](bool w) { q.wedding = w; const auto p = pic(q, i); q.party = 0; q.wedding = false; return p; }; Game keep = q; const auto w = veiled(true); q = keep; const auto n = veiled(false);
      int face = 0; for (int y = 92; y < 114; y++) for (int x = W / 2 - 42; x < W / 2 - 12; x++) face += w[y * W + x] != n[y * W + x]; CHECK(face > 20); }  // under the arch, beside the face: the veil
    { q = m; q.inside = q.asleep = true; q.x = q.goal = BED; q.l.kids = 1; q.l.kid[0] = 14; q.l.kid_day[0] = 21; r = q; r.l.kid_day[0] = 20; CHECK(differ(q, r)); }  // an egg, then a hatchling, in the basket
    for (int age : {1, 4, 8}) { q = m; q.l.kids = 1; q.l.kid[0] = 14; q.l.kid_day[0] = uint16_t(20 - age); r = q; r.l.kid_day[0]--; CHECK(differ(q, r)); }  // each a size bigger than the last
    for (bool bed : {false, true}) for (bool in : {false, true}) { q = m; q.inside = in; q.asleep = bed; if (in) q.x = q.goal = BED; gather(q); r = q; r.l.sweet = 14; CHECK(differ(q, r)); }
    q = m; q.inside = true; q.x = q.goal = BED - 60; gather(q); q.l.kids = 1; q.l.kid[0] = 14; q.l.kid_day[0] = 20 + 1; CHECK(kid_age(q, 0) == -1); CHECK(differ(q, m)); r = q; r.l.kids = 0; CHECK(differ(q, r)); r = q; r.l.kid[0] = 6; CHECK(differ(q, r));  // the egg
    r = q; r.l.kid_day[0] = 20; CHECK(differ(q, r)); q = r; q.l.kid_day[0] = 5; CHECK(differ(q, r)); r = q; r.l.kid[0] = 6; CHECK(differ(q, r)); q.asleep = r.asleep = true; q.x = r.x = BED; CHECK(differ(q, r));  // grown, asleep
    q = m; q.scene = Scene::Space; q.scene_t = 3.4f; r = q; r.l.sweet = 14; CHECK(differ(q, r)); q = m; q.l.ship = 1; q.x = SHIP; q.boards = 30; r = q; r.l.sweet = 14; CHECK(differ(q, r));
    q = m; q.span = 600; q.way[0] = q.place = CITY; q.way[1] = CITY + 1; q.trip = 330; r = q; r.l.sweet = 14; CHECK(differ(q, r)); r = q; r.l.kids = 1; r.l.kid[0] = 14; r.l.kid_day[0] = 5; CHECK(differ(q, r));
    q.place = NOWHERE; q.trip = 580; r = q; r.l.sweet = 14; CHECK(differ(q, r));
  }
}
static void love() {  // S9.4
  Input i = day(14);
  // A visitor he likes a lot, once he is grown
  for (int k = 0; k < 3; k++) {
    Game g = loving(k == 1 ? 55 : 80); g.l.sweet = NOBODY; g.l.close[0] = k == 2 ? FOND - 2 : FOND - 1;
    visit(g, false, 9); CHECK(g.guest > 0); run(g, i, 61); CHECK(g.guest == 0); CHECK((g.l.sweet == 9) == (k == 0)); CHECK(g.l.dates == 0);
  }
  Game g = loving(80); g.l.sweet = NOBODY; g.l.close[0] = 9; visit(g, false, 9); g.by_ship = true; run(g, i, 61); CHECK(g.l.sweet == NOBODY);  // not a star
  // Three dates on three days, then a wedding
  g = loving(80); CHECK(in_row(g, Go::Date, i)); Game n = g; n.l.sweet = NOBODY; CHECK(!in_row(n, Go::Date, i));
  go(g, Go::Date, i); CHECK(on_date(g)); CHECK(!in_row(g, Go::Date, i));
  float lo = 1e9, hi = 0; for (int k = 0; k < 1100; k++) { update(g, i, .05f); lo = std::fmin(lo, g.guest_x); hi = std::fmax(hi, g.guest_x); } CHECK(hi == lo);  // they do not chase, they sit
  run(g, i, 8); CHECK(g.guest == 0 && g.l.dates == 1 && g.l.sweet == 9 && !in_row(g, Go::Date, i));
  visit(g, false, 9); run(g, i, 61); CHECK(g.l.dates == 1);  // once a day
  i.now.d = 6; CHECK(in_row(g, Go::Date, i)); visit(g, false, 10); run(g, i, 61); CHECK(g.l.dates == 1);  // someone else
  visit(g, false, 9); run(g, i, 61); CHECK(g.l.dates == 2 && !g.l.wed);
  i.now.d = 7; g.hunger = g.energy = g.fun = g.love = 95; g.nap = false; g.asleep = false; run(g, i, 1); go(g, Go::Date, i); CHECK(on_date(g)); run(g, i, 57); CHECK(!g.l.wed && g.party == 0); g.moments = 0; run(g, i, 5);
  CHECK(g.l.wed == 81 && mated(g) && g.party > 10 && g.feast && g.wedding && g.touched && !in_row(g, Go::Date, i));
  CHECK(friends(g) == 0 && std::fabs(g.mate_x - g.x) < 40);  // no visitor any more
  run(g, i, 30); CHECK(g.party == 0); feast(g); CHECK(!g.wedding);
  i.now.d = 8; CHECK(!in_row(g, Go::Date, i));
  for (int k = 0; k < 40; k++) { n = g; n.party = 0; n.rng = 1 + k * 7919; CHECK(meet(n) / COATS != 9 / COATS); }
  // Refused, never lost
  g = loving(80); Input s = i; s.sky = Sky::Storm; go(g, Go::Date, s); CHECK(g.guest == 0 && g.refuse > 0); go(g, Go::Date, at(22)); CHECK(g.guest == 0);
  g = loving(80); go(g, Go::Party, i); go(g, Go::Date, i); CHECK(g.guest == 0 && g.refuse > 0);
  // The third one ends at bedtime: the wedding waits for the morning
  g = loving(80, 22); g.l.dates = DATES; g.x = g.goal = 300; run(g, day(22), 2); CHECK(!g.l.wed); run(g, day(9), 3); CHECK(g.l.wed);
  // She comes more often than the others
  int her = 0; for (int k = 0; k < 60; k++) { g = loving(80); g.l.friends[1] = 14; g.l.friends[2] = 18; g.l.friends[3] = 22; g.rng = 1 + k * 7919; g.visitor = 1; until_guest(g, i, 20); her += g.who == 9; } CHECK(her > 28 && her < 50);
}
static void family() {  // S9.5, S9.6
  const Input i = day(14); Game g = married(14);
  // Side by side, on the island and through the door
  g.x = g.goal = 300; g.mate_x = 420; run(g, i, .05f); CHECK(g.mate_moving); for (int k = 0; k < 400; k++) { g.goal = g.x = 300; g.hunger = g.energy = g.fun = g.love = 10; g.doing = 0; follow(g, .05f); } CHECK(std::fabs(g.mate_x - 300) < 45 && std::fabs(g.mate_x - 300) > 18);
  go(g, Go::Door, i); run(g, i, 6); CHECK(g.inside && std::fabs(g.mate_x - g.x) < 90);
  g = married(14); for (float x : {20.f, 700.f}) { g.x = g.goal = x; gather(g); for (int k = 0; k < 200; k++) follow(g, .05f); CHECK(std::fabs(g.mate_x - x) > 15 && g.mate_x > 10 && g.mate_x < WORLD - 10); }  // room for both at the edge
  g = married(14); g.x = g.goal = 300; g.guest = 30; g.who = 14; g.guest_x = 254; g.mate_x = 272; for (int k = 0; k < 200; k++) follow(g, .05f); CHECK(g.mate_x > 310);  // the visitor has his side
  // An egg two days after the wedding, a child a day later, three at most
  g = married(14); CHECK(g.l.wed == 15); const Game wed = g; g.life += 86400 * 1.5; run(g, i, 1); CHECK(g.l.kids == 0); g.life += 86400 * .6; g.touched = false; run(g, i, 1);
  CHECK(g.l.kids == 1 && g.l.kid_day[0] == 17 && kid_age(g, 0) == -1 && young(g) == 0 && g.touched);
  const Kin k0 = g.l.kid[0]; CHECK((k0 / COATS == g.species && k0 % COATS == 9 % COATS) || (k0 / COATS == 9 / COATS && k0 % COATS == g.l.coat));
  g.life += 86400; g.moments = 0; run(g, i, 1); CHECK(young(g) == 1 && kid_age(g, 0) == 0 && g.moments & 1 << int(Moment::Baby) && g.greet > 0);
  g.greet = 0; g.moments = 0; run(g, i, 2); CHECK(g.moments == 0 && g.greet == 0);  // once
  g = wed; elapse(g, 86400 * 20.f, 14); CHECK(g.l.kids == 3 && young(g) == 3 && g.l.kid_day[0] == 17 && g.l.kid_day[1] == 20 && g.l.kid_day[2] == 23); elapse(g, 86400 * 9.f, 14); CHECK(g.l.kids == 3);
  bool shape[2] = {}; for (int k = 0; k < 30; k++) { g = wed; g.rng = 1 + k * 7919; elapse(g, 86400 * 3.f, 14); shape[g.l.kid[0] / COATS == g.species] = true; } CHECK(shape[0] && shape[1]);
  // They run after him
  g = married(20, 3); for (int k = 0; k < 3; k++) g.kid_x[k] = 200; g.x = g.goal = 330; for (int k = 0; k < 300; k++) follow(g, .05f); for (int k = 0; k < 3; k++) CHECK(std::fabs(g.kid_x[k] - 330) < 90 && g.kid_x[k] != 200);
  // Saved, and safe
  uint8_t b[SAVE_SIZE]; g = married(20, 2); g.l.kid_day[1] = 999; pack(g, 1000, b); Game r; int64_t when; CHECK(unpack(b, SAVE_SIZE, r, when) && mated(r) && r.l.kids == 2 && r.young == 1);
  run(r, i, 1); CHECK(r.l.kid_day[1] <= 21);
  g.l.sweet = 200; g.l.dates = 99; pack(g, 1000, b); CHECK(unpack(b, SAVE_SIZE, r, when) && !mated(r) && !r.l.wed && r.l.dates == 0 && r.l.kids == 0);
  g.l.sweet = 9; pack(g, 1000, b); CHECK(unpack(b, SAVE_SIZE, r, when) && r.l.dates == DATES);
  // They go to space together: the next eggs have the children's looks
  g = married(31, 3); const Life l = g.l; leave(g); CHECK(!mated(g) && g.l.kids == 0 && g.l.sweet == NOBODY && g.l.heir[2] == l.kid[2]);
}
static void save6() {
  Game g = aged(80), r; int64_t w; uint8_t b[SAVE_SIZE]; g.species = 7; g.l.coat = 2; g.l.stars = 12; g.l.friends[1] = 5; g.l.sweet = 8; g.l.kids = 2; g.l.kid[0] = 3; g.l.kid[1] = 4; g.l.kid_day[1] = 15; g.l.hobby[5] = 9; g.l.cities = 0x81; g.l.wed = 14; g.l.year = 2026;
  pack(g, 7, b); CHECK(b[0] == 17 && unpack(b, sizeof b, r, w) && w == 7 && r.species == 7 && !memcmp(&g.l, &r.l, sizeof(Life)));
  b[0] = 5; CHECK(!unpack(b, sizeof b, r, w) && unpack(b, 80, r, w)); CHECK(r.species == 7 && r.form == 1 && r.l.stage == Grown && !r.l.ship && r.l.coat == 0 && r.touched);
  run(r, {}, 20); CHECK(r.party == 0 && r.life > 13 * 86400);  // no party for what he already is
  g.life = 250 * 86400; pack(g, 7, b); b[0] = 5; CHECK(unpack(b, 80, r, w) && r.l.ship == 1);
  for (int k = 0; k < 3000; k++) { pack(g, 7, b); for (size_t i = 80; i < sizeof b; i++) b[i] = uint8_t(rand()); CHECK(unpack(b, sizeof b, r, w));
    CHECK(r.l.coat < COATS && r.l.pasts <= PAST && r.l.kids <= KIDS && r.l.stage <= Elder && (r.l.sweet == NOBODY || r.l.sweet < 32)); pic(r); run(r, {}, .2f); pic(r); }
}

static void noticing() {  // when all is well he plays to you
  Game g = island(); g.greet = g.smile = 0; int seen[16] = {}, twice = 0; Aside was = Aside::None;
  for (int k = 0; k < 20 * 1200; k++) { const Aside b = g.aside; g.hunger = g.energy = g.fun = g.love = 5; g.guest = 0; update(g, {}, .05f); if (g.aside != b && g.aside != Aside::None) { seen[int(g.aside)]++; twice += g.aside == was; was = g.aside; } }
  int kinds = 0, all = 0; for (int k = 1; k <= int(Aside::Sneeze); k++) { kinds += seen[k] > 0; all += seen[k]; } CHECK(kinds >= 4 && all > 8 && twice == 0 && seen[int(Aside::Camera)] >= 1);
  g = island(); g.aside = Aside::Wave; g.aside_t = 3; press(g, true); CHECK(g.aside == Aside::None);  // you come first
  g = island(); g.hunger = 90; g.notice = 0; run(g, {}, 2); CHECK(g.aside == Aside::None);
  g = island(); g.x = g.goal = WORLD - 200; Input down; down.tilt = 1; bool dizzy = false; for (int k = 0; k < 200; k++) { update(g, down, .05f); dizzy |= g.aside == Aside::Dizzy; } CHECK(dizzy);
}
static void hold_b(Game &g, float s, Input i = {}) { i.b = true; run(g, i, s); i.b = false; update(g, i, .05f); }
static void polaroid() {
  Game g = island(); hold_b(g, .2f); CHECK(g.shot == Snap::None && g.tools > 0);  // short: as ever
  g = island(); hold_b(g, 1); CHECK(g.shot == Snap::You && g.tools == 0 && g.hold_b < 0 && g.screen == Screen::Island);
  g = island(); hold_b(g, 3.5f); CHECK(g.shot == Snap::None && g.screen == Screen::Clock);
  press(g, true); g.screen = Screen::Island; run(g, {}, .2f); CHECK(g.shot == Snap::None);
  g = island(); Input both; both.b = true; run(g, both, 1); both.a = true; run(g, both, .2f); run(g, {}, .2f); CHECK(g.shot == Snap::None);  // the ship, not a picture
  g = at_pond(); until_bite(g); hold_b(g, 1); CHECK(g.shot == Snap::You && fishing(g));
  g = island(); g.aside = Aside::Camera; g.aside_t = 3; g.shoot = 1.5f; run(g, {}, 2); CHECK(g.shot == Snap::Him); const Game p = pose(g); CHECK(p.tools == 0 && p.aside == Aside::Selfie);
  // The album
  Input i; g = island(); CHECK(!in_row(g, Go::Album, i)); i.photos = 3; CHECK(in_row(g, Go::Album, i)); go(g, Go::Album, i); CHECK(g.screen == Screen::Album && g.page == 0);
  pic(g, i); press(g, true, i); CHECK(g.page == 1); press(g, false, i); press(g, false, i); CHECK(g.page == 2); press(g, true, i); CHECK(g.page == 0); tap(g, i); CHECK(g.screen == Screen::Island);
  g.asleep = true; go(g, Go::Album, i); CHECK(g.screen == Screen::Album); i.photos = 0; update(g, i, .05f); CHECK(g.screen == Screen::Island);
  // The slots
  Shot s[4] = {}; CHECK(shot_count(s, 4) == 0 && shot_slot(s, 4, Snap::Him) == 0 && shot_nth(s, 4, 0) == -1);
  for (int k = 0; k < 4; k++) { s[k].seq = shot_next(s, 4); s[k].who = uint8_t(k == 2 ? Snap::Him : Snap::You); seal(s[k]); }
  CHECK(shot_count(s, 4) == 4 && shot_nth(s, 4, 0) == 3 && shot_nth(s, 4, 3) == 0 && shot_nth(s, 4, 4) == -1);
  CHECK(shot_slot(s, 4, Snap::You) == 2 && shot_slot(s, 4, Snap::Him) == 2);  // his go first
  s[2].who = uint8_t(Snap::You); seal(s[2]); CHECK(shot_slot(s, 4, Snap::You) == 0 && shot_slot(s, 4, Snap::Him) == -1);  // yours are safe from him
  s[1].day ^= 1; CHECK(!good(s[1]) && shot_count(s, 4) == 3 && shot_slot(s, 4, Snap::Him) == 1);  // a torn one is an empty slot
  memset(s, 255, sizeof s); CHECK(shot_count(s, 4) == 0);
}

static void camera() {  // close when you touch him, the island when you do not
  Game g = island(); run(g, {}, 10); g.notice = 99; CHECK(g.zoom == 0); const auto far = pic(g);
  press(g, true); run(g, {}, .5f); CHECK(g.zoom == 1 && pic(g) != far); g.notice = 99; run(g, {}, NEAR + 1); CHECK(g.zoom == 0);
  g = island(); run(g, {}, 10); g.notice = 99; tap(g); run(g, {}, .5f); CHECK(g.going && g.zoom == 0);  // where to go: he needs the view
  g = island(); use(g, Tool::Ball); run(g, {}, .6f); CHECK(g.ball.on && g.zoom == 0);
  g = at_pond(); press(g, true); run(g, {}, .5f); CHECK(fishing(g) && g.zoom == 0);
  g = island(); g.inside = true; g.x = g.goal = STOVE; g.doing = 6; run(g, {}, 1); CHECK(g.zoom == 1);  // his hands are busy
  g = island(); press(g, true); run(g, {}, .5f); Input i; i.tilt = 1; run(g, i, .6f); CHECK(g.zoom == 0);
  g = island(); press(g, true); run(g, {}, .5f); g.trip = 100; run(g, {}, .1f); CHECK(g.zoom == 0);
  g = island(); g.near = 8; g.notice = 0; run(g, {}, .1f); CHECK(g.aside == Aside::None);  // his own close-ups wait for ours
  // The point it grows from stays, and all of the picture comes from the picture
  for (float x : {30.f, 360.f, 700.f}) for (float z : {.1f, .5f, 1.f}) { g = island(); g.x = g.goal = x; g.zoom = z; pic(g); for (bool in : {true, false}) { g.inside = in; pic(g); } }
}

static void hub() {  // Sprint 13: what the server hears
  static Diary d; static Tells t; d = {}; t = {};
  Game g = island(); g.news = 0; char out[2 * SAVE_SIZE + 40];
  CHECK(!diary_watch(d, t, g, 1000) && d.count == 0 && news_json(d, 1000, out, sizeof out) == 0);
  react(g, Event::Petted); CHECK(diary_watch(d, t, g, 1000) && g.news == 0 && d.count == 1);
  react(g, Event::Petted); CHECK(!diary_watch(d, t, g, 1100));               // not again so soon
  react(g, Event::Petted); CHECK(diary_watch(d, t, g, 1400) && d.count == 2);
  react(g, Event::Hello); react(g, Event::Bumped); CHECK(!diary_watch(d, t, g, 1500));
  CHECK(news_json(d, 1600, out, sizeof out) > 0);
  CHECK(strstr(out, "\"type\":\"news\",\"n\":1,\"what\":\"petted\"") && strstr(out, "\"ago\":600") && !strstr(out, "\"at\""));
  CHECK(news_json(d, 1600, out, 10) == 0);
  diary_got(d, 99); CHECK(d.count == 2); diary_got(d, 1); CHECK(d.count == 1 && d.e[0].n == 2);
  g.asleep = true; diary_watch(d, t, g, 2000); g.asleep = false; CHECK(diary_watch(d, t, g, 2001) && d.e[d.count - 1].kind == uint8_t(Tale::Woke));
  g.guest = 60; g.who = NOBODY; CHECK(diary_watch(d, t, g, 3000) && d.e[d.count - 1].kind == uint8_t(Tale::Friend));
  g.trip = 100; g.place = CITY + 1; diary_watch(d, t, g, 4000); g.trip = 0; CHECK(diary_watch(d, t, g, 4001));
  news_json(Diary{1, 1, 9, {d.e[d.count - 1]}}, 4001, out, sizeof out); CHECK(strstr(out, "\"what\":\"place\"") && strstr(out, "\"place\":\"rome\""));
  CHECK(valid(d)); for (int k = 0; k < 60; k++) { react(g, Event::Petted); diary_watch(d, t, g, 10000 + k * 400); }
  CHECK(d.count == TALES && valid(d) && d.e[d.count - 1].n == d.next - 1);
  auto kept = [&](Tale k) { for (int i = 0; i < d.count; i++) if (d.e[i].kind == uint8_t(k)) return true; return false; };
  CHECK(kept(Tale::Woke) && kept(Tale::Friend) && kept(Tale::Place));  // a day off: the cuddles make room, not the news
  Diary bad = d; bad.count = TALES + 1; CHECK(!valid(bad)); bad = d; memset(bad.e[0].line, 'x', sizeof bad.e[0].line); CHECK(!valid(bad));

  Settings s; const Stick k{83, "1.1.0", &s, -1};
  g = island(); g.species = 2; CHECK(pet_json(g, k, out, sizeof out) > 0);
  CHECK(strstr(out, "\"type\":\"pet\",\"gen\":0,\"name\":\"Bubble\",\"stage\":\"baby\"") && strstr(out, "\"battery\":83") && strstr(out, "\"doing\":\"out\""));
  CHECK(strstr(out, "\"bright\":2,\"sound\":1,\"sleep\":60,\"claude\":0") && !strstr(out, "cfg_age"));
  CHECK(pet_json(g, {83, "1.1.0", &s, 7}, out, sizeof out) > 0 && strstr(out, "\"cfg_age\":7"));
  CHECK(pet_json(g, k, out, 20) == 0);
  { Game m = g; m.hunger = 70.4f; m.energy = 20; m.fun = 30; m.love = 40; m.lonely = 55; m.bond = 80; CHECK(pet_json(m, k, out, sizeof out) > 0);
    CHECK(strstr(out, "\"hunger\":70,\"tired\":20,\"bored\":30,\"cuddle\":40,\"lonely\":55,\"bond\":80,\"mood\":\"hungry\"")); }
  auto has = [&](const Game &p, Go w) { CHECK(pet_json(p, k, out, sizeof out) > 0); const char *at = strstr(out, "\"has\":"); CHECK(at); return (atol(at + 6) >> int(w)) & 1; };
  CHECK(has(g, Go::Door) && has(g, Go::Party) && !has(g, Go::Garden) && !has(g, Go::Fly));  // S9: what his menu holds
  { Game big = g; big.life = 250 * 86400.0; CHECK(has(big, Go::Garden) && has(big, Go::Fly) && has(big, Go::Stars) && !has(big, Go::School) && !has(big, Go::Space)); big.l.ship = 1; CHECK(has(big, Go::Space)); }
  g.screen = Screen::Eggs; CHECK(pet_json(g, k, out, sizeof out) == 0);

  HubMsg m; auto hear = [&](const char *j) { return read_hub(j, strlen(j), m); };
  CHECK(hear("{\"type\":\"hub\",\"v\":1}") && m.kind == HubMsg::Hello);
  CHECK(hear("{\"type\":\"want\",\"save\":1}") && m.kind == HubMsg::WantSave);
  CHECK(hear("{\"type\":\"want\",\"seq\":70000}") && m.kind == HubMsg::WantShot && m.n == 70000);
  CHECK(hear("{\"type\":\"have\",\"seq\":3}") && m.kind == HubMsg::Have && m.n == 3);
  CHECK(hear("{\"type\":\"got\",\"n\":12}") && m.kind == HubMsg::Got && m.n == 12);
  CHECK(hear("{\"type\":\"set\",\"bright\":3,\"sleep\":30}") && m.kind == HubMsg::Set && m.bright == 3 && m.sleep == 30 && m.sound == -1);
  CHECK(apply_set(m, s) && s.bright == 3 && s.sleep == 30 && s.sound == 1 && !apply_set(m, s));
  CHECK(hear("{\"type\":\"set\",\"bright\":9,\"sleep\":7,\"sound\":5}") && !apply_set(m, s) && s.bright == 3 && s.sleep == 30);
  CHECK(!hear("{\"type\":\"hello\",\"v\":1}") && !hear("{\"type\":\"ping\"}") && !hear("nonsense") && !hear("{\"type\":\"load\",\"data\":\"abc\"}"));
  uint8_t save[SAVE_SIZE]; pack(g, 5, save);
  CHECK(save_json(save, SAVE_SIZE, out, 100) == 0 && save_json(save, SAVE_SIZE, out, sizeof out) > 0);
  std::string load = out; load.replace(load.find("save"), 4, "load");
  CHECK(hear(load.c_str()) && m.kind == HubMsg::Load && m.len == SAVE_SIZE && !memcmp(m.data, save, SAVE_SIZE));

  Shot sh{}; sh.seq = 5; sh.year = 2026; sh.month = 12; sh.day = 30; sh.hour = 14; sh.minute = 3; sh.who = 1; sh.sum = 4000000000u;
  CHECK(shot_json(sh, out, sizeof out) > 0 && strstr(out, "\"type\":\"shot\",\"seq\":5,\"sum\":4000000000,\"year\":2026,\"month\":12,\"day\":30,\"hour\":14,\"minute\":3,\"who\":1"));
  const uint8_t px[3] = {7, 8, 9}; uint8_t chunk[CHUNK_HEAD + 3];
  CHECK(shot_chunk(0x01020304, 1024, px, 3, chunk) == 12 && chunk[0] == 'P' && chunk[1] == 4 && chunk[4] == 1 && chunk[5] == 0 && chunk[6] == 4 && chunk[11] == 9);
}
static void pet_ids() {  // save 7: each pet his own number
  Game g = island(), r; int64_t w; uint8_t b[SAVE_SIZE];
  pack(g, 1, b); uint8_t old[136]; memcpy(old, b, 136); old[0] = 6;
  CHECK(unpack(old, 136, r, w) && r.id == 0);  // from before: he gets one as he goes on
  run(r, {}, 1); CHECK(r.id != 0);
  const uint32_t id = r.id; pack(r, 2, b); Game q; CHECK(unpack(b, SAVE_SIZE, q, w) && q.id == id);
  run(q, {}, 1); CHECK(q.id == id);
}
static void outdoors_hud() {  // S4.20: weather and time where he is, and the line to the server
  Report r; const char *w = R"({"utc_offset_seconds":32400,"current":{"weather_code":71,"temperature_2m":-3.6,"relative_humidity_2m":81},"daily":{"sunrise":["2026-12-30T06:50"],"sunset":["2026-12-30T16:35"]}})";
  CHECK(parse_weather(w, r) && r.temp == -4 && r.hum == 81);
  CHECK(parse_weather(R"({"utc_offset_seconds":0,"current":{"weather_code":0},"daily":{"sunrise":["2026-12-30T06:50"],"sunset":["2026-12-30T16:35"]}})", r) && r.temp == NO_TEMP && r.hum == -1);

  Settings s; CHECK(s.version == 3 && s.weather == 1 && s.clock == 1);
  Settings old; old.version = 1; old.weather = 0xA5; old.clock = 7; strcpy(old.ssid, "home");  // what the padding held
  upgrade(old); CHECK(valid(old) && old.weather == 1 && old.clock == 1 && !strcmp(old.ssid, "home"));
  old.weather = 0; upgrade(old); CHECK(old.weather == 0);  // only once
  Form f; CHECK(form("weather=1&bright=2", f) && f.s.weather && !f.s.clock);
  HubMsg m; const char *j = "{\"type\":\"set\",\"weather\":0,\"clock\":0}"; CHECK(read_hub(j, strlen(j), m) && m.weather == 0 && m.clock == 0);
  s = {}; CHECK(apply_set(m, s) && !s.weather && !s.clock && !apply_set(m, s));
  Game g = island(); g.species = 2; char out[600]; const Stick k{83, "1.1.0", &s, -1};
  CHECK(pet_json(g, k, out, sizeof out) > 0 && strstr(out, "\"weather\":0,\"clock\":0"));

  // S6.18: the town, from the Hub
  { Settings t; strcpy(t.place, "Berlin"); strcpy(t.found, "Berlin, Germany"); t.located = 1; t.rise = 400; t.set = 1100;
    HubMsg w; const char *q = "{\"type\":\"set\",\"town\":\"Lyon\"}"; CHECK(read_hub(q, strlen(q), w) && w.kind == HubMsg::Set && w.has_town);
    CHECK(apply_set(w, t) && !strcmp(t.place, "Lyon") && !t.located && !t.found[0] && !apply_set(w, t));
    q = "{\"type\":\"set\",\"town\":\"\"}"; CHECK(read_hub(q, strlen(q), w) && apply_set(w, t) && !t.place[0] && t.rise == Settings().rise && t.set == Settings().set);
    q = "{\"type\":\"set\",\"bright\":3}"; strcpy(t.place, "Oslo"); CHECK(read_hub(q, strlen(q), w) && !w.has_town && apply_set(w, t) && !strcmp(t.place, "Oslo"));
    q = "{\"type\":\"set\",\"town\":\"a name far too long to be any town that the stick could ever keep in its memory\"}"; CHECK(read_hub(q, strlen(q), w) && !w.has_town);  // too long: left alone
    strcpy(t.place, "S\xc3\xa3o \"Paulo\""); t.located = 0; const Stick kt{83, "1.1.0", &t, -1};
    CHECK(pet_json(g, kt, out, sizeof out) > 0 && strstr(out, "\"town\":\"S\xc3\xa3o \\\"Paulo\\\"\",\"located\":0"));
    // what a fetch learnt must not undo what changed while it was out
    Settings cur; strcpy(cur.place, "Lyon"); cur.bright = 3; Settings got; strcpy(got.place, "Lyon"); got.bright = 1; got.located = 1; got.lat = 45.7f; got.rise = 480; strcpy(got.found, "Lyon, France");
    CHECK(fetched(cur, got) && cur.bright == 3 && cur.located == 1 && cur.rise == 480 && !strcmp(cur.found, "Lyon, France"));
    strcpy(cur.place, "Rome"); cur.located = 0; CHECK(!fetched(cur, got) && !cur.located && !strcmp(cur.place, "Rome")); }
  s = {}; strcpy(s.place, "Berlin"); Input in; in.now = {2026, 12, 30, 14, 5}; in.dated = true;
  const int64_t rtc = seconds({2026, 12, 30, 14, 5});  // the chip: Central European winter time
  Air home{{Sky::Rain, 0, 0, 3600, 7, 90}, rtc - 60}, city{{Sky::Snow, 0, 0, 32400, -4, 81}, rtc - 60};
  Outside o = outside(g, s, in, home, city, 4, rtc);
  CHECK(o.weather && o.sky == Sky::Rain && o.temp == 7 && o.hum == 90 && o.minute == 14 * 60 + 5);
  g.trip = 50; g.span = 100; g.way[0] = g.place = CITY + 4;  // he is in Tokyo
  CHECK(city_of(g) == 4);
  o = outside(g, s, in, home, city, 4, rtc); CHECK(o.weather && o.sky == Sky::Snow && o.temp == -4 && o.minute == 22 * 60 + 5);
  o = outside(g, s, in, home, city, 0, rtc); CHECK(!o.weather && o.minute == -1);  // that was Paris: say nothing
  Air stale = city; stale.at = rtc - 4 * 3600; o = outside(g, s, in, home, stale, 4, rtc); CHECK(!o.weather && o.minute == 22 * 60 + 5);
  s.weather = 0; o = outside(g, s, in, home, city, 4, rtc); CHECK(!o.weather && o.known && o.minute >= 0);  // the sky still follows
  s.weather = 1; s.clock = 0; o = outside(g, s, in, home, city, 4, rtc); CHECK(o.weather && o.minute == -1);
  g.trip = 0; s = {}; o = outside(g, s, in, home, city, 4, rtc); CHECK(!o.weather && o.minute == 14 * 60 + 5);  // no town set
  float lat, lon; city_where(4, lat, lon); CHECK(lat > 35 && lat < 36 && lon > 139 && lon < 140);

  g = island(); Input plain; plain.dated = true; const auto bare = pic(g, plain);
  Input link = plain; link.linked = true; const auto a = pic(g, link); CHECK(a != bare);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (a[y * W + x] != bare[y * W + x]) CHECK(x > W - 24 && y < 20);
  g.shell_pop = 0; const auto b0 = pic(g, plain), a0 = pic(g, link);  // without the coin popup over the corner
  Input claude = plain; claude.claude = Claude::Idle; const auto cl = pic(g, claude); claude.linked = true; const auto both = pic(g, claude);
  CHECK(cl[8 * W + W - 10] != b0[8 * W + W - 10]);   // alone, it takes the corner
  CHECK(both[8 * W + W - 27] != a0[8 * W + W - 27]);    // else it stands beside the server's
  CHECK(both[11 * W + W - 10] == a0[11 * W + W - 10]);  // which stays
  Input air = plain; air.out.known = air.out.weather = true; air.out.temp = -4; air.out.hum = 81; air.out.minute = 845;
  const auto b = pic(g, air); CHECK(b != b0);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (b[y * W + x] != b0[y * W + x]) CHECK(x < 130 && y < 44);
  g.inside = true; CHECK(pic(g, plain) == pic(g, air));  // at home there is no sky to speak of
}
static uint32_t pet_who(Tool t, int item, int want, Quirk no = Quirk::Foodie) {  // a number with this taste
  Game g = island();
  for (g.id = 1; taste(g, t, item) != want || has_quirk(g, no); g.id++) {}
  return g.id;
}
static void menus() {  // S7.1, S7.2
  Game g = island(); press(g, false); CHECK(g.tools > 0 && !g.sub);
  press(g, true); CHECK(g.sub && apple_count(g) == 0);  // opens the row
  auto first = pic(g);
  press(g, false); CHECK(g.item[0] == 1 && g.tool == Tool::Apple && pic(g) != first);
  press(g, true); CHECK(apple_count(g) == 1 && g.apples[0].kind == 1);
  run(g, {}, 4); CHECK(!g.tools); press(g, false); CHECK(!g.sub); press(g, true); CHECK(g.sub && g.item[0] == 1);  // the thing used last
  for (int k = 0; k <= ITEMS[0]; k++) press(g, false);  // once round, past the arrow
  CHECK(g.item[0] == 1);
  // S7.5 a tool's things slide over the row, and the arrow before them slides back
  auto top = [](const std::vector<uint16_t> &p) { return std::vector<uint16_t>(p.begin(), p.begin() + W * 32); };
  g = island(); press(g, false); run(g, {}, .5f); const auto row_of_tools = top(pic(g));
  press(g, true); CHECK(g.sub && g.sweep > 0); const auto half = top(pic(g));
  run(g, {}, .5f); CHECK(g.sweep == 0); const auto things = top(pic(g));
  CHECK(half != things && half != row_of_tools && things != row_of_tools);
  { Game plain = g; plain.sub = false; const auto a = pic(g), b = pic(plain); CHECK(std::equal(a.begin() + W * 32, a.end() - W * 20, b.begin() + W * 32)); }  // one row, not two; the name is below
  for (int k = 0; k < ITEMS[0]; k++) press(g, false);
  CHECK(g.back && g.sub); CHECK(top(pic(g)) != things);
  press(g, true); CHECK(!g.sub && !g.back && g.tools > 0 && g.sweep > 0 && apple_count(g) == 0);
  CHECK(top(pic(g)) != row_of_tools);  // still sliding away
  run(g, {}, .5f); CHECK(top(pic(g)) == row_of_tools);
  press(g, true); CHECK(g.sub && !g.back && g.item[0] == ITEMS[0] - 1);
  press(g, false); CHECK(g.back); run(g, {}, 4); press(g, false); CHECK(!g.sub && !g.back && g.sweep == 0);
  // S7.6 what he says is never under the menu
  for (float zoom : {0.f, 1.f}) for (bool going : {false, true}) {
    g = island(); g.zoom = zoom; g.tools = 3; g.going = going; Game quiet = g; emote(g, Emote::Sweat, "hello"); quiet.emote_t = g.emote_t; quiet.says[0] = 0; quiet.emote = Emote::None;
    Game mute = g; mute.emote_t = 0;
    CHECK(top(pic(g)) == top(pic(mute)) && pic(g) != pic(mute));
  }
  for (int t = 0; t < 3; t++) {  // every thing looks different
    std::vector<std::vector<uint16_t>> seen;
    for (int i = 0; i < ITEMS[t]; i++) {
      g = island(); g.item[t] = uint8_t(i); use(g, Tool(t)); run(g, {}, t ? .5f : .1f); g.tools = g.talk = g.emote_t = 0;
      auto p = pic(g);
      for (auto &o : seen) CHECK(o != p);
      seen.push_back(p);
    }
  }
  for (int i = 1; i < ITEMS[2]; i++) { g = island(); g.fun = 80; g.item[2] = uint8_t(i); use(g, Tool::Ball); CHECK(g.toy_t > 0 && !g.ball.on && g.fun < 70); const float x = g.x; run(g, {}, 2); CHECK(g.x == x); run(g, {}, 8); CHECK(g.toy_t == 0); }
}
static void tastes() {  // S7.3
  for (uint32_t id = 1; id < 200; id++) for (int t = 0; t < 3; t++) {
    Game g; g.id = id; int up = 0, down = 0;
    for (int i = 0; i < ITEMS[t]; i++) { up += taste(g, Tool(t), i) > 0; down += taste(g, Tool(t), i) < 0; }
    CHECK(up == 1 && down == 1);
  }
  for (int i = 0; i < ITEMS[0]; i++) { Game g = island(); CHECK(taste(g, Tool::Apple, i) == 0); }
  auto feed = [](int want) { Game g = island(); g.id = pet_who(Tool::Apple, 2, want); g.item[0] = 2; g.hunger = 60; g.fun = 60; use(g, Tool::Apple); run(g, {}, 4); CHECK(g.fed == 1 && g.hunger < 40); return g.fun; };
  CHECK(feed(1) < feed(0) - 5);
  CHECK(std::fabs(feed(-1) - feed(0)) < 1);
  Game g = island(); g.id = pet_who(Tool::Hand, 1, -1); g.item[1] = 1; g.love = 50; use(g, Tool::Hand); CHECK(g.love >= 49.9f && g.love < 51 && g.heart == 0 && g.emote_t > 0);
}
static void learning() {  // S7.4
  auto praise = [](Tool t, int want) {
    Game g = island(); g.id = pet_who(t, 3 % ITEMS[int(t)], want); g.item[int(t)] = uint8_t(3 % ITEMS[int(t)]);
    g.last = Act::Dance; g.taught = 5; use(g, t); return g;
  };
  for (Tool t : {Tool::Apple, Tool::Hand}) {
    CHECK(praise(t, 0).habit[int(Act::Dance)] == 20);
    CHECK(praise(t, 1).habit[int(Act::Dance)] == 30);
    CHECK(praise(t, -1).habit[int(Act::Dance)] == 0);
  }
  Game g = island(); g.hobby = Hobby::Kite; g.hobby_t = 20; run(g, {}, .1f); use(g, Tool::Hand); CHECK(g.fond[int(Hobby::Kite)] == 20);
  g.tools = 3; g.sub = true; press(g, true); CHECK(g.fond[int(Hobby::Kite)] == 20);  // once each time
  g = island(); g.habit[0] = 50; g.fond[0] = 1;
  elapse(g, 3 * 86400, 12); CHECK(g.habit[0] == 44 && g.fond[0] == 0);
  g = island(); g.habit[0] = 50; g.taught = 5; g.last = Act::Fire; use(g, Tool::Hand);
  elapse(g, 86400, 12); CHECK(g.habit[0] == 50);  // a day with praise costs nothing
  elapse(g, 86400, 12); CHECK(g.habit[0] == 48);
}
static void quirks() {  // S7.5
  int seen[6] = {};
  for (uint32_t id = 1; id < 300; id++) {
    Game g; g.id = id; g.l.stage = Grown; int n = 0;
    for (int q = 0; q < 6; q++) { n += has_quirk(g, Quirk(q)); seen[q] += has_quirk(g, Quirk(q)); }
    CHECK(n == 2 && !(has_quirk(g, Quirk::Bouncy) && has_quirk(g, Quirk::Dawdler)));
    g.l.stage = Baby; n = 0;
    for (int q = 0; q < 6; q++) n += has_quirk(g, Quirk(q));
    CHECK(n == 1);
  }
  for (int q = 0; q < 6; q++) CHECK(seen[q] > 0);
  for (int q = 0; q < 6; q++) { Game g = island(); CHECK(!has_quirk(g, Quirk(q))); }
  auto first = [](Quirk q) { Game g = island(); g.l.stage = Baby; for (g.id = 1; !has_quirk(g, q); g.id++) {} return g; };
  auto far = [](Game g) { g.apples[0] = {g.x + 200, 108, true, false, true}; g.x = g.goal = 100; g.apples[0].x = 500; g.hunger = 90; run(g, {}, 2); return g.x - 100; };
  CHECK(far(first(Quirk::Bouncy)) > far(island()) + 10 && far(first(Quirk::Dawdler)) < far(island()) - 10);
  auto tired = [](Game g) { g.energy = 10; run(g, {}, 100); return g.energy; };
  CHECK(tired(first(Quirk::Sleepyhead)) > tired(island()));
  auto hungry = [](Game g) { g.hunger = 10; run(g, {}, 100); return g.hunger; };
  CHECK(hungry(first(Quirk::Foodie)) > hungry(island()));
}
static void saving_habits() {  // S7.7
  Game g = island(); g.id = 9; g.habit[1] = 40; g.fond[2] = 60; g.item[0] = 4; g.item[2] = 3; g.praised_day = true;
  uint8_t b[SAVE_SIZE]; pack(g, 1000, b); CHECK(b[0] == 17);
  Game h; int64_t when = 0; CHECK(unpack(b, sizeof b, h, when));
  CHECK(h.habit[1] == 40 && h.fond[2] == 60 && h.item[0] == 4 && h.item[2] == 3 && h.praised_day && h.id == 9);
  b[0] = 7; h = Game{}; CHECK(unpack(b, 144, h, when) && h.habit[1] == 40 && h.fond[2] == 0 && h.item[0] == 0);
}
static int days_fed(Game &g, tree::Feed f, int days, int times = 3) {
  for (int d = 0; d < days; d++) { for (int k = 0; k < times; k++) tree::feed(g, f); g.life += 86400; tree::day(g); }
  return g.tree.n;
}
static Game newborn(uint32_t id) { Game g = island(); g.id = id; g.life = 10; g.l.stage = Baby; tree::born(g); return g; }
static int deepest(const Game &g) { int d = 1; for (int i = 0; i < g.tree.n; i++) if (g.tree.twig[i].day()) d = std::max(d, tree::depth(g.tree.twig[i].thing)); return d; }
static void five_numbers() {  // drawn as the egg opens: each makes one part of him and his world his own
  static constexpr Gene ALL_[] = {Gene::Voice, Gene::Tree, Gene::World, Gene::Life, Gene::Manners};
  auto pet = [](uint32_t id) { Game g = island(); g.id = id; g.hunger = g.energy = g.fun = g.love = 0; return g; };
  Game a = pet(0x1234567), b = pet(0x7654321), none = pet(0);
  std::set<uint32_t> drawn;
  for (Gene w : ALL_) {
    CHECK(gene(none, w) == 0 && gene(a, w) == gene(pet(a.id), w) && gene(a, w) != gene(b, w));
    CHECK(gene(a, w) >= 10000 && gene(a, w) <= 99999);
    drawn.insert(gene(a, w));
  }
  CHECK(drawn.size() == 5);
  // his voice
  auto heard = [](Sound s, uint32_t own) { std::vector<int> v; for (float t = 0; t < voice_length(s); t += .01f) v.push_back(voice(s, 0, 0, t, own)); return v; };
  for (Sound s : {Sound::Happy, Sound::Chat, Sound::Dance, Sound::Hello}) {
    CHECK(heard(s, gene(a, Gene::Voice)) != heard(s, gene(b, Gene::Voice)));
    CHECK(heard(s, gene(a, Gene::Voice)) == heard(s, gene(a, Gene::Voice)));
  }
  CHECK(heard(Sound::Snap, gene(a, Gene::Voice)) == heard(Sound::Snap, 0));  // a camera is a camera
  std::set<Sound> first;
  for (int i = 1; i <= 40; i++) { Game g = pet(i * 2654435761u); inner::say(g, Sound::Happy); first.insert(g.sound); }
  CHECK(first.size() == 4);
  // what grows on his tree
  std::set<int> grown;
  for (int i = 1; i <= 40; i++) {
    Game g = pet(i * 2654435761u);
    for (auto f : {tree::Feed::Sofa, tree::Feed::Fire, tree::Feed::School, tree::Feed::Paint, tree::Feed::Garden, tree::Feed::Kite}) tree::feed(g, f);
    int sum = 0; for (int k = 0; k < g.tree.n; k++) if (g.tree.twig[k].thing >= 5) sum += g.tree.twig[k].s;
    grown.insert(sum);
  }
  CHECK(grown.size() > 3);
  // his island
  CHECK(pic(a) != pic(b)); CHECK(pic(a) == pic(pet(a.id)));
  // when things happen
  auto after = [&](uint32_t id, float Game::*what) { Game g = pet(id); g.rng = 99; g.visitor = 1000; g.*what = .01f; g.guest = 0; update(g, {}, .05f); return g.*what; };
  std::set<int> calls, talk;
  for (int i = 1; i <= 12; i++) {
    calls.insert(int(after(i * 2654435761u, &Game::visitor)));
    Game g = pet(i * 2654435761u); g.rng = 99; g.visitor = 1000; g.chat = .01f;
    for (int k = 0; k < 400 && g.chat < 1; k++) g.sound = Sound::None, update(g, {}, .05f);  // the stick takes each sound as it plays it
    CHECK(g.chat > 1); talk.insert(int(g.chat * 10));
  }
  CHECK(calls.size() > 3); CHECK(talk.size() > 3);
  // what he says
  auto words = [&](uint32_t id) { Game g = pet(id); std::string v; for (int i = 0; i < 30; i++) { g.t += .37f; react(g, Event::Fed); v += g.says; v += '/'; } return v; };
  std::set<std::string> ways; for (int i = 1; i <= 12; i++) ways.insert(words(i * 2654435761u)); CHECK(ways.size() > 1); CHECK(words(a.id) == words(a.id));
}
static void born_different() {  // PE1
  std::map<std::string, int> alike; int stuck = 0; const int N = 1000;
  for (int i = 1; i <= N; i++) {
    const Game g = newborn(i * 2654435761u + 7);
    std::string who; int likes = 0, dislikes = 0, wonders = 0;
    for (int k = 5; k < tree::id::Count; k++) {
      const int s = tree::strength(g, k); if (!s || tree::depth(k) < 2) continue;
      int root = k; while (root < tree::TEMPER) root = tree::thing(root).parent;
      if (root == tree::TASTE && tree::depth(k) == 3) { (s > 0 ? likes : dislikes)++; who += std::to_string(s > 0 ? k : -k) + " "; }
      if (root == tree::MIND) { wonders++; who += "w" + std::to_string(k); }
    }
    for (int k = 0; k < 5; k++) { const int v = tree::strength(g, k); who += v > 0 ? '+' : '-'; stuck += v <= -100 || v >= 100; CHECK(tree::find(g, k)); }
    CHECK(likes == 2 && dislikes == 1 && wonders == 1);
    alike[who]++;
    CHECK(g.trait[0] == tree::strength(g, 0));
  }
  int most = 0; for (auto &e : alike) most = std::max(most, e.second);
  CHECK(most < 200 && alike.size() > 500 && stuck == 0);
}
static std::map<int, int> free_time(const Game &from) {  // what he starts when left to himself
  std::map<int, int> n;
  Game rested = from; run(rested, at(15), 10);  // what the calendar had waiting (a party) is over
  for (int k = 0; k < 2000; k++) {
    Game g = rested; g.rng = k * 7919 + 1; g.inside = true; g.x = g.goal = 240; g.wait = 10; g.doing = 0;
    g.hunger = g.fun = g.love = g.energy = 0; g.greet = g.sulk = g.hug = g.dance = g.hobby_t = 0; g.near = g.party = g.guest = g.tools = g.casts = g.lost = g.haul_t = g.stuffed = g.refuse = g.toy_t = g.cheer = 0; g.cross = 0; g.door = 0; g.errand = Go::None; g.aside = Aside::None; g.notice = 100;
    update(g, at(15), .05f);
    const int what = g.errand != Go::None ? 100 + int(g.errand) : g.dance > 0 ? 1 : g.hobby_t > 0 ? 200 + int(g.hobby) : g.cross ? 2
        : g.goal == SOFA ? 3 : g.goal == FIRE ? 4 : g.goal == SHELF ? 5 : g.goal == STOVE ? 6 : 7;
    n[what]++;
  }
  return n;
}
static void shaped_by_you() {  // PE2: same egg, two lives
  Game fished = island(); fished.id = 4242; fished.life = 3 * 86400; fished.l.stage = Pupil; tree::born(fished);
  Game danced = fished;
  for (int day = 0; day < 30; day++) {
    for (Game *g : {&fished, &danced}) {
      g->hunger = g->fun = g->love = g->energy = 0; g->asleep = g->nap = false; g->inside = false; g->door = 0; g->guest = g->party = 0;
      run(*g, at(15), 1);  // the day's own business (a birthday party) happens first
      for (int k = 0; k < 3; k++) {
        g->hunger = g->fun = 0; g->errand = Go::None; g->hobby_t = g->dance = g->sulk = g->hug = 0; g->guest = g->party = 0;  // a birthday must not get in the way
        if (g == &fished) {
          g->x = g->goal = POND - 20; go(*g, Go::Fish, at(15)); run(*g, at(15), 2); CHECK(g->casts == 3);
          until_bite(*g, at(15)); for (int h = 0; h < 3; h++) { run(*g, at(15), .5f); press(*g, true, at(15)); }
          run(*g, at(15), 3); press(*g, false, at(15));
        } else { go(*g, Go::Dance, at(15)); run(*g, at(15), 6); }
      }
      elapse(*g, 86400, 15);
    }
  }
  CHECK(fished.caught >= 60);
  CHECK(tree::strength(fished, tree::id::fishing) > 50 && tree::strength(danced, tree::id::dancing) > 50);
  auto a = free_time(fished), b = free_time(danced);
  int apart = 0; for (int k = 0; k < 300; k++) apart += std::abs(a[k] - b[k]);
  printf("free time apart: %d%%\n", apart / 40);
  CHECK(apart / 2 > 1000);  // more than half of 2000
}
static void fussy() {  // PE3
  Game g = island(); g.id = pet_who(Tool::Apple, 1, -1); g.life = 100; tree::born(g);
  CHECK(tree::strength(g, tree::id::fish) < 0);
  g.hunger = 90; g.news = 0;
  use(g, Tool::Apple); CHECK(g.tool == Tool::Apple);
  for (int k = 0; k < 3; k++) { g.apples[0] = {g.x, 108, true, false, false}; g.apples[0].kind = 1; run(g, {}, 3); }
  CHECK(g.news >> int(Event::Yuck) & 1); CHECK(g.hunger < 30 && g.stuffed == 0 && tree::strength(g, tree::id::fish) < 0 && tree::strength(g, tree::id::food) > 0);
}
static void says_why() {  // PE4
  Game g = newborn(77);
  for (int i = 0; i < g.tree.n; i++) if (g.tree.twig[i].thing >= 5) CHECK(!strcmp(tree::why(g.tree.twig[i]), "born that way") && g.tree.twig[i].day() == 1);
  Game was = g; g.l.stage = Grown; days_fed(g, tree::Feed::Fish, 8);
  int lived = 0;
  for (int i = 0; i < g.tree.n; i++) {
    const tree::Twig &t = g.tree.twig[i];
    if (!t.day() || t.thing < 5 || tree::find(was, t.thing)) continue;
    lived++; CHECK(!strcmp(tree::why(t), "fishing") && t.from() == tree::From::Lived && t.day() >= 1 && t.day() <= 9);
  }
  CHECK(lived >= 3 && !tree::find(g, tree::id::dancing));
}
static void grows_deep() {  // PE6, and it turns slowly
  Game g = newborn(31); g.tree = {};
  days_fed(g, tree::Feed::Fish, 40, 9); CHECK(deepest(g) == 2);  // a baby has branches only
  g.l.stage = Grown; days_fed(g, tree::Feed::Fish, 1, 100); CHECK(tree::find(g, tree::id::patient) && !tree::find(g, tree::id::big_ones));  // one day is not enough
  days_fed(g, tree::Feed::Fish, 6); CHECK(tree::find(g, tree::id::big_ones) && deepest(g) == 4);
  days_fed(g, tree::Feed::None, 300); CHECK(tree::find(g, tree::id::big_ones) && tree::strength(g, tree::id::big_ones) > 0 && tree::strength(g, tree::id::big_ones) <= 5);  // fades, stays
  Game odd = newborn(31); tree::feed(odd, tree::Feed::Drum); tree::feed(odd, tree::Feed::Cake);
  CHECK(std::abs(int(odd.trait[1]) - newborn(31).trait[1]) <= 2);
}
static void full_tree() {
  Game g = newborn(8); g.l.stage = Grown;
  for (int f = int(tree::Feed::Apple); f < int(tree::Feed::Count); f++) days_fed(g, tree::Feed(f), 5);
  CHECK(g.tree.n == tree::CAP);
  for (int k = 0; k < 5; k++) CHECK(tree::find(g, k));
  for (int i = 0; i < g.tree.n; i++) { const int p = tree::thing(g.tree.twig[i].thing).parent; if (g.tree.twig[i].day() && p < tree::TEMPER) CHECK(tree::find(g, p)); }
  uint8_t b[SAVE_SIZE]; pack(g, 3, b); Game q; int64_t w; CHECK(unpack(b, sizeof b, q, w) && !memcmp(&q.tree, &g.tree, sizeof g.tree));
  srand(9); for (int k = 0; k < 2000; k++) { pack(g, 3, b); for (int i = 160; i < int(SAVE_SIZE); i++) b[i] = rand(); CHECK(unpack(b, sizeof b, q, w)); CHECK(q.tree.n <= tree::CAP); for (int i = 0; i < q.tree.n; i++) CHECK(q.tree.twig[i].thing < tree::id::Count); tree::day(q); tree::feed(q, tree::Feed::Fish); }
}
static void tree_travels() {  // what the server draws: the shown twigs, and nothing typed
  Game g = island(); g.id = 77; tree::born(g);
  char out[700]; const int n = tree_json(g, out, sizeof out);
  int shown = 0; for (int i = 0; i < g.tree.n; i++) shown += g.tree.twig[i].day() > 0;
  g.life = 0;  // the night the server files it under says which day of his life it was
  CHECK(n == int(strlen(out)) && !strncmp(out, R"({"type":"tree","id":77,"day":1,"data":")", 38) && n == int(strlen(R"({"type":"tree","id":77,"day":1,"data":""})")) + shown * 8);
  for (int i = 0; i < tree::CAP; i++) g.tree.twig[i] = {uint8_t(i), -100, uint16_t(1 << 14 | 0x3fff)};
  g.tree.n = tree::CAP;
  CHECK(tree_json(g, out, sizeof out) > 0 && strlen(out) < 600);
  CHECK(strstr(out, "009c7fff") && tree_json(g, out, 100) == 0);
  g.life = 20 * 86400; CHECK(tree_json(g, out, sizeof out) > 0 && strstr(out, "\"day\":21,"));
  g.screen = Screen::Eggs; CHECK(tree_json(g, out, sizeof out) == 0);
}
static void garden_tree() {  // in the garden, as many branches as he has
  Game g = island(); g.id = 77; tree::born(g); g.x = g.goal = 290;
  Game bare = g; bare.tree.n = 0; Game more = g;
  for (int i : {tree::id::cooking, tree::id::fishing, tree::id::painting, tree::id::kites, tree::id::flying, tree::id::sums})
    more.tree.twig[more.tree.n++] = {uint8_t(i), 40, uint16_t(1 << 14 | 2)};
  CHECK(tree::boughs(bare) == 0 && tree::boughs(g) >= 7 && tree::boughs(more) == tree::boughs(g) + 6);
  auto apart = [&](const Game &of) { auto a = pic(of), b = pic(bare); int n = 0; for (size_t i = 0; i < a.size(); i++) n += a[i] != b[i]; return n; };
  CHECK(apart(g) > 30 && apart(more) > apart(g) + 20);
}
static void old_saves() {  // PE5
  Game g = island(); g.id = 99; g.life = 20 * 86400; g.l.stage = Grown; g.trait[0] = 40; g.trait[1] = -70; g.trait[2] = 5; g.habit[int(Act::Fire)] = 60; g.fond[int(Hobby::Kite)] = 30;
  g.l.hobby[int(Hobby::Guitar)] = 9; g.l.friends[0] = 4; g.l.close[0] = 5; g.caught = 12;
  uint8_t b[SAVE_SIZE]; pack(g, 3, b); b[0] = 8; Game q; int64_t w; CHECK(unpack(b, 160, q, w) && q.touched);
  CHECK(!memcmp(q.trait, g.trait, 3) && q.habit[int(Act::Fire)] == 60 && q.fond[int(Hobby::Kite)] == 30 && q.l.hobby[int(Hobby::Guitar)] == 9 && q.l.friends[0] == 4 && q.l.close[0] == 5);
  CHECK(tree::strength(q, 0) == 40 && tree::strength(q, 1) == -70 && tree::strength(q, tree::id::fire) == 60 && tree::strength(q, tree::id::kites) == 30 && tree::strength(q, tree::id::guitar) == 45);
  CHECK(tree::find(q, tree::id::fishing) && tree::find(q, tree::id::friends) && tree::find(q, tree::id::places));
  CHECK(!strcmp(tree::why(*tree::find(q, tree::id::fire)), "from before the tree") && tree::find(q, tree::id::fire)->day() == 21);
  const size_t LEN[] = {16, 40, 48, 64, 80, 136, 144, 160, 440, 776};
  for (int v = 1; v <= 10; v++) { pack(g, 3, b); b[0] = v; Game r; CHECK(unpack(b, LEN[v - 1], r, w)); CHECK(r.screen == Screen::Island && tree::find(r, 0)); }
  Game again; pack(q, 4, b); CHECK(b[0] == 17 && unpack(b, sizeof b, again, w) && !memcmp(&again.tree, &q.tree, sizeof q.tree));  // read once
}
static void long_trip_plan() {  // TR1: 7-day trip, each day different, no activity twice in a row, meals at mealtimes, asleep at night
  Game g = island(); g.id = 42; g.life = 80 * 86400; g.l.stage = Grown; tree::born(g);
  Input in; in.hour = 9; in.now.h = 9; in.dated = true;
  CHECK(journey::can_start(g, in));
  CHECK(journey::start(g, in, 0, 7));  // Alps, 7 days
  CHECK(journey::active(g));
  CHECK(journey::at(g, 30 * 60).kind == journey::Transit);  // transit at start
  int prev_act = -1;
  uint32_t day_sig[7] = {};
  int meals_ok = 0, nights_ok = 0;
  for (int d = 0; d < 7; d++) {
    uint32_t sig = 0;
    for (int h = 0; h < 24; h++) {
      // offset from start_hour = 9
      const uint32_t sec = uint32_t(d * 86400 + h * 3600);
      if (sec < 7200 || sec >= 7u * 86400u - 3600u) continue;  // skip transit
      const journey::Moment m = journey::at(g, sec);
      if (pet_night(m.hour)) { CHECK(m.kind == journey::Sleep && m.night); nights_ok++; }  // on holiday he keeps his home bedtime
      else if (m.hour == 7 || m.hour == 8) { CHECK(m.kind == journey::Breakfast); meals_ok++; }
      else if (m.hour == 12 || m.hour == 13) { CHECK(m.kind == journey::Lunch); meals_ok++; }
      else if (m.hour == 18 || m.hour == 19) { CHECK(m.kind == journey::Dinner); meals_ok++; }
      else if (m.hour == 9 || m.hour == 14) {
        if (m.kind == journey::Activity) {
          CHECK(int(m.thing) != prev_act);  // no activity twice in a row
          prev_act = m.thing;
        }
        sig = sig * 31u + uint32_t(m.kind) * 7u + m.thing + uint32_t(m.twist) * 13u;
      }
    }
    day_sig[d] = sig;
  }
  CHECK(meals_ok > 20 && nights_ok > 40);
  int diff = 0;
  for (int i = 0; i < 6; i++) diff += day_sig[i] != day_sig[i + 1];
  CHECK(diff >= 5);  // days differ
}
static void long_trip_offline() {  // TR2: off for 2 days, right place & pictures; TR3: needs >= as good
  Game g = island(); g.id = 55; g.life = 80 * 86400; g.l.stage = Grown; tree::born(g);
  g.hunger = 8; g.energy = 6; g.fun = 10; g.love = 12;
  Input in; in.hour = 9; in.now.h = 9; in.dated = true;
  CHECK(journey::start(g, in, 1, 5));  // Sardinia, 5 days
  elapse(g, 2 * 86400.f, 9);
  CHECK(journey::active(g));
  CHECK(journey::now(g).day == 2);
  CHECK(journey::pic_count(g) >= 6);  // 3-5 pics/day for 2 days
  CHECK(g.hunger <= 8.1f && g.energy <= 6.1f && g.fun <= 10.1f && g.love <= 12.1f);
  // finish the trip
  elapse(g, 3 * 86400.f + 10.f, 9);
  CHECK(!journey::active(g));
  CHECK(g.hunger <= 8.1f && g.energy <= 6.1f && g.fun <= 10.1f && g.love <= 12.1f);  // TR3
  CHECK(g.journey.afterglow == journey::Tan && g.glow_t > 0);
  CHECK((g.journey.souvenirs & (1u << 1)) != 0);
  CHECK((g.journey.dishes & (1u << 1)) != 0);
}
static void long_trip_call_home() {  // TR4: called home on day 2 -> home that evening, 2 days in album
  Game g = island(); g.id = 77; g.life = 80 * 86400; g.l.stage = Grown; tree::born(g);
  Input in; in.hour = 9; in.now.h = 9; in.dated = true;
  CHECK(journey::start(g, in, 2, 7));  // Rome and Pisa, 7 days
  elapse(g, 2 * 86400.f + 2 * 3600.f, 11);  // day 2, 11:00
  CHECK(journey::active(g) && journey::now(g).day == 2);
  CHECK(call_home(g));
  CHECK(journey::active(g));  // still there until evening
  elapse(g, 10 * 3600.f, 21);  // evening passes (20:00 -> home)
  CHECK(!journey::active(g));
  CHECK(journey::pic_count(g) >= 6 && journey::pic_count(g) <= journey::MAX_PICS);
}
static void long_trip_personality() {  // TR5: bold vs calm in same place for 3 days do clearly different things
  auto make = [](int bold, int lively, int cold) {
    Game g = island(); g.id = 101; g.life = 80 * 86400; g.l.stage = Grown; tree::born(g);
    g.trait[0] = int8_t(bold); g.trait[1] = int8_t(lively);
    for (int i = 0; i < g.tree.n; i++) {
      if (g.tree.twig[i].thing == tree::id::bold) g.tree.twig[i].s = int8_t(bold);
      if (g.tree.twig[i].thing == tree::id::lively) g.tree.twig[i].s = int8_t(lively);
    }
    if (cold < 0) g.tree.twig[g.tree.n++] = {tree::id::snow, int8_t(cold), uint16_t(1 << 14 | 5)};
    return g;
  };
  Game bold = make(80, 80, 0), calm = make(-80, -80, 0), chilly = make(-20, -20, -60);
  Input in; in.hour = 9; in.now.h = 9;
  CHECK(journey::start(bold, in, 0, 3));
  CHECK(journey::start(calm, in, 0, 3));
  CHECK(journey::start(chilly, in, 0, 3));
  // Use same seed so only personality differs!
  calm.journey.seed = bold.journey.seed;
  chilly.journey.seed = bold.journey.seed;
  int bold_fast = 0, calm_naps = 0, chilly_sauna = 0, diffs = 0;
  for (int h = 2; h < 70; h++) {
    const journey::Moment mb = journey::at(bold, uint32_t(h * 3600));
    const journey::Moment mc = journey::at(calm, uint32_t(h * 3600));
    const journey::Moment mh = journey::at(chilly, uint32_t(h * 3600));
    if (mb.kind == journey::Activity && mb.thing <= 1) bold_fast++;
    if (mc.kind == journey::Nap) calm_naps++;
    if (mh.kind == journey::Activity && mh.thing == 3) chilly_sauna++;
    if (mb.kind != mc.kind || mb.thing != mc.thing) diffs++;
  }
  CHECK(bold_fast > 0 && calm_naps > 0 && chilly_sauna > 0 && diffs >= 6);
}
static void long_trip_clock_and_photos() {  // TR6: clock chaos, TR7: user photos untouched, rules & save v10
  Game g = island(); g.id = 88; g.life = 80 * 86400; g.l.stage = Grown; tree::born(g);
  Input in; in.hour = 10; in.now.h = 10; in.dated = false;  // clock never set
  CHECK(journey::start(g, in, 0, 99));  // clamped to 7 days
  CHECK(g.journey.days == journey::MAX_DAYS);
  elapse(g, 8 * 86400.f, 10);  // 8 days -> must have ended
  CHECK(!journey::active(g));
  // Cooldown: 7 days between trips
  CHECK(!journey::can_start(g, in));
  elapse(g, 7 * 86400.f, 10);
  CHECK(journey::can_start(g, in));
  // TR7: 48 user polaroids untouched after 3 long trips
  Shot wall[SHOTS] = {};
  for (int i = 0; i < SHOTS; i++) { wall[i].seq = uint32_t(i + 1); wall[i].who = uint8_t(Snap::You); seal(wall[i]); }
  for (int t = 0; t < 3; t++) {
    CHECK(journey::start(g, in, t % journey::PLACES, 7));
    elapse(g, 7 * 86400.f + 10.f, 10);
    CHECK(!journey::active(g));
    CHECK(journey::pic_count(g) == journey::MAX_PICS);
    elapse(g, 7 * 86400.f, 10);
  }
  for (int i = 0; i < SHOTS; i++) CHECK(good(wall[i]) && wall[i].who == uint8_t(Snap::You));
  // Save V10 round-trip
  CHECK(journey::start(g, in, 1, 4));
  journey::choose(g, 1);
  uint8_t buf[SAVE_SIZE]; pack(g, 1234, buf);
  Game q; int64_t w;
  CHECK(unpack(buf, sizeof buf, q, w));
  CHECK(q.journey.active == 1 && q.journey.place == 1 && q.journey.days == 4 && q.journey.choices == g.journey.choices);
  CHECK(journey::pic_count(q) == journey::pic_count(g));
}
static void shop_shells() {  // SH1, SH2, SH3: caps, full pet pays 0, midnight reset, clock back never pays twice, 0..9999 clamp
  Game g = island(); g.id = 42; Input in; in.dated = true; in.now = {12, 0, 15, 6, 2026};
  // SH1: 1000 feeds on a full pet -> 0 shells
  g.hunger = 0; g.love = 0;
  const int before = g.shop.shells;
  for (int i = 0; i < 100; i++) { use(g, Tool::Apple); run(g, in, .1f); }
  CHECK(g.shop.shells == before);  // 0 shells from feeding a full pet
  // Daily cap on Care = 10
  g = island(); g.shop = {}; in.now = {12, 0, 15, 6, 2026};
  int total = 0;
  for (int i = 0; i < 30; i++) total += shop::earn(g, in, shop::Care);
  CHECK(total == 10 && g.shop.shells == 10);
  // SH2: setting clock backwards does NOT reset caps
  in.now = {12, 0, 14, 6, 2026};
  CHECK(shop::earn(g, in, shop::Care) == 0);
  // Next day resets caps
  in.now = {12, 0, 16, 6, 2026};
  CHECK(shop::earn(g, in, shop::Care) == 1);
  // SH3: cap at 9999
  g.shop.shells = 9995;
  CHECK(shop::earn_once(g, shop::Wed, 50) == 4 && g.shop.shells == shop::MAX_SHELLS);
  CHECK(shop::earn_once(g, shop::Wed, 50) == 0);  // once only
}
static void shop_buy_and_wear() {  // SH3, SH4, SH5, SH6, SH7
  Game g = island(); g.id = 42; Input in; in.dated = true; in.now = {12, 0, 15, 6, 2026};
  g.shop.shells = 50;
  // Buy Beanie (20 shells) -> wears at once, balance 30
  CHECK(shop::buy(g, 0) && shop::owns(g, 0) && g.shop.shells == 30 && g.shop.worn[shop::Head] == 0);
  // 10s undo refunds once
  CHECK(shop::buy(g, 0) && !shop::owns(g, 0) && g.shop.shells == 50 && g.shop.worn[shop::Head] == shop::NONE);
  // Re-buy Beanie
  CHECK(shop::buy(g, 0) && g.shop.shells == 30);
  // SH5: Top hat locked until all 4 fish trophies
  g.shop.shells = 200;
  CHECK(!shop::unlocked(g, 6) && !shop::buy(g, 6));
  g.trophies = 15;
  CHECK(shop::unlocked(g, 6) && shop::buy(g, 6) && g.shop.shells == 120);
  // Wardrobe toggle
  CHECK(shop::wear_toggle(g, 6) && g.shop.worn[shop::Head] == shop::NONE);
  CHECK(shop::wear_toggle(g, 6) && g.shop.worn[shop::Head] == 6);
  // SH6: survives Save V11 round-trip and leaving for space
  uint8_t buf[SAVE_SIZE]; pack(g, 55, buf);
  Game q; int64_t w;
  CHECK(unpack(buf, sizeof buf, q, w) && q.shop.shells == 120 && shop::owns(q, 6) && q.shop.worn[shop::Head] == 6);
  leave(q);
  CHECK(q.shop.shells == 120 && shop::owns(q, 6) && q.shop.worn[shop::Head] == 6);
  // SH7: V10 save grants retroactive shells (capped at 200)
  Game old = island(); old.fed = 500; old.trips = 20;
  pack(old, 10, buf); buf[0] = 10;
  Game mig; CHECK(unpack(buf, 776, mig, w) && mig.shop.shells == 200);
  // SH4: every wearable item renders visibly on the pet
  Game base = island(); base.shop = {};
  const auto bare = pic(base);
  for (int i = 0; i < 12; i++) {
    Game wpet = base; wpet.shop.owned = uint64_t(1) << i; wpet.shop.worn[shop::item(i).slot] = uint8_t(i);
    CHECK(pic(wpet) != bare);
  }
}
static void shop_things_and_gifts() {  // Sprint 11 (home/garden/toys/locks) & Sprint 12 (gifts/birthdays/friends)
  Game g = island(); g.life = 80 * 86400; g.l.stage = Grown; g.l.house = 3; g.trophies = 7; g.shop.shells = 500;
  // Sprint 11 locks & ownership
  CHECK(shop::unlocked(g, 12) && shop::unlocked(g, 15) && shop::unlocked(g, 16) && shop::unlocked(g, 17) && shop::unlocked(g, 20));
  CHECK(shop::buy(g, 15) && shop::owns(g, 15));  // Aquarium
  CHECK(shop::buy(g, 17) && shop::owns(g, 17));  // Swing
  // Sprint 12: gift box wrap, shake, open, reaction + sweetheart date boost
  g.trait[0] = 60; g.l.sweet = 4; g.l.dates = 1;
  CHECK(shop::reaction(g, 0) == 2);  // loves it!
  CHECK(shop::give_gift(g, 0) && g.gift_box == 0);
  Input day; day.hour = 12; day.dated = true; day.now = {2026, 6, 15, 12, 0};
  run(g, day, 4.f);  // opens box automatically!
  CHECK(g.gift_box < 0 && shop::owns(g, 0) && g.shop.worn[shop::Head] == 0 && g.l.dates == 2);
  // Birthday free gift (every 4 human days = 1 pet year)
  g.life = 4 * 86400; g.shop.last_gift_day = 0;
  CHECK(shop::birthday_gift(g, day) && g.gift_box >= 0);
  CHECK(shop::open_gift(g));
  // Close friend brings a gift once a week
  g.l.friends[0] = 8; g.l.close[0] = FOND;
  CHECK(!shop::friend_gift(g, day));  // already got a gift today
  day.now = {2026, 6, 25, 12, 0};
  CHECK(shop::friend_gift(g, day) && g.gift_box >= 0);
}
static void village_life() {  // GA1, GA2, GA3, GA9: same 3 classmates after restart, autonomous coffee visit, people keep hours, 0-shell home food free
  Game g = island(); g.id = 777; g.l.stage = Teen; g.life = 8 * 86400; g.shop.shells = 10;
  // GA1: 3 distinct classmates, none same species as pet, identical after save/load restart
  const street::Mate m0 = street::classmate(g, 0), m1 = street::classmate(g, 1), m2 = street::classmate(g, 2);
  CHECK(m0.kin / COATS != g.species && m1.kin / COATS != g.species && m2.kin / COATS != g.species);
  CHECK(m0.kin / COATS != m1.kin / COATS && m1.kin / COATS != m2.kin / COATS && m0.kin / COATS != m2.kin / COATS);
  uint8_t buf[SAVE_SIZE]; pack(g, 100, buf);
  Game r; int64_t w; CHECK(unpack(buf, sizeof buf, r, w));
  CHECK(street::classmate(r, 0).kin == m0.kin && street::classmate(r, 1).kin == m1.kin && street::classmate(r, 2).kin == m2.kin);
  // People keep hours
  Input morn; morn.hour = 9;
  Input dusk; dusk.hour = 19;
  Input storm; storm.hour = 12; storm.sky = Sky::Storm;
  CHECK(street::folk_now(morn) == street::Baker && street::open_now(morn, street::AtBakery));
  CHECK(street::folk_now(dusk) == street::Musician && !street::open_now(dusk, street::AtBakery));
  CHECK(street::folk_now(storm) == street::Nobody && !street::open_now(storm, street::AtCafe));
  // GA2: goes to village, buys coffee (2 shells -> 8, buzz_t > 0), visits square, comes home with NO button pressed
  street::enter(g);
  CHECK(g.scene == Scene::Village);
  run(g, morn, 22.f);
  CHECK(g.scene == Scene::None);  // came home on his own!
  CHECK(g.shop.shells == 8 && g.buzz_t > 0);
  // GA3: 0 shells -> can still eat for free at home (and even earns a shell for wanting it)
  g.shop.shells = 0; g.hunger = 80;
  use(g, Tool::Apple); run(g, morn, 10.f);
  CHECK(g.hunger < 60);
}
static void brain_guard() {  // SV7: 1000 broken/hostile directives: none crashes, busy pet drops all, needs/shells untouched
  Game g = island(); g.shop.shells = 50; g.hunger = 40;
  HubMsg m;
  CHECK(read_hub(R"({"type":"act","do":"dance","emote":3,"say":"hi there!","sfx":"happy"})", 72, m) && m.kind == HubMsg::Act);
  CHECK(apply_act(g, m) && g.dance > 0 && g.emote == Emote::Star && !strcmp(g.says, "hi there!") && g.shop.shells == 50 && g.hunger == 40);
  // Busy or asleep: dropped
  g.asleep = true; CHECK(!apply_act(g, m));
  g.asleep = false; g.trip = 100; CHECK(!apply_act(g, m));
  // Hostile / unknown actions & out-of-range emotes rejected
  CHECK(!read_hub(R"({"type":"act","do":"delete","emote":1})", 39, m));
  CHECK(!read_hub(R"({"type":"act","do":"dance","emote":99})", 39, m));
  CHECK(!read_hub(R"({"type":"act","do":"dance","sfx":"boom"})", 41, m));
  // 1000 fuzzed inputs: never crashes
  uint32_t s = 1337;
  for (int i = 0; i < 1000; i++) {
    char buf[96];
    const int n = int(s % 90) + 1;
    for (int j = 0; j < n; j++) { s = s * 1664525u + 1013904223u; buf[j] = char(32 + (s >> 24) % 95); }
    buf[n] = 0;
    if (read_hub(buf, size_t(n), m) && m.kind == HubMsg::Act) apply_act(g, m);
  }
  CHECK(g.shop.shells == 50 && g.hunger == 40);
}
static void games_and_wheels() {  // GA4, GA7: 3 games + 3 rides, one-hand & autonomous, exit anytime, 1-3 shells capped 10/day
  Game g = island(); g.id = 88; g.l.stage = Teen; g.life = 55 * 86400; g.shop.shells = 0;
  Input day; day.hour = 12; day.dated = true; day.now = {12, 0, 15, 6, 2026};
  // GA7: start Catch, exit mid-round with C -> needs and scene intact
  arcade::start(g, arcade::Catch);
  CHECK(g.scene == Scene::Arcade);
  run(g, day, 5.f);
  tap(g, day);  // C exits at any second!
  CHECK(g.scene == Scene::None);
  // Complete Catch, Hop, Runner -> earns shells, no losing
  for (arcade::Kind k : {arcade::Catch, arcade::Hop, arcade::Runner}) {
    arcade::start(g, k);
    g.arcade.score = 15;
    run(g, day, 61.f);
    CHECK(g.scene == Scene::None);
  }
  CHECK(g.arcade_shells == 9 && g.arcade_best[0] >= 15 && g.arcade_best[1] >= 15 && g.arcade_best[2] >= 15);
  // 10/day shell cap on arcade
  arcade::start(g, arcade::Catch); g.arcade.score = 15; run(g, day, 61.f);
  CHECK(g.arcade_shells == 10);
  // GA4: all 3 rides move smoothly with no button pressed, and scooter headlight turns on at night
  for (ride::Wheel w : {ride::Skateboard, ride::Bicycle, ride::Scooter}) {
    CHECK(ride::unlocked(g, w));
    ride::start(g, w);
    run(g, day, 3.f);
    CHECK(g.scene == Scene::Ride && g.ride.dist > 100.f);
    tap(g, day);  // exit anytime with C
    CHECK(g.scene == Scene::None);
  }
  Input dusk = day; dusk.hour = 20;
  ride::start(g, ride::Scooter);
  run(g, dusk, 1.f);
  CHECK(g.ride.headlight);
}
static void power_seasons_and_offline() {
  // Adaptive battery power policy: the screen goes off after the owner's "Sleeps after", sooner on a low battery
  auto usb = power_policy(20, true, 120.f, 30); CHECK(!usb.dim && usb.fps == 20 && usb.sleep_sec == 1800);
  for (int set : {30, 60, 120}) CHECK(power_policy(80, false, 0.f, set).sleep_sec == set);
  auto hi = power_policy(80, false, 35.f, 120); CHECK(hi.dim && hi.fps == 5);
  auto mid = power_policy(20, false, 10.f, 120); CHECK(!mid.dim && mid.fps == 20 && mid.sleep_sec > 60 && mid.sleep_sec < 120);
  auto lo = power_policy(12, false, 35.f, 120); CHECK(lo.dim && lo.fps == 5 && lo.sleep_sec == 30);
  CHECK(power_policy(80, false, 0.f, 20).sleep_sec == 20);  // woke by itself: dark again after 20 s
// Jeep & Motorbike unlocked at Grown
  Game g = island(); g.l.stage = Grown; g.life = 81 * 86400;
  CHECK(ride::unlocked(g, ride::Motorbike) && ride::unlocked(g, ride::Jeep));
  // Friend house visit
  begin_scene(g, Scene::FriendHouse); CHECK(g.scene == Scene::FriendHouse);
  Input day; day.hour = 12; day.dated = true; day.now = {2026, 12, 25, 12, 0};
  run(g, day, 21.f); CHECK(g.scene == Scene::None);
  // Festivals & Birthdays
  CHECK(festival(g, day) == Festival::Christmas);
  day.now = {2026, 10, 31, 12, 0}; CHECK(festival(g, day) == Festival::Halloween);
  day.now = {2026, 4, 5, 12, 0}; CHECK(festival(g, day) == Festival::Easter);
  day.now = {2026, 3, 25, 12, 0}; CHECK(festival(g, day) == Festival::SpringBreak);
  day.now = {2026, 2, 14, 12, 0}; CHECK(festival(g, day) == Festival::Valentine);
  day.now = {2026, 7, 15, 12, 0}; CHECK(festival(g, day) == Festival::BeachDay);
  day.now = {2026, 5, 14, 12, 0}; day.owner_mo = 5; day.owner_day = 14; CHECK(festival(g, day) == Festival::OwnerBirthday);
  // Offline life simulator + catch him doing stuff
  g = island(); g.life = 5 * 86400;
  elapse(g, 3 * 3600.f, 14);
  CHECK(g.away_note[0] != 0);
  welcome(g, 3 * 3600.f, 14);
  CHECK(g.emote_t > 0);
}
static void maker_item() {  // SV9: custom hat, toy, or furniture from the Maker renders on the stick
  Game g = island();
  auto bare = pic(g);
  HubMsg m;
  const char *hat = R"({"type":"made","k":1,"w":4,"h":4,"px":"1111122111111111"})";
  CHECK(read_hub(hat, strlen(hat), m) && m.kind == HubMsg::Made && m.made_k == 1 && m.made_w == 4 && m.made_h == 4);
  CHECK(apply_made(g, m) && g.made.kind == 1 && g.made_dirty);
  CHECK(pic(g) != bare);  // hat visibly drawn on his head
  // Toy (kind=2) outdoors and Furniture (kind=3) indoors
  g.x = 320; auto bare_out = pic(g);
  const char *toy = R"({"type":"made","k":2,"w":4,"h":4,"px":"2222211221122222"})";
  CHECK(read_hub(toy, strlen(toy), m) && apply_made(g, m));
  CHECK(pic(g) != bare_out);
  g.inside = true; g.x = 110; g.made = {}; auto bare_in = pic(g);
  const char *furn = R"({"type":"made","k":3,"w":4,"h":4,"px":"6666622660066006"})";
  CHECK(read_hub(furn, strlen(furn), m) && apply_made(g, m));
  CHECK(pic(g) != bare_in);
  // Reject bad dimensions, kinds, and pixel chars
  const char *bad_w = R"({"type":"made","k":1,"w":30,"h":4,"px":"1111"})";
  CHECK(!read_hub(bad_w, strlen(bad_w), m));
  const char *bad_k = R"({"type":"made","k":9,"w":4,"h":4,"px":"1111111111111111"})";
  CHECK(!read_hub(bad_k, strlen(bad_k), m));
  const char *bad_px = R"({"type":"made","k":1,"w":4,"h":4,"px":"1111111111111119"})";
  CHECK(!read_hub(bad_px, strlen(bad_px), m));
}
static void walk_in_places() {  // Sprint 18: GA5 (Pisa finds persist + gold postcard frame) & GA9 (V11 save loads cleanly)
  Game g = island(); g.id = 42; g.shop.shells = 25; g.card = FINDS + 1;
  Input day; day.hour = 12; day.dated = true; day.now = {2026, 6, 15, 12, 0};
  // GA9: old V11 save (808 bytes, version 11) loads with same pet, shells, and postcard
  uint8_t v12[SAVE_SIZE]; pack(g, 999, v12);
  uint8_t v11[808]; memcpy(v11, v12, sizeof v11); v11[0] = 11;
  Game old; int64_t when = 0;
  CHECK(unpack(v11, sizeof v11, old, when) && old.species == g.species && old.shop.shells == 25 && old.card == FINDS + 1 && old.place_finds == 0);

  // GA5: enter Pisa, compare unframed vs gold-framed postcard, walk across 3 screens finding all 3 items
  g.card = place::postcard_id(place::Pisa);
  auto plain_card = pic(g);
  place::enter(g, place::Pisa);
  CHECK(g.scene == Scene::Place && g.pisa_visited == 1);
  Input tilt_r = day; tilt_r.tilt = 1.f;
  for (int i = 0; i < 120; i++) update(g, tilt_r, 0.1f);  // walk across 3 screens to collect all 3 items
  CHECK(place::found_count(g, place::Pisa) == 3 && place::gold(g, place::Pisa));
  CHECK(g.card == place::postcard_id(place::Pisa));

  // Save & reload V12 -> Pisa finds stay found and gold postcard frame renders differently
  uint8_t buf[SAVE_SIZE]; pack(g, 1000, buf);
  Game loaded; CHECK(unpack(buf, SAVE_SIZE, loaded, when));
  CHECK(place::found_count(loaded, place::Pisa) == 3 && place::gold(loaded, place::Pisa) && loaded.pisa_visited == 1);
  loaded.scene = Scene::None;
  CHECK(pic(loaded) != plain_card);  // gold frame visibly drawn on Pisa postcard

  // Short games in Paris, Rome, and Pisa all complete & award shells; C exits anytime
  for (uint8_t pid : {place::Paris, place::Rome, place::Pisa}) {
    place::enter(g, pid);
    g.walk.x = place::LANDMARK_X;
    Input press_a = day; press_a.a = true;
    update(g, press_a, 0.05f);  // start mini-game
    CHECK(g.walk.in_game);
    if (pid == place::Paris) {
      for (int k = 0; k < 12 && g.walk.in_game; k++) { update(g, day, 0.05f); update(g, press_a, 0.05f); }
    } else if (pid == place::Rome) {
      for (int r = 0; r < 3 && g.walk.in_game; r++) {
        g.walk.arch_pick = g.walk.arch_lit;
        update(g, day, 0.05f);
        update(g, press_a, 0.05f);
      }
    } else {
      for (int k = 0; k < 320 && g.walk.in_game; k++) {
        Input bal = day; bal.tilt = g.walk.tower_angle > 0 ? 0.5f : -0.5f;
        update(g, bal, 0.05f);
      }
    }
    CHECK(g.walk.won && !g.walk.in_game);
    Input exit_c = day; exit_c.c = true;
    update(g, day, 0.05f); update(g, exit_c, 0.05f);
    CHECK(g.scene == Scene::None);
  }
}
static void caves_10000() {  // Sprint 19: GA6 (10,000 caves from 10,000 numbers, each solvable) + GA7 (exit anytime)
  for (uint32_t seed = 0; seed < 10000; seed++) {
    cave::Map m = cave::generate(seed);
    CHECK(m.rooms >= 5 && m.rooms <= cave::MAX_ROOMS);
    CHECK(cave::solvable(m));
  }
  // Determinism: same seed produces identical cave
  cave::Map a = cave::generate(20261231u), b = cave::generate(20261231u);
  CHECK(a.rooms == b.rooms && a.key_room == b.key_room && a.chest_room == b.chest_room && a.wall_col == b.wall_col);
  // Play & exit anytime (GA7): hunger/energy/clock intact, rendering works
  Game g = island(); g.hunger = 40; g.energy = 65;
  Input day; day.hour = 12; day.dated = true; day.now = {2026, 12, 31, 12, 0};
  cave::enter(g, cave::daily_seed(g, day));
  CHECK(g.scene == Scene::Cave);
  auto frame = pic(g);
  Input swing = day; swing.b = true;
  update(g, swing, 0.05f); update(g, day, 0.05f);
  CHECK(g.cave.swing_t > 0);
  Input exit_c = day; exit_c.c = true;
  update(g, day, 0.05f); update(g, exit_c, 0.05f);
  CHECK(g.scene == Scene::None && std::fabs(g.hunger - 40.f) < 0.1f && std::fabs(g.energy - 65.f) < 0.1f);
}
static void ai_place() {  // Sprint 20: AI place goes through cave::solvable() check and renders with custom theme
  Game g = island();
  HubMsg m;
  const char *msg = R"({"type":"place","seed":777,"wall":15839,"floor":6480,"acc":65535,"by":1,"name":"Crystal Cavern"})";
  CHECK(read_hub(msg, strlen(msg), m) && m.kind == HubMsg::Place && m.place_seed == 777 && m.place_by == 1);
  CHECK(apply_place(g, m) && g.scene == Scene::Cave && cave::solvable(g.cave.map));
  CHECK(g.cave.map.wall_col == 15839 && g.cave.map.floor_col == 6480 && !strcmp(g.custom_place.name, "Crystal Cavern"));
  pic(g);
  // Reject invalid seed (0) or invalid transport (by > 1)
  const char *bad_seed = R"({"type":"place","seed":0,"wall":100,"floor":50,"acc":200,"by":0,"name":"Nowhere"})";
  CHECK(!read_hub(bad_seed, strlen(bad_seed), m));
  const char *bad_by = R"({"type":"place","seed":5,"wall":100,"floor":50,"acc":200,"by":9,"name":"Nowhere"})";
  CHECK(!read_hub(bad_by, strlen(bad_by), m));
}
static void written_postcard() {  // S5.6: Brain/Hub written postcard caption renders visibly on postcard
  Game g = island(); g.card = FINDS + 1;
  auto plain = pic(g);
  HubMsg m;
  const char *msg = R"({"type":"card","text":"Sunny view from Paris!"})";
  CHECK(read_hub(msg, strlen(msg), m) && m.kind == HubMsg::Card && !strcmp(m.card_text, "Sunny view from Paris!"));
  CHECK(apply_card(g, m) && !strcmp(g.card_note, "Sunny view from Paris!"));
  CHECK(pic(g) != plain);  // caption strip visibly drawn on postcard
  const char *empty = R"({"type":"card","text":""})";
  CHECK(!read_hub(empty, strlen(empty), m));
}
static void outing_menu() {
  Input day; day.hour = 14; day.dated = true; day.now = {2027, 1, 2, 14, 0};
  Input a = day, b = day, c = day; a.a = true; b.b = true; c.c = true;
  auto tap = [&](Game &g, const Input &in) { update(g, in, 0.05f); update(g, day, 0.05f); };
  Game g = island();
  activity::menu(g);
  CHECK(g.scene == Scene::Activity && g.activity.menu && g.activity.sel == 0);
  pic(g);
  tap(g, c); CHECK(g.activity.sel == 1);
  tap(g, b); CHECK(g.activity.sel == 6);
  for (int i = 0; i < 4; i++) tap(g, b);
  CHECK(g.activity.sel == 1);  // round the column
  // four are open from the start, the rest come one every four outings
  for (int i = 0; i < activity::PLACES; i++) CHECK(activity::open(g, i) == (i < 4));
  g.activity.sel = 4; tap(g, a);
  CHECK(g.scene == Scene::Activity && g.activity.menu);  // locked: he stays
  g.activity.sel = 1; tap(g, a);
  CHECK(!g.activity.menu && g.activity.kind == activity::Aquarium && g.activity.hits == 0);
  CHECK(g.outings == 0);
  run(g, day, 19);
  CHECK(g.scene == Scene::None && g.outings == 1);  // only a whole outing counts
  activity::menu(g); tap(g, a); tap(g, b);
  CHECK(g.scene == Scene::None && g.outings == 1);
  g.outings = 3; CHECK(!activity::open(g, 4));
  g.outings = 4; CHECK(activity::open(g, 4) && !activity::open(g, 5));
  // far places wait until he is grown
  g.outings = 500;
  CHECK(activity::PLACE[16] == activity::VisitItaly);
  g.life = 0; CHECK(activity::open(g, 15) && !activity::open(g, 16));
  g.life = 1e7; CHECK(activity::open(g, 16) && activity::open(g, activity::PLACES - 1));
  // the arrow leaves, and so does being left alone
  activity::menu(g); g.activity.sel = activity::PLACES; tap(g, a);
  CHECK(g.scene == Scene::None);
  activity::menu(g); run(g, day, 11);
  CHECK(g.scene == Scene::None && g.outings == 500);
  // kept
  uint8_t buf[SAVE_SIZE]; pack(g, 1, buf);
  Game back; int64_t when;
  CHECK(unpack(buf, SAVE_SIZE, back, when) && back.outings == 500);
  buf[0] = 16;
  CHECK(unpack(buf, SAVE_SIZE, back, when) && back.outings == 0);
}
static void daily_activities_24() {  // 72 mundane, common, fun & uncommon activities
  CHECK(activity::COUNT == 72);
  uint8_t seen_tier = 0;
  uint32_t rng = 42;
  for (int i = 0; i < 600; i++) seen_tier |= uint8_t(1u << activity::info(activity::pick(rng, 14)).tier);
  CHECK(seen_tier == 0x0F);  // all 4 tiers reachable
  Game g = island();
  Input day; day.hour = 14; day.dated = true; day.now = {2026, 12, 31, 14, 0};
  for (uint8_t k = 0; k < activity::COUNT; k++) {
    activity::enter(g, k);
    CHECK(g.scene == Scene::Activity && g.activity.kind == k);
    pic(g);  // every single activity renders cleanly
  }
  // A interacts, B or C leaves
  Input press_a = day; press_a.a = true;
  Input press_b = day; press_b.b = true;
  Input exit_c = day; exit_c.c = true;
  activity::enter(g, activity::TargetRange);
  update(g, press_a, 0.05f); update(g, day, 0.05f);
  CHECK(g.activity.hits == 1);
  update(g, press_b, 0.05f); update(g, day, 0.05f);
  CHECK(g.scene == Scene::None);
  activity::enter(g, activity::TargetRange);
  update(g, exit_c, 0.05f);
  CHECK(g.scene == Scene::None);
  // Level 5 AgentChan Push-to-Talk & Control commands (including StackChan & Home Assistant)
  push_to_talk(g, true); CHECK(g.talking && g.talk_dirty);
  push_to_talk(g, false); CHECK(!g.talking && g.talk_dirty);
  HubMsg m;
  const char *c_act = R"({"type":"ctrl","cmd":"activity","arg":54,"say":""})";
  CHECK(read_hub(c_act, strlen(c_act), m) && m.kind == HubMsg::Control && apply_ctrl(g, m) && g.scene == Scene::Activity && g.activity.kind == activity::MeetPope);
  end_scene(g);
  for (const char *c : {R"({"type":"ctrl","cmd":"feed","arg":0,"say":""})", R"({"type":"ctrl","cmd":"pet","arg":0,"say":""})", R"({"type":"ctrl","cmd":"play","arg":0,"say":""})"}) {
    Game lone = island(); lone.lonely = 80; lone.bond = 50;  // a hand from far away is company too
    CHECK(read_hub(c, strlen(c), m) && apply_ctrl(lone, m) && lone.lonely < 80 && lone.bond > 50);
  }
  const char *c_sc = R"({"type":"ctrl","cmd":"stackchan","arg":0,"say":""})";
  CHECK(read_hub(c_sc, strlen(c_sc), m) && apply_ctrl(g, m) && g.invited);
  const char *c_ha = R"({"type":"ctrl","cmd":"ha","arg":0,"say":"lights on"})";
  CHECK(read_hub(c_ha, strlen(c_ha), m) && apply_ctrl(g, m) && !strcmp(g.says, "lights on"));
  const char *c_bad = R"({"type":"ctrl","cmd":"wipe","arg":0,"say":""})";
  CHECK(!read_hub(c_bad, strlen(c_bad), m));
}
static void asked_for_a_tune() {  // "play guitar", heard by the Hub
  const char *c = R"({"type":"ctrl","cmd":"guitar","arg":0,"say":""})";
  HubMsg m; CHECK(read_hub(c, strlen(c), m) && m.kind == HubMsg::Control);
  Game g = island(); g.life = 20 * 86400;
  CHECK(apply_ctrl(g, m) && g.strum && g.hobby == Hobby::Guitar && g.hobby_t > 0 && g.song == &free_tune(0));
  static Song mine; CHECK(read_song("x:d=4,o=5,b=100:c,d,e", mine));
  g = island(); g.life = 20 * 86400; CHECK(apply_ctrl(g, m, &mine) && g.song == &mine);  // the tune you gave him
  g.strum = false; CHECK(apply_ctrl(g, m, &mine) && !g.strum);  // already playing: no restart
  g = island(); g.life = 4 * 86400; CHECK(apply_ctrl(g, m) && !g.strum && !strcmp(g.says, "too small"));  // says why
  g = island(); g.life = 20 * 86400; g.energy = 90; CHECK(apply_ctrl(g, m) && !g.strum && !strcmp(g.says, "too tired"));
}
static void growth_rate_and_rng() {  // 1 human day = 3 pet months (4 human days = 1 pet year) + RNG seed mixing
  Game g = island();
  g.life = 1 * 86400; CHECK(pet_months(g) == 3.f && stage(g) == Baby);
  g.life = 4 * 86400; CHECK(pet_years(g) == 1.f && stage(g) == Toddler);
  g.life = 20 * 86400; CHECK(pet_years(g) == 5.f && stage(g) == Pupil);
  g.life = 48 * 86400; CHECK(pet_years(g) == 12.f && stage(g) == Teen);
  g.life = 72 * 86400; CHECK(pet_years(g) == 18.f && stage(g) == Grown);
  g.life = 240 * 86400; CHECK(pet_years(g) == 60.f && stage(g) == Elder);
  // Pet birthday every 4 human days (= 1 pet year)
  Input day; day.hour = 12; day.dated = true; day.now = {2026, 6, 15, 12, 0};
  g.life = 4 * 86400; CHECK(festival(g, day) == Festival::PetBirthday);
  // RNG seed integration: two pets with different ids produce different RNG states
  Game a = island(), b = island(); a.id = 101; b.id = 202;
  stir_rng(a, 7); stir_rng(b, 7);
  CHECK(a.rng != b.rng);
  // Clap & blow mic reactions + A+B Push-to-Talk hold/release + MIC HUD indicator
  Game m = island(); m.fun = 50;
  Input cl = day; cl.clap = true; update(m, cl, 0.05f); CHECK(m.dance > 2.f && !strcmp(m.says, "clap!"));
  Input bl = day; bl.blow = true; update(m, bl, 0.05f); CHECK(m.greet > 1.f && !strcmp(m.says, "whoosh!"));
  auto no_mic = pic(m);
  Input ab = day; ab.a = ab.b = true;
  for (int i = 0; i < 15; i++) update(m, ab, 0.05f);  // hold 0.75s -> Push-to-Talk ON
  CHECK(m.talking && pic(m) != no_mic);
  update(m, day, 0.05f);  // release -> Push-to-Talk OFF
  CHECK(!m.talking);
  // Real PDM mic detector (blow & clap) + stick-to-stick visits (HubMsg::Visit)
  Mic mic;
  int16_t quiet[128] = {};
  CHECK(mic_detect(mic, quiet, 128, 0.05f) == MicEvent::None);
  int16_t clap_pcm[128] = {}; clap_pcm[20] = 12000; clap_pcm[21] = -9000;
  CHECK(mic_detect(mic, clap_pcm, 128, 0.05f) == MicEvent::Clap);
  // Wait out cooldown, then sustained blow
  for (int i = 0; i < 20; i++) mic_detect(mic, quiet, 128, 0.05f);
  int16_t blow_pcm[128];
  for (int i = 0; i < 128; i++) blow_pcm[i] = int16_t((i & 1) ? 2600 : -2600);
  MicEvent be = MicEvent::None;
  for (int i = 0; i < 8 && be == MicEvent::None; i++) be = mic_detect(mic, blow_pcm, 128, 0.05f);
  CHECK(be == MicEvent::Blow);
  // Stick-to-stick visit: another real stick's pet arrives on screen
  HubMsg vm;
  const char *vjson = R"({"type":"visit","kin":9,"name":"Mochi"})";
  CHECK(read_hub(vjson, strlen(vjson), vm) && vm.kind == HubMsg::Visit && vm.visit_kin == 9);
  Game host = island();
  CHECK(apply_visit(host, vm) && host.guest > 0 && host.who == 9 && !strcmp(host.says, "Mochi"));
  const char *vbad = R"({"type":"visit","kin":99,"name":"Bad"})";
  CHECK(!read_hub(vbad, strlen(vbad), vm));
}
static void animalese_voice() {
  // Empty / whitespace / null -> silent
  CHECK(animalese_length(nullptr) == 0.f && animalese_length("") == 0.f && animalese_length("   ") == 0.f);
  CHECK(animalese("", 0, 0, 0, 0.f) == 0 && animalese(nullptr, 0, 0, 0, 0.f) == 0);

  // Real text produces crisp syllables in piezo sweet spot [250, 5500] Hz with pauses and ends cleanly
  const float len = animalese_length("hello world!");
  CHECK(len > 0.4f && len < 2.5f);
  std::vector<int> wave;
  bool has_tone = false, has_gap = false;
  for (float t = 0; t < len; t += 0.01f) {
    const int hz = animalese("hello world!", 0, 2, 12345, t, 0);
    CHECK(hz == 0 || (hz >= 250 && hz <= 5500));
    if (hz > 0) has_tone = true; else has_gap = true;
    wave.push_back(hz);
  }
  CHECK(has_tone && has_gap && animalese("hello world!", 0, 2, 12345, len + 0.02f, 0) == 0);

  // Different words sound different; same word + pet is deterministic
  std::vector<int> other;
  for (float t = 0; t < animalese_length("pizza?"); t += 0.01f)
    other.push_back(animalese("pizza?", 0, 2, 12345, t, 0));
  CHECK(other != wave);
  CHECK(animalese("hello world!", 0, 2, 12345, 0.02f, 0) == wave[2]);

  // Question '?' rises in pitch at the end compared to a flat statement
  const float qlen = animalese_length("really?");
  const float flen = animalese_length("really.");
  int q_end = 0, f_end = 0;
  for (float t = qlen - 0.12f; t < qlen; t += 0.005f) q_end = std::max(q_end, animalese("really?", 0, 2, 0, t, 0));
  for (float t = flen - 0.12f; t < flen; t += 0.005f) f_end = std::max(f_end, animalese("really.", 0, 2, 0, t, 0));
  CHECK(q_end > f_end);

  // Baby (stage 0) is higher-pitched than Elder (stage 5); happy (+1) > grumpy (-1)
  CHECK(animalese("hi", 0, 0, 0, 0.02f, 0) > animalese("hi", 0, 5, 0, 0.02f, 0));
  CHECK(animalese("hi", 0, 2, 0, 0.02f, 1) > animalese("hi", 0, 2, 0, 0.02f, -1));

  // Long text is capped cleanly (never exceeds ~3.0s)
  const char *long_msg = "This is a very long postcard message that should be capped nicely!";
  CHECK(animalese_length(long_msg) > 1.0f && animalese_length(long_msg) <= 3.0f);

  // Emoting with text sets g.speak_line; empty emote does not
  Game g = island();
  g.speak_line = false;
  emote(g, Emote::Star, "");
  CHECK(!g.speak_line);
  emote(g, Emote::Love, "best human");
  CHECK(g.speak_line && !strcmp(g.says, "best human"));
}
static void sprint28_sensors_comfort() {
  // 28.1 Face-Down Stealth Mode
  FaceDown fd;
  for (int i = 0; i < 10; i++) CHECK(!face_down(fd, 0.f, 0.f, 1.0f, 0.1f));  // face up
  bool became_down = false;
  for (int i = 0; i < 12; i++) became_down |= face_down(fd, 0.05f, -0.05f, -0.95f, 0.1f);
  CHECK(became_down && fd.down);
  CHECK(!face_down(fd, 0.f, 0.f, 0.2f, 0.1f) && !fd.down);  // lifted -> wakes immediately

  // 28.2 Wrist-Flick Fishing (cast & yank)
  Flick fl;
  CHECK(flick_detect(fl, 0.f, 0.f, 1.f, 0.05f) == FlickEvent::None);
  CHECK(flick_detect(fl, 2.1f, 0.f, 1.f, 0.05f) == FlickEvent::Cast);
  for (int i = 0; i < 20; i++) flick_detect(fl, 0.f, 0.f, 1.f, 0.05f);  // cool down
  CHECK(flick_detect(fl, 0.f, 0.f, 2.4f, 0.05f) == FlickEvent::Yank);

  Game g = island(); g.x = 12;  // near pond
  Input in; in.hour = 12; in.flick_cast = true;
  update(g, in, 0.05f);
  CHECK(g.errand == Go::Fish || g.casts > 0);
  // Simulate at pond with fish biting -> flick_yank hooks it
  g.errand = Go::None; g.inside = false; g.x = POND; g.casts = 3; g.bite = 10.f; g.pulls = 0;
  Input yank; yank.hour = 12; yank.flick_yank = true;
  update(g, yank, 0.05f);
  CHECK(g.pulls > 0 || g.haul_t > 0);

  // 28.3 PDM Mic Music Beat Dance (120 BPM triggers; steady noise does not)
  Beat bt;
  int16_t quiet[128] = {}, loud[128];
  for (int i = 0; i < 128; i++) loud[i] = int16_t((i & 1) ? 3500 : -3500);
  // Steady loud noise -> should NOT trigger beat
  int steady_bpm = 0;
  for (int i = 0; i < 40; i++) steady_bpm = std::max(steady_bpm, beat_detect(bt, loud, 128, 0.05f));
  CHECK(steady_bpm == 0);
  // 120 BPM pulses (beat every 0.50 s = 10 ticks of 0.05 s)
  Beat bt2;
  int detected = 0;
  for (int tick = 0; tick < 50 && detected == 0; tick++) {
    const bool hit = (tick % 10 == 0);
    detected = beat_detect(bt2, hit ? loud : quiet, 128, 0.05f);
  }
  CHECK(detected >= 100 && detected <= 140);

  Game d = island();
  Input beat_in; beat_in.hour = 12; beat_in.beat_bpm = 120;
  update(d, beat_in, 0.05f);
  CHECK(d.dance > 3.f && d.headphones && !strcmp(d.says, "jamming!"));
  // Headphones render differently from plain dance
  auto with_hp = pic(d);
  d.headphones = false;
  CHECK(pic(d) != with_hp);

  // 28.4 USB-C Desk Dock Mode
  const Power usb_active = power_policy(80, true, 5.f, 60);
  CHECK(!usb_active.dim && usb_active.sleep_sec == 1800 && !usb_active.dock);
  const Power usb_dock = power_policy(80, true, 35.f, 60);
  CHECK(!usb_dock.dim && usb_dock.sleep_sec == 1800 && usb_dock.dock);
  Game dk = island(); dk.shell_pop = 0;
  Input dkin; dkin.hour = 14; dkin.now.h = 14; dkin.now.mi = 35; dkin.dated = true; dkin.dock = true;
  auto plain = pic(dk);
  CHECK(pic(dk, dkin) != plain);
}
static void sprint29_pokewalker_sky() {
  // 29.1 Pokéwalker: 500 steps spawns a wild critter; pressing A befriends it and saves in v13
  Game g = island(); g.inside = false; g.id = 42;
  Input walk_in; walk_in.hour = 14; walk_in.steps = 500;
  update(g, walk_in, 0.05f);
  CHECK(g.wild_critter >= 0 && g.wild_critter < CRITTERS && g.wild_t > 15.f);
  auto with_critter = pic(g);
  const int8_t found = g.wild_critter;
  Input press_a; press_a.hour = 14; press_a.a = true;
  update(g, press_a, 0.05f);
  CHECK(g.wild_critter == -1 && (g.critters & (1u << found)) != 0);
  CHECK(pic(g) != with_critter);

  // Save v13 roundtrip preserves critters, walk_bank, wishes; v12 still loads
  g.walk_bank = 234; g.wishes = 3;
  uint8_t buf[SAVE_SIZE];
  pack(g, 1700000000, buf);
  CHECK(buf[0] == 17);
  Game loaded; int64_t when = 0;
  CHECK(unpack(buf, SAVE_SIZE, loaded, when));
  CHECK(loaded.critters == g.critters && loaded.walk_bank == 234 && loaded.wishes == 3);
  // V12 backwards compatibility
  uint8_t old12[816] = {};
  memcpy(old12, buf, 816);
  old12[0] = 12;
  Game from12;
  CHECK(unpack(old12, sizeof old12, from12, when) && from12.critters == 0);

  // pet_json includes critters bitmask
  Settings st; Stick sk{85, "test", &st, 0}; char js[512];
  CHECK(pet_json(g, sk, js, sizeof js) > 0 && strstr(js, "\"critters\":") != nullptr);

  // 29.2 Sky Rares: Rain -> Clear spawns rainbow
  Game sky = island(); sky.inside = false;
  Input rain; rain.hour = 14; rain.sky = Sky::Rain;
  update(sky, rain, 0.05f);
  CHECK(sky.rainbow_t == 0.f);
  Input clear; clear.hour = 14; clear.sky = Sky::Clear;
  auto before_rb = pic(sky, clear);
  update(sky, clear, 0.05f);
  CHECK(sky.rainbow_t > 800.f);
  CHECK(pic(sky, clear) != before_rb);

  // Shooting star + wish on press A
  Game night = island(); night.inside = false; night.asleep = false;
  night.star_t = 3.0f; night.star_x = 120.f;
  Input nclear; nclear.hour = 23; nclear.sky = Sky::Clear;
  auto with_star = pic(night, nclear);
  night.star_t = 0.f;
  CHECK(pic(night, nclear) != with_star);
  night.star_t = 3.0f;
  Input wish_a = nclear; wish_a.a = true;
  update(night, wish_a, 0.05f);
  CHECK(night.wishes == 1 && night.star_t == 0.f);

  // Full moon visitor
  Game fm = island(); fm.inside = false; fm.asleep = false;
  Input full; full.hour = 22; full.sky = Sky::Clear; full.dated = true; full.now = {2026, 1, 3, 22, 0};  // full moon
  update(fm, full, 0.05f);
  CHECK(fm.moon_spirit);
}
static void sprint30_evo_shiny() {
  // 30.1 Branching Evolutions: <Grown returns None; Grown/Elder maps cleanly to all 5 archetypes
  Game baby = island(); baby.life = 1 * 86400;
  CHECK(evolution_form(baby) == Evo::None);

  auto grown = [] { Game g = island(); g.life = 80 * 86400; g.l.stage = Grown; return g; };
  Game prof = grown(); prof.l.caps = 6; prof.trait[2] = 90;
  Game capt = grown(); capt.trips = 25; capt.l.cities = 0xFF; capt.trait[0] = 90;
  Game rock = grown(); rock.l.hobby[int(Hobby::Guitar)] = 30; rock.fond[int(Hobby::Guitar)] = 90; rock.trait[1] = 90;
  Game astr = grown(); astr.l.hobby[int(Hobby::Stars)] = 30; astr.wishes = 5; astr.l.ship = 1;
  Game chef = grown(); chef.cooked = 40; chef.fed = 200; chef.l.house = 3;

  CHECK(evolution_form(prof) == Evo::Professor && !strcmp(evo_name(Evo::Professor), "Professor"));
  CHECK(evolution_form(capt) == Evo::Captain && !strcmp(evo_name(Evo::Captain), "Captain"));
  CHECK(evolution_form(rock) == Evo::Rockstar && !strcmp(evo_name(Evo::Rockstar), "Rockstar"));
  CHECK(evolution_form(astr) == Evo::Astral && !strcmp(evo_name(Evo::Astral), "Astral"));
  CHECK(evolution_form(chef) == Evo::Chef && !strcmp(evo_name(Evo::Chef), "Chef"));
  // Distinct visual rendering for evolved forms
  CHECK(pic(prof) != pic(chef) && pic(capt) != pic(rock) && pic(astr) != pic(prof));

  // 30.2 1-in-64 Shiny variant: deterministic and exact 1/64 distribution across 1024 IDs
  CHECK(!is_shiny(0) && is_shiny(7) && !is_shiny(8));
  int shinies = 0;
  for (uint32_t id = 1; id <= 1024; id++) if (is_shiny(id)) shinies++;
  CHECK(shinies == 16);  // 1024 / 64 == 16
  Game norm = island(); norm.id = 8;
  Game sh = norm; sh.id = 7;
  CHECK(pic(sh) != pic(norm));

  // pet_json includes shiny and evo
  Settings st; Stick sk{90, "test", &st, 0}; char js[512];
  sh.life = 80 * 86400; sh.l.stage = Grown; sh.cooked = 50;
  CHECK(pet_json(sh, sk, js, sizeof js) > 0 && strstr(js, "\"shiny\":true") != nullptr && strstr(js, "\"evo\":\"Chef\"") != nullptr);
  sh.weight = 0, sh.fit = 60;
  CHECK(pet_json(sh, sk, js, sizeof js) > 0 && strstr(js, "\"build\":\"athletic\"") != nullptr);
}
static void sprint31_beam_streetpass_radar() {
  // 31.1 ESP-NOW Offline Stick-to-Stick Beam
  BeamPacket p{};
  p.kind = BeamKind::Visit; p.kin = 5; p.species = 1; p.stage = 3; p.shiny = true;
  p.arg = 15; p.sender_id = 9999; p.nonce = 42; strncpy(p.name, "Mochi", sizeof(p.name) - 1);
  uint8_t wire[48] = {};
  const size_t n = beam_encode(p, wire);
  CHECK(n > 16 && n <= 48);
  BeamPacket dec{};
  CHECK(beam_decode(wire, n, dec) && dec.kind == BeamKind::Visit && dec.kin == 5 && dec.shiny && !strcmp(dec.name, "Mochi"));
  wire[10] ^= 0x55;
  CHECK(!beam_decode(wire, n, dec));  // corrupt byte -> CRC rejects
  wire[10] ^= 0x55;

  Game host = island(); host.id = 1234;
  BeamGuard guard;
  CHECK(beam_apply(host, guard, p) && host.guest > 0 && host.who == 5);
  CHECK(!beam_apply(host, guard, p));  // replay rejected!

  BeamPacket gft = p; gft.kind = BeamKind::Gift; gft.nonce = 43; gft.arg = 20;
  const uint16_t before_shells = host.shop.shells;
  CHECK(beam_apply(host, guard, gft) && host.shop.shells == before_shells + 20);
  BeamPacket duel = p; duel.kind = BeamKind::Duel; duel.nonce = 44;
  CHECK(beam_apply(host, guard, duel) && host.dance > 0);
  BeamPacket co = p; co.kind = BeamKind::CoHatch; co.nonce = 45;
  CHECK(beam_apply(host, guard, co) && host.heart > 2.f);

  // 31.2 BLE StreetPass Beacon
  Game peer = island(); peer.id = 7;  // shiny
  uint8_t adv[12] = {};
  CHECK(streetpass_encode(peer, "Pip", adv) == 12);
  StreetPass sp{};
  CHECK(streetpass_decode(adv, 12, sp) && sp.shiny && !strcmp(sp.name, "Pip"));
  adv[0] = 0x00; CHECK(!streetpass_decode(adv, 12, sp));  // bad magic rejected
  StreetPassLog splog;
  CHECK(streetpass_seen(host, splog, sp, 100000));
  CHECK(!streetpass_seen(host, splog, sp, 100100));  // 6h cooldown blocks repeat
  CHECK(streetpass_seen(host, splog, sp, 100000 + 22000));  // >6h later allowed

  // 31.3 Pocket Travel Radar (privacy-safe BSSID hashes, >=3 unseen, 2/day cap)
  TravelRadar tr;
  const uint8_t m1[6] = {0xAA, 0xBB, 0xCC, 0x01, 0x02, 0x03};
  const uint8_t m2[6] = {0xAA, 0xBB, 0xCC, 0x01, 0x02, 0x04};
  const uint32_t home_aps[2] = {bssid_hash(m1), bssid_hash(m2)};
  CHECK(home_aps[0] != home_aps[1]);
  CHECK(!radar_scan(host, tr, home_aps, 2, 10000, 1));  // <3 APs -> no discovery
  const uint32_t cafe_aps[3] = {0x1111, 0x2222, 0x3333};
  CHECK(radar_scan(host, tr, cafe_aps, 3, 10000, 1) && tr.places_found == 1);
  CHECK(!radar_scan(host, tr, cafe_aps, 3, 20000, 1));  // same cafe -> already known
  const uint32_t park_aps[3] = {0x4444, 0x5555, 0x6666};
  CHECK(!radar_scan(host, tr, park_aps, 3, 11000, 1));  // <2h cooldown -> blocked
  const uint32_t city_aps[3] = {0x7777, 0x8888, 0x9999};
  CHECK(radar_scan(host, tr, city_aps, 3, 18000, 1) && tr.places_found == 2);  // 2nd today OK
  const uint32_t third_aps[3] = {0xAAAA, 0xBBBB, 0xCCCC};
  CHECK(!radar_scan(host, tr, third_aps, 3, 26000, 1));  // daily cap (2/day) blocks 3rd
}
static void sprint32_ir_grove() {
  // 32.1 IR Magic Wand & NEC frame encoding
  const uint32_t f = nec_frame(0x00, 0x0D);  // standard NEC Mute
  CHECK((f & 0xFF) == 0x00 && ((f >> 8) & 0xFF) == 0xFF && ((f >> 16) & 0xFF) == 0x0D && ((f >> 24) & 0xFF) == 0xF2);
  Game g = island(); g.fun = 50;
  trigger_wand(g);
  CHECK(g.ir_fire && g.wand_t > 1.f && !strcmp(g.says, "zap!"));

  // 32.2 Grove ENV III/IV room reactions
  EnvReading e{15.5f, 45.f, 1012.f, true};
  CHECK(apply_env(g, e, 1012.f) == RoomFeel::Chilly);
  e.temp_c = 30.2f;
  CHECK(apply_env(g, e, 1012.f) == RoomFeel::Hot);
  e.temp_c = 22.0f; e.hpa = 1005.f;
  CHECK(apply_env(g, e, 1012.f) == RoomFeel::StormComing);
  CHECK(apply_env(g, e, 1006.f) == RoomFeel::Cozy);

  // 32.2 Grove RFID/NFC Amiibo-style cards (deterministic + 1/day per UID cooldown)
  NfcLog nlog;
  const uint8_t uid1[4] = {0x04, 0xA1, 0xB2, 0xC3};
  const uint8_t uid2[7] = {0x04, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
  const NfcGift r1 = apply_nfc_tap(g, nlog, uid1, 4, 10);
  CHECK(r1 != NfcGift::None);
  CHECK(apply_nfc_tap(g, nlog, uid1, 4, 10) == NfcGift::None);  // same day blocked
  CHECK(apply_nfc_tap(g, nlog, uid1, 4, 11) == r1);             // next day deterministic!
  CHECK(apply_nfc_tap(g, nlog, uid2, 7, 10) != NfcGift::None);  // different card works same day
  CHECK(apply_nfc_tap(g, nlog, nullptr, 0, 10) == NfcGift::None);
}
// The Cardputer's keyboard: the chip sends one byte for a key going down or up.
static uint8_t key_raw(int x, int y, bool down) { return uint8_t((down ? 0x80 : 0) | (x / 2 * 10 + y + (x & 1) * 4 + 1)); }
static void cardputer_keyboard() {
  Keys k;
  CHECK(key_buttons(k) == 0);
  key_event(k, key_raw(13, 2, true));  // Enter
  CHECK(key_buttons(k) == KEY_A);
  key_event(k, key_raw(0, 1, true));  // Tab, held with it
  CHECK(key_buttons(k) == (KEY_A | KEY_B));
  key_event(k, key_raw(13, 2, false));
  key_event(k, key_raw(0, 1, false));
  CHECK(key_buttons(k) == 0);
  const struct { int x, y; uint8_t want; } map[] = {{11, 3, KEY_B},          {0, 0, KEY_C},     {13, 0, KEY_C},     {13, 3, KEY_A | KEY_B},
                                                   {10, 3, KEY_LEFT},       {12, 3, KEY_RIGHT}, {2, 2, KEY_LEFT},  {4, 2, KEY_RIGHT},
                                                   {5, 1, 0}};
  for (const auto &m : map) {
    Keys one;
    key_event(one, key_raw(m.x, m.y, true));
    CHECK(key_buttons(one) == m.want);
    key_event(one, key_raw(m.x, m.y, false));
    CHECK(key_buttons(one) == 0);
  }
  Keys bad;
  key_event(bad, 0);     // the queue was empty
  key_event(bad, 0xFF);  // not a key
  CHECK(key_buttons(bad) == 0);
}

static void sprint33_cardputer_adv() {
  // 33.2 Keyboard shortcuts & direct pet chat
  Game g = island();
  Input ki{};
  CHECK(map_key_shortcut('f', ki) && ki.a == false);
  PetChat chat;
  for (const char *p = "I love you"; *p; p++) chat_type(chat, *p);
  char reply[48] = {};
  CHECK(chat_submit(g, chat, reply, sizeof reply) && strlen(reply) > 0 && g.heart > 1.f && g.speak_line);

  // 33.2 Typing mini-game
  TypingGame tg;
  typing_start(tg, 42);
  CHECK(tg.active && tg.target[0] != 0);
  const uint16_t s0 = g.shop.shells;
  for (const char *p = tg.target; *p; p++) typing_key(g, tg, *p);
  CHECK(!tg.active && tg.won && g.shop.shells == s0 + 15);

  // 33.3 Polyphonic / formant PCM Animalese renderer (ES8311)
  int16_t pcm[256] = {};
  pcm_render_animalese("hello!", 0, 2, 12345, 16000, pcm, 256, 0.01f);
  int peak = 0;
  for (int16_t v : pcm) peak = std::max(peak, std::abs(int(v)));
  CHECK(peak > 1000 && peak <= 30000);

  // 33.4 MicroSD Mod Pack parser (hostile caps + valid parse)
  ModPack mp{};
  const char *good_mod = R"({"title":"Neon Synth","accent":65504,"shells":99})";
  CHECK(parse_mod_pack(good_mod, strlen(good_mod), mp) && mp.valid && !strcmp(mp.title, "Neon Synth") && mp.bonus_shells == 50);
  CHECK(!parse_mod_pack(good_mod, 4096, mp));  // oversized rejected

  // 33.5 Atomic Chunked ESP-NOW Pet Transfer (Cardputer-Adv <-> Plus2 Pokéwalker)
  Game walker = island(); walker.id = 777; walker.critters = 0x05; walker.shop.shells = 321;
  uint8_t raw[SAVE_SIZE]; pack(walker, 1700001234, raw);
  TransferTx tx; transfer_tx_init(tx, raw, SAVE_SIZE, 0xCAFEBABEu);
  TransferRx rx; transfer_rx_init(rx);
  // Deliver out-of-order + duplicate chunks; verify source stays intact until final ACK
  for (int i = tx.total - 1; i >= 0; i--) {
    uint8_t pkt[80] = {};
    const size_t n = transfer_tx_chunk(tx, i, pkt);
    CHECK(n > 12);
    CHECK(transfer_rx_chunk(rx, pkt, n));
  }
  uint8_t out_save[SAVE_SIZE] = {};
  uint32_t ack_token = 0;
  CHECK(transfer_rx_finish(rx, out_save, SAVE_SIZE, ack_token) && ack_token == 0xCAFEBABEu);
  Game arrived; int64_t when = 0;
  CHECK(unpack(out_save, SAVE_SIZE, arrived, when) && arrived.id == 777 && arrived.critters == 0x05 && arrived.shop.shells == 321);
  // Corrupted transfer must fail CRC and never commit
  TransferRx bad; transfer_rx_init(bad);
  uint8_t pkt0[80] = {}; size_t n0 = transfer_tx_chunk(tx, 0, pkt0);
  pkt0[14] ^= 0xFF;  // corrupt payload
  transfer_rx_chunk(bad, pkt0, n0);
  CHECK(!transfer_rx_finish(bad, out_save, SAVE_SIZE, ack_token));
}
static void sprint35_voice_stream() {
  // IMA-ADPCM 4:1 encode/decode roundtrip on a 440 Hz sine wave at 8 kHz
  int16_t src[160], dst[160] = {};
  for (int i = 0; i < 160; i++) src[i] = int16_t(12000.f * std::sin(2.f * 3.14159f * 440.f * i / 8000.f));
  AdpcmState enc, dec;
  uint8_t packed[80] = {};
  const size_t nbytes = adpcm_encode(enc, src, 160, packed, sizeof packed);
  CHECK(nbytes == 80);
  const int nsamp = adpcm_decode(dec, packed, nbytes, dst, 160);
  CHECK(nsamp == 160);
  long err = 0;
  for (int i = 10; i < 160; i++) err += std::abs(int(src[i]) - int(dst[i]));
  CHECK(err / 150 < 1500);  // faithful 4-bit ADPCM reconstruction

  // the recording goes to the Hub in binary pieces: 'V', flags (1 first, 2 last), ADPCM
  std::vector<uint8_t> rec(3000);
  for (size_t i = 0; i < rec.size(); i++) rec[i] = uint8_t(i * 7);
  uint8_t piece[1602];
  size_t off = 0;
  CHECK(voice_piece(rec.data(), rec.size(), off, piece, sizeof piece) == 1602 && piece[0] == 'V' && piece[1] == 1 && off == 1600 && piece[2] == rec[0]);
  CHECK(voice_piece(rec.data(), rec.size(), off, piece, sizeof piece) == 1402 && piece[1] == 2 && off == 3000 && piece[2] == rec[1600]);
  CHECK(voice_piece(rec.data(), rec.size(), off, piece, sizeof piece) == 0);
  off = 0;
  CHECK(voice_piece(rec.data(), 10, off, piece, sizeof piece) == 12 && piece[1] == 3);
  off = 0;
  CHECK(voice_piece(rec.data(), 10, off, piece, 2) == 0);  // no room for any sound
}
static void voice_sleep() {  // "sleep": a nap, if he is tired at all
  Game g = island();
  HubMsg m;
  const char *c = R"({"type":"ctrl","cmd":"sleep","arg":0,"say":""})";
  g.energy = 50;
  CHECK(read_hub(c, strlen(c), m) && apply_ctrl(g, m) && g.nap);
  g = island(); g.energy = 5;
  CHECK(apply_ctrl(g, m) && !g.nap && g.emote_t > 0);
}
static void sprint36_hub_tunes() {
  static HubMsg m;
  auto hear = [&](const std::string &j) { return read_hub(j.data(), j.size(), m); };
  const std::string one = "mine:d=4,b=60:c,d,e";
  CHECK(hear("{\"type\":\"tune\",\"tune\":\"" + one + "\"}") && m.kind == HubMsg::Tune && m.len == one.size() && !strcmp((const char *)m.data, one.c_str()));
  CHECK(hear("{\"type\":\"tune\",\"tune\":\"\"}") && m.kind == HubMsg::Tune && m.len == 0 && !m.data[0]);  // forget it
  CHECK(!hear("{\"type\":\"tune\"}"));
  CHECK(!hear("{\"type\":\"tune\",\"tune\":\"hello\"}"));
  CHECK(!hear("{\"type\":\"tune\",\"tune\":\"" + one + std::string(TUNE_TEXT, ' ') + "\"}"));  // too long
}

static void body_shape() {  // S6.16: how he is kept shows
  Game g = island(); CHECK(build(g) == Build::Plain && g.weight == 0 && g.fit == 0);
  for (int i = 0; i < 6; i++) { g.hunger = 25; g.full = 0; use(g, Tool::Apple); run(g, {}, 8); }
  CHECK(g.weight >= 30 && build(g) == Build::Chubby);
  const float heavy = g.weight;
  Input walk; walk.steps = 1000; for (int i = 0; i < 5; i++) update(g, walk, .05f);
  CHECK(g.weight < heavy - 30 && g.fit >= 40 && build(g) == Build::Athletic);
  elapse(g, 4 * 86400, 12); CHECK(g.fit == 0 && build(g) == Build::Slim);  // left alone, muscle goes and he gets thin
  g = island(); g.hunger = 80; run(g, {}, 600); CHECK(g.weight < 0);  // hungry, he gets thin
  g.weight = -40; CHECK(build(g) == Build::Slim);
  g = island(); g.fit = 0; const float was = g.weight; use(g, Tool::Ball); run(g, {}, 20); CHECK(g.fit > 0 && g.weight < was);  // the ball is sport
  // each one looks different; a baby is a baby
  std::vector<decltype(pic(g))> seen;
  g = aged(30);
  for (auto wf : {std::pair<float, float>{0, 0}, {50, 0}, {-50, 0}, {0, 60}}) { Game o = g; o.weight = wf.first; o.fit = wf.second; auto p = pic(o); for (auto &q : seen) CHECK(q != p); seen.push_back(p); }
  g = aged(1); Game fat = g; fat.weight = 80; CHECK(pic(g) == pic(fat));
  // it is saved; older saves start plain
  g = island(); g.weight = -37; g.fit = 62; uint8_t b[SAVE_SIZE]; pack(g, 1, b); Game r; int64_t w;
  CHECK(b[0] == 17 && unpack(b, sizeof b, r, w) && r.weight == -37 && r.fit == 62);
  b[0] = 13; CHECK(unpack(b, sizeof b, r, w) && r.weight == 0 && r.fit == 0);
}
static void together_play() {  // docs/specs/parties.md T1..T4
  Game alone = island();
  CHECK(!together(alone));
  Game g = island(); visit(g, false, 9); run(g, {}, 3); CHECK(together(g));
  Game r = island(); r.invited = true; run(r, {}, 3); CHECK(r.guest > 0 && !together(r));  // the robot is not a friend
  // the ball goes back and forth; he stays where he is
  Game p = g; use(p, Tool::Ball); CHECK(p.play == Play::Pass && !p.ball.on);
  const float x = p.x; const auto first = pic(p); run(p, {}, 1); CHECK(pic(p) != first); run(p, {}, 2); CHECK(p.play == Play::Pass && std::fabs(p.x - x) < 1);
  run(p, {}, 5); CHECK(p.play == Play::None && p.fetched == alone.fetched + 1);
  Game solo = alone; use(solo, Tool::Ball); CHECK(solo.ball.on && solo.play == Play::None);  // alone, as before
  // more than alone, and it counts for the friendship, once a visit
  Game a = alone, b = g; a.fun = b.fun = a.love = b.love = 80; a.lonely = b.lonely = 50;
  b.l.friends[0] = 9; b.l.close[0] = 1;
  use(a, Tool::Ball); use(b, Tool::Ball); run(a, {}, 10); run(b, {}, 10);
  CHECK(b.fun < a.fun && b.lonely < a.lonely && b.l.close[0] == 2);
  use(b, Tool::Ball); run(b, {}, 10); CHECK(b.l.close[0] == 2);
  // he stops, they stop
  Game s = g; use(s, Tool::Ball); s.guest = 0; run(s, {}, .1f); CHECK(s.play == Play::None);
  // guitar: a duet, two voices taking turns
  const Input noon = day(14); Game q = schooled(80, noon); Game own = q; visit(q, false, 9); run(q, noon, 3); go(q, Go::Guitar, noon); CHECK(q.hobby == Hobby::Guitar && q.hobby_t > 0 && q.song == &duet_tune());
  int low = 0, high = 0; for (int i = 0; i < duet_tune().count; i++) { const int hz = duet_tune().n[i].hz; low += hz && hz < 1000; high += hz >= 1000; }
  CHECK(low >= 8 && high >= 8);
  go(own, Go::Guitar, noon); CHECK(own.hobby_t > 0 && own.song != &duet_tune());
  // your own tune stays yours, and the friend still gets the fun of it
  Game v = schooled(80, noon); visit(v, false, 9); run(v, noon, 3); v.l.friends[0] = 9; v.l.close[0] = 1; Song mine; CHECK(read_song("mine:d=4,b=60:c,d,e", mine));
  Input with = noon; with.own = &mine; go(v, Go::Guitar, with); CHECK(v.song == &mine); CHECK(v.l.close[0] == 2);
  // a blow, and both chase the gust
  Game w = g; Input blow; blow.blow = true; update(w, blow, .05f); CHECK(w.play == Play::Chase);
  const float at0 = w.x, f0 = w.guest_x; run(w, {}, 1); CHECK(std::fabs(w.x - at0) > 10 && std::fabs(w.guest_x - f0) > 10); run(w, {}, 5); CHECK(w.play == Play::None);
  // left to themselves they start a game, once a visit
  Game o = island(); visit(o, false, 9); bool began = false; for (int k = 0; k < 1100; k++) { update(o, {}, .05f); began |= o.play != Play::None; o.hunger = o.energy = o.fun = o.love = 30; o.lonely = 0; } CHECK(began);
  // not asleep, not cross, and never at night
  Game z = g; z.asleep = true; CHECK(!together(z));
  Game c = g; c.temper = 90; CHECK(!together(c));
  Game n = island(); n.l.wed = true; n.l.sweet = 9; CHECK(together(n)); run(n, at(23), 60); CHECK(n.asleep && !together(n) && n.play == Play::None);
}
static void groups() {  // sprint 49: parties
  const Input i = day(14);
  Game g = schooled(80, i); const Kin F[] = {9, 14, 19, 24}; for (int a = 0; a < 4; a++) { g.l.friends[a] = F[a]; g.l.close[a] = uint8_t(a == 1 ? 1 : 2 + a); }
  Kin who[GUESTS] = {}; CHECK(party_guests(g, who) == 3 && who[0] == 24 && who[1] == 19 && who[2] == 9);  // the closest three
  Game lone = schooled(80, i); CHECK(party_guests(lone, who) == 0);
  go(g, Go::Party, i); CHECK(g.feast);
  Game v = g; v.guest = 40; v.who = 14; v.guest_in = v.inside; CHECK(party_guests(v, who) == 3 && who[0] == 14);  // one already here is a guest
  Game moved = v; moved.guest_x += 40; CHECK(pic(v) == pic(moved));  // and is there once, in the line
  Game three = g; three.l.friends[1] = NOBODY; CHECK(pic(g) == pic(three));  // the fourth stays home
  // a line dance, then a song, then the ball goes round
  Game p = g; int turns[3] = {}; bool sang = false, threw = false, stepped = false; Turn last = Turn::Dance; bool order = true;
  for (int k = 0; k < 600 && p.party > 0; k++) {
    update(p, i, .05f); if (p.party <= 0) break;
    const Turn now = party_turn(p); turns[int(now)]++; order &= now >= last; last = now;
    sang |= now == Turn::Song && p.sound == Sound::Sing; threw |= now == Turn::Ball && p.sound == Sound::Yip; stepped |= party_step(p) != 0;
    CHECK(now == Turn::Dance || party_step(p) == 0);
    p.sound = Sound::None;
  }
  CHECK(order && turns[0] > 60 && turns[1] > 60 && turns[2] > 60 && sang && threw && stepped);
  // with no company nothing changes
  Game n = lone; go(n, Go::Party, i); for (int k = 0; k < 300; k++) { update(n, i, .05f); CHECK(party_turn(n) == Turn::Dance && party_step(n) == 0); }
  // the family is company too
  Game f = lone; f.l.wed = true; f.l.sweet = 9; go(f, Go::Party, i); run(f, i, 10); CHECK(party_turn(f) == Turn::Song);
}
static void coming_along() {  // sprint 48: the friend goes out with him
  const Input noon = day(14);
  Game g = schooled(80, noon); visit(g, false, 9); run(g, noon, 3); g.l.friends[0] = 9; g.l.close[0] = 1;
  Game m = g; go(m, Go::Activity, noon); run(m, noon, 2); CHECK(m.activity.menu && !m.activity.along);
  Game gone = m; run(gone, noon, 30); CHECK(gone.scene == Scene::None && gone.l.close[0] == 1);  // only looking does not count, and it stays closed
  press(m, true, noon); CHECK(!m.activity.menu && m.activity.along && m.l.close[0] == 2);
  Game no = m; no.activity.along = false; CHECK(pic(m) != pic(no));  // and is drawn there
  Game s = schooled(80, noon); go(s, Go::Activity, noon); run(s, noon, 2); press(s, true, noon); CHECK(s.scene == Scene::Activity && !s.activity.along);
  Game x = g; x.temper = 90; activity::enter(x, activity::Aquarium); CHECK(!x.activity.along);
  // beside him at the easel, the kite, the stars and the pond
  for (Go what : {Go::Paint, Go::Kite, Go::Stars, Go::Fish}) {
    const Input when = what == Go::Stars ? day(20) : noon;  // stars take a dark sky
    Game h = g; h.guest_x = h.x + 200;
    go(h, what, when); for (int k = 0; k < 600 && h.hobby_t <= 0 && h.casts <= 0; k++) update(h, when, .05f);
    run(h, when, 5);  // she walks over
    CHECK(h.hobby_t > 0 || h.casts > 0 || h.haul_t > 0);
    CHECK(std::fabs(h.guest_x - h.x) > 20 && std::fabs(h.guest_x - h.x) < 50);
    CHECK(h.l.close[0] == 2);
    if (what == Go::Paint) { CHECK(h.inside && h.guest_in); run(h, noon, 30); CHECK(h.hobby_t <= 0 && !h.guest_in); }  // in to paint, out again
  }
}
int main() {
  claude(); buddy();
  asked(); colleague(); gifs(); folder(); claude_screen();
  brain(); paging(); box(); moments(); big_days(); mail(); visit();
  feasts(); decorating(); visiting_feasts(); ghosts_and_bunny();
  other_seasons(); egg_hunt(); eggs(); sleep(); walks(); drives(); food(); fetching(); stuffed(); emotes(); petting(); tools(); menu_names(); moods(); switches(); greeting(); saving(); sensing(); clocks(); noticing(); polaroid(); camera();
  forms(); form_brain(); supply(); weather(); portal(); codes(); setup(); home(); growing(); mementos(); talking(); corners(); bottom(); sea(); fish(); character(); nature();
  Game g = island(); auto a = pic(g); g.species = 1; CHECK(a != pic(g));
  stages(); school(); ship(); company(); parties(); coming_along(); groups(); songs(); happy_tunes(); tune_box(); hobbies(); flying(); trips(); love(); family(); family_rules(); cut_short(); graduates(); family_seen(); looks(); scenery(); save6();
  hub(); pet_ids(); outdoors_hud(); menus(); tastes(); learning(); quirks(); saving_habits();
  five_numbers(); born_different(); shaped_by_you(); fussy(); says_why(); grows_deep(); full_tree(); tree_travels(); garden_tree(); old_saves();
  long_trip_plan(); long_trip_offline(); long_trip_call_home(); long_trip_personality(); long_trip_clock_and_photos();
  shop_shells(); shop_buy_and_wear(); shop_things_and_gifts(); village_life(); brain_guard(); games_and_wheels(); power_seasons_and_offline(); maker_item(); walk_in_places(); caves_10000(); ai_place(); written_postcard(); daily_activities_24(); outing_menu(); growth_rate_and_rng(); animalese_voice(); sprint28_sensors_comfort(); sprint29_pokewalker_sky(); sprint30_evo_shiny(); sprint31_beam_streetpass_radar(); sprint32_ir_grove(); sprint33_cardputer_adv(); cardputer_keyboard(); sprint35_voice_stream(); sprint36_hub_tunes(); body_shape(); voice_sleep(); asked_for_a_tune(); together_play();
  puts("all tests passed");
}
