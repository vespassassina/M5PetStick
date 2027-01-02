// Writes preview frames as PPM.
#include "../core/pack.h"
#include "../core/photo.h"
#include "../core/emote.h"
#include "../core/draw.h"
#include "../core/game.h"
#include "../core/life.h"
#include "../core/song.h"
#include "../core/feast.h"
#include "../core/qr.h"
#include <cstdio>
#include <string>
static uint16_t fb[W * H];
static void shot(const Game &g, const Input &in, const char *name) {
  render(g, in, fb);
  FILE *f = fopen((std::string("sim/out/") + name + ".ppm").c_str(), "wb");
  fprintf(f, "P6 %d %d 255\n", W, H);
  for (uint16_t p : fb) {
    unsigned char c[3] = {(unsigned char)((p >> 11) * 255 / 31), (unsigned char)((p >> 5 & 63) * 255 / 63),
                          (unsigned char)((p & 31) * 255 / 31)};
    fwrite(c, 1, 3, f);
  }
  fclose(f);
}
static Game at(int species, float x) {  // a content pet
  Game g;
  g.screen = Screen::Island;
  g.species = species;
  g.x = g.goal = x;
  g.t = 1.3f;
  g.hunger = g.energy = g.fun = g.love = 10;
  return g;
}
static void sheet() {  // the menus' icons, which png.py hands to the Hub
  draw::Canvas c{fb};
  draw::guide_sheet(c);
  const int w = 10 * draw::GUIDE_W, h = draw::GUIDE_ROWS * draw::GUIDE_H;
  FILE *f = fopen("sim/out/guide.sheet", "wb");
  fprintf(f, "P6 %d %d 255\n", w, h);
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    const uint16_t p = fb[y * W + x];
    unsigned char c[3] = {(unsigned char)((p >> 11) * 255 / 31), (unsigned char)((p >> 5 & 63) * 255 / 63),
                          (unsigned char)((p & 31) * 255 / 31)};
    fwrite(c, 1, 3, f);
  }
  fclose(f);
}
// Him at every age and in every shape, for each of the 32 looks. The Hub shows them on the Life tab.
static void growth() {
  constexpr int S = 48, AGES = 6, COLS = AGES + 4, KINS = SPECIES * COATS;
  FILE *f = fopen("sim/out/growth.sheet", "wb");
  fprintf(f, "P6 %d %d 255\n", COLS * S, KINS * S);
  for (int k = 0; k < KINS; k++) {
    draw::Canvas c{fb};
    for (int i = 0; i < COLS; i++) {
      c.x0 = i * S % W, c.y0 = i * S / W * S, c.x1 = c.x0 + S, c.y1 = c.y0 + S;
      c.rect(c.x0, c.y0, S, S, draw::C(0x3b477d));
      const int x = c.x0 + S / 2, y = c.y0 + 28, st = i < AGES ? i : Grown;
      const Build b = i < AGES ? Build::Plain : Build(i - AGES);
      draw::creature(c, Kin(k), x, y, false, false, false, 0, 0, draw::Face::Normal, st | int(b) << 4);
      draw::dress(c, Kin(k), x, y, st, false);
    }
    for (int y = 0; y < S; y++) for (int i = 0; i < COLS; i++) for (int x = 0; x < S; x++) {
      const uint16_t p = fb[(i * S / W * S + y) * W + i * S % W + x];
      unsigned char c3[3] = {(unsigned char)((p >> 11) * 255 / 31), (unsigned char)((p >> 5 & 63) * 255 / 63),
                             (unsigned char)((p & 31) * 255 / 31)};
      fwrite(c3, 1, 3, f);
    }
  }
  fclose(f);
}
int main() {
  sheet();
  growth();
  Game g;
  Input day, night;
  night.hour = 23;
  day.now.mo = night.now.mo = 7;
  night.now.h = 23;
  g.species = 1;
  shot(g, day, "01-eggs");
  g.screen = Screen::Hatch; g.hatch = 1.4f; shot(g, day, "02-crack");
  g = at(0, 180); shot(g, day, "03-content");
  g.hunger = 80; g.apples[0] = {225, 108, true}; shot(g, day, "04-hungry");
  g = at(1, 360); g.energy = 80; shot(g, day, "05-tired");
  g = at(2, 560); g.fun = 80; shot(g, day, "06-play");
  g = at(1, 400); g.love = 80; g.front = true; shot(g, day, "07-love");
  g = at(1, 360); g.tools = 3; g.tool = Tool::Ball; shot(g, day, "08-tools");
  g.tools = 0; g.ball = {410, 90, 0, 0, 360, true, false}; shot(g, day, "09-ball");
  g.ball.held = true; shot(g, day, "10-fetch");
  g = at(0, 360); g.refuse = 1; shot(g, day, "11-full");
  g = at(1, 360); g.greet = 1; g.front = true; shot(g, day, "12-greet");
  g = at(1, 360); g.sulk = 5; g.grass = 1; shot(g, day, "13-sulk");
  g.sulk = 0; g.hug = 2; g.front = true; shot(g, day, "14-hug");
  Input low = day; low.battery = 9;
  g = at(2, 360); g.t = .5f; shot(g, low, "15-battery");
  g = at(1, BED); g.inside = g.asleep = true; g.smile = 1; shot(g, night, "16-night");
  g.screen = Screen::Clock; g.field = 1; shot(g, day, "17-clock");
  Input w = day;
  g = at(2, 520);
  w.sky = Sky::Rain; shot(g, w, "18-rain");
  w.sky = Sky::Snow; shot(g, w, "19-snow");
  w.sky = Sky::Fog; shot(g, w, "20-fog");
  w.sky = Sky::Overcast; shot(g, w, "21-overcast");
  w.sky = Sky::Clear; w.hour = 19; shot(g, w, "22-dusk");
  w = night; w.sky = Sky::Snow; shot(g, w, "23-snow-night");
  w.sky = Sky::Storm; g.t = 9.1f; shot(g, w, "24-storm-night");
  uint8_t code[QR * QR];
  qr("WIFI:T:WPA;S:M5PetStick;P:40718265;;", code);
  g = at(1, 360); g.screen = Screen::Setup;
  w = day; w.qr = code; w.code = 40718265; shot(g, w, "25-setup");
  w.link = Link::Busy; shot(g, w, "26-setup-busy");
  w.link = Link::Ok; shot(g, w, "27-setup-ok");
  w.link = Link::Bad; shot(g, w, "28-setup-bad");
  // his home, at each stage
  const float days[4] = {.5f, 1.5f, 4, 8};
  auto home = [&](int level, float x) {
    Game h = at(1, x);
    h.inside = true;
    h.life = days[level] * 86400;
    h.kept = level == 3 ? 255 : level == 2 ? 0x37 : level == 1 ? 3 : 1;
    return h;
  };
  int n = 29;
  auto next = [&](const char *what) { return std::to_string(n++) + "-" + what; };
  for (int l = 0; l < 4; l++)
    for (float x : {SOFA, SHELF, BED}) shot(home(l, x), day, next(("home" + std::to_string(l)).c_str()).c_str());
  for (int l = 0; l < 4; l++) { g = home(l, BED); g.asleep = true; shot(g, night, next("asleep").c_str()); }
  for (int l : {0, 3}) for (int k = 0; k < 4; k++) { g = home(l, BED); g.asleep = true; g.t = 12.3f + k * 16; shot(g, night, next("dream").c_str()); }
  for (int l : {0, 3}) for (float x : {SOFA, FIRE, SHELF, STOVE}) { g = home(l, x); g.doing = 5; shot(g, day, next("busy").c_str()); }
  for (int l : {1, 2}) { g = home(l, FIRE); g.doing = 5; shot(g, night, next("evening").c_str()); }
  g = home(2, SOFA); w = day; w.sky = Sky::Rain; shot(g, w, next("rain-in").c_str());
  g = home(3, FIRE); g.party = 3; g.front = true; shot(g, day, next("new").c_str());
  g = home(2, SHELF); g.found = 2; g.gift = Keep::Snow; shot(g, day, next("found").c_str());
  g = home(2, DOOR); g.door = .25f; shot(g, day, next("wipe").c_str());
  for (int l = 0; l < 4; l++) { g = at(l % 3, 330); g.life = days[l] * 86400; shot(g, l == 3 ? night : day, next("hut").c_str()); }
  for (int s = 0; s < 3; s++) { g = at(s, 240); g.life = 8 * 86400; g.talk = 1; g.t = 1.2f; shot(g, day, next("grown").c_str()); }
  // the bottom button, and the sea
  g = at(1, 360); g.going = true; g.tools = 3;
  for (Go w : {Go::Door, Go::Play, Go::Party, Go::Boat, Go::School}) { g.pick = w; shot(g, day, next("group").c_str()); }
  g.sub = true;
  for (Go w : {Go::Door, Go::Boat, Go::Dance}) { g.pick = w; shot(g, day, next("go").c_str()); }
  g.pick = Go::Play; g.back = true; shot(g, day, next("goback").c_str()); g.back = false;
  g.sweep = SWEEP / 2; shot(g, day, next("goslide").c_str()); g.sweep = 0; g.sub = false;
  g.tools = 0; g.dance = 3; shot(g, day, next("dance").c_str());
  g = at(0, JETTY); g.finds = 0xFFF; shot(g, day, next("jetty").c_str());
  for (float x : {130, 230, 420, 540}) { g.x = x; shot(g, day, next("finds").c_str()); }
  g = at(1, JETTY); g.span = 600; g.trip = 580; g.way[0] = 1; g.way[1] = 3; shot(g, day, next("which").c_str());
  g.way[0] = 0; g.way[1] = 2; shot(g, night, next("which").c_str());
  for (int p = 0; p < 4; p++) { g.place = p; g.trip = 330 - p * 60; g.t = 3; shot(g, p == 3 ? night : day, next("sea").c_str()); }
  g.place = 1; g.trip = 260; g.t = 23.8f; g.going = true; g.tools = 2; shot(g, day, next("dolphin").c_str());
  g.asleep = true; g.tools = 0; shot(g, night, next("sea-night").c_str());
  g = at(0, JETTY);
  for (int i = 0; i < FINDS; i++) { g.species = i % 3; g.place = i / 3; g.card = i + 1; g.life = i * 86400; shot(g, day, next("card").c_str()); }
  // it grows, and the pond
  n = 200;
  g = at(1, 360); g.going = g.sub = true; g.tools = 3; g.pick = Go::Fish; shot(g, day, next("gofish").c_str());
  auto pond = [&] { Game f = at(1, POND); f.casts = 2; f.line = 4; return f; };
  g = pond(); shot(g, day, next("fish").c_str()); shot(g, night, next("fish").c_str());
  for (float t : {.4f, 3.f, 4.5f, 9.f, 13.f, 17.f}) { g = pond(); g.bite = BITE - t; g.pulls = t > 8 ? t > 14 ? 2 : 1 : 0; g.t = 3 + t; shot(g, day, next("fishbite").c_str()); }
  g = pond(); g.bite = 12; g.pulls = 1; g.pull_t = .35f; shot(g, day, next("fishpull").c_str());
  for (float t : {.2f, 1.2f}) { g = pond(); g.lost = LOST - t; g.t = 3 + t; shot(g, day, next("fishlost").c_str()); }
  for (int k = 1; k <= 7; k++) for (float t : {1.f, 1.35f, 2.8f, 4.3f}) {  // he knows you are there
    g = at(k % 3, 300); g.aside = Aside(k); const float all = aside_length(g.aside); if (t > all) continue;
    g.aside_t = all - t; g.t = 3 + t; shot(g, day, next("aside").c_str());
  }
  g = at(0, 300); g.slide = 80; shot(g, day, next("slide").c_str());
  {  // polaroids
    static uint16_t full[W * H], small[THUMB_W * THUMB_H];
    g = at(1, 380); g.hold_b = 1; shot(g, day, next("photo").c_str());
    g = at(1, 380); g.aside = Aside::Camera; g.aside_t = 1.5f; shot(g, day, next("photo").c_str());
    const Game p = pose(g); render(p, day, full); thumb(full, small); shot(p, day, next("photo").c_str());
    Input i = day; i.thumb = small; i.photos = 12; i.photo = full; g = at(1, 380);
    for (float t : {.3f, 1.2f, 2.8f}) { g.print_t = PRINT - t; shot(g, i, next("photo").c_str()); }
    Shot s{}; s.year = 2026; s.month = 12; s.day = 30; s.who = uint8_t(Snap::Him); i.shot = &s; g.print_t = 0; g.screen = Screen::Album; g.page = 2; shot(g, i, next("album").c_str());
    g.screen = Screen::Island; g.going = g.sub = true; g.tools = 3; g.pick = Go::Album; shot(g, i, next("photo").c_str());
  }
  g = pond(); g.haul = 3; g.haul_t = HAUL - .3f; shot(g, day, next("fishout").c_str());
  for (int k = 0; k < 4; k++) { g = pond(); g.haul = k + 1; g.haul_t = 2; g.species = k % 3; shot(g, day, next("haul").c_str()); }
  for (int mo : {1, 4, 7, 10}) { w = day; w.now.mo = mo; g = at(2, 200); g.finds = 0; shot(g, w, next("season").c_str()); g.x = 430; w.hour = mo == 4 ? 23 : 12; g.finds = 0xFF; shot(g, w, next("season").c_str()); }
  for (int d : {2, 6, 10, 14, 18, 22, 26, 29}) { w = night; w.now.y = 2026; w.now.d = d; shot(at(0, 560), w, next("moon").c_str()); }
  for (int f : {0, 3, 0x1F, 0xFF, 0xFFF}) for (float x : {90, 230}) { g = at(1, x); g.finds = f; shot(g, day, next("isle").c_str()); shot(g, night, next("isle").c_str()); }
  for (int f : {1, 2}) for (int s = 0; s < 3; s++) { g = at(s, 380); g.life = 8 * 86400; g.form = f; shot(g, day, next("form").c_str()); }
  for (int t : {5, 15}) { g = at(1, JETTY); g.trips = t; g.life = 8 * 86400; g.form = 1; shot(g, day, next("sail").c_str()); g.span = 600; g.trip = 300; g.place = 1; shot(g, day, next("sail").c_str()); }
  for (int l : {0, 3}) for (int d : {0, 5, 15}) { g = home(l, STOVE); g.doing = 5; g.cooked = d; g.form = 2; shot(g, day, next("dish").c_str()); }
  for (int l = 0; l < 4; l++) { g = home(l, DOOR); g.trophies = l == 0 ? 1 : 15; g.learnt = l == 1; g.heart = l == 1; g.form = 1; shot(g, day, next("trophy").c_str()); }
  Input post = day, late = night; post.mail = late.mail = "Dinner is at 8. Bring the wine, please :) StackChan says hello!"; post.unread = late.unread = 1;
  for (float x : {90, 380, 700}) { shot(at(1, x), post, next("mail").c_str()); shot(at(1, x), late, next("mail").c_str()); }
  g = home(2, SOFA); shot(g, post, next("mail").c_str()); g = home(2, BED); g.asleep = true; shot(g, late, next("mail").c_str());
  g = at(1, 380); g.asleep = true; shot(g, late, next("mail").c_str());
  g = at(1, JETTY); g.span = 600; g.trip = 300; g.place = 1; shot(g, post, next("mail").c_str()); shot(g, late, next("mail").c_str());
  g = at(0, 380); g.screen = Screen::Mail; shot(g, post, next("letter").c_str());
  for (Claude k : {Claude::Idle, Claude::Working, Claude::Waiting, Claude::Done}) {
    Input i = day; i.claude = k;
    g = at(1, 380); g.work = k == Claude::Working; g.front = g.work; g.cheer = k == Claude::Done; shot(g, i, next("claude").c_str());
    g = home(2, 160); g.work = k == Claude::Working; g.front = g.work; shot(g, i, next("claude").c_str());
  }
  { Input i = late; i.claude = Claude::Waiting; g = home(2, BED); g.asleep = true; shot(g, i, next("claude").c_str());
    i = post; i.claude = Claude::Waiting; g = at(1, JETTY); g.span = 600; g.trip = 300; g.place = 1; shot(g, i, next("claude").c_str());
    g = at(1, 60); g.guest = 30; g.guest_x = 106; shot(g, i, next("claude").c_str());
    i = day; i.pair = 40718; shot(g, i, next("claude").c_str()); }
  post.mail = "ABCDEFGHIJKLM NOPQRSTUVWXYZ abcdefghijklm nopqrstuvwxyz 0123456789 !\"#$%&'()*+,-./ :;<=>?@[\\]^_`{|}~ and a second page"; shot(g, post, next("letter").c_str()); g.page = 1; shot(g, post, next("letter").c_str());
  for (int s = 0; s < 3; s++) for (const Input &i : {day, night}) { g = at(s, 380); g.guest = 30; g.guest_x = 426; g.dir = 1; shot(g, i, next("visit").c_str()); }
  g = at(1, 380); g.guest = 59.6f; g.guest_x = 334; g.dir = -1; shot(g, day, next("visit").c_str());
  for (int l : {0, 3}) { g = home(l, SOFA); g.guest = 28.2f; g.guest_in = true; g.guest_x = g.x + 46; g.dir = 1; shot(g, day, next("visit").c_str()); }
  // a whole life
  n = 400;
  auto who = [&](Kin k, float days, float x) { Game f = at(k / COATS, x); f.l.coat = k % COATS; f.life = days * 86400; f.l.stage = uint8_t(stage(f)); return f; };
  for (int s = 0; s < SPECIES; s++) for (int c : {0, 1, 2, 3}) { g = who(Kin(s * COATS + c), c == 0 ? .5f : c == 1 ? 2 : c == 2 ? 4 : 8, 640); g.front = c == 2; shot(g, day, next("kin").c_str()); }
  for (int s = 0; s < SPECIES; s++) for (int c : {0, 1, 2, 3}) { g = who(Kin(s * COATS + c), c < 2 ? 14 : 40, 640); g.form = 1 + c % 2; g.front = c > 1; g.asleep = c == 1; shot(g, c == 1 ? night : day, next("old").c_str()); }
  { Game e; for (int k = 0; k < 8; k += 2) { e.egg = k; for (int j = 0; j < 8; j++) e.nest[j] = Kin(j * COATS + (j + k) % 4); shot(e, k == 6 ? night : day, next("nest").c_str()); } }
  g = who(6 * COATS, 4, 380); g.going = g.sub = true; g.tools = 3; for (Go k : {Go::Door, Go::School, Go::Space}) { g.pick = k; g.l.ship = 1; shot(g, k == Go::Space ? night : day, next("life").c_str()); }
  for (const Input &i : {day, night}) { g = who(3 * COATS + 1, 4, 230); g.l.ship = 1; g.l.pasts = 8; for (int j = 0; j < PAST; j++) g.l.past[j] = Kin(j * COATS); shot(g, i, next("life").c_str()); g.boards = 40; shot(g, i, next("life").c_str()); }
  g = who(7 * COATS, 14, SHELF); g.inside = true; g.l.caps = 3; g.form = 2; shot(g, day, next("life").c_str()); shot(g, night, next("life").c_str());
  g = who(5 * COATS, 4, 380); g.scene = Scene::School; g.some = 6; g.more = 3; g.top = 9; g.bottom = 10; shot(g, day, next("school").c_str());
  g.told = 1; g.good = true; g.right = 1; shot(g, day, next("school").c_str()); g.good = false; g.minus = true; g.some = 9; g.more = 7; g.top = 2; g.bottom = 1; g.right = 2; shot(g, day, next("school").c_str());
  for (const Input &i : {day, night}) {  // what makes a day
    auto lad = [&](Kin k, float days, float x) { g = who(k, days, x); g.t = 3.3f; g.l.friends[0] = 5; g.l.friends[1] = 18; g.l.friends[2] = 27; g.l.friends[3] = 8; g.l.close[0] = 3; };
    lad(1, 4, 300); g.who = 5; g.guest = 32; g.guest_x = 346; shot(g, i, next("pal").c_str()); g.guest = 41; shot(g, i, next("pal").c_str()); g.guest = 59.5f; shot(g, i, next("pal").c_str());
    lad(1, 14, 300); g.who = 24; g.by_ship = true; g.guest = 25; g.guest_x = 346; shot(g, i, next("pal").c_str()); g.guest = 59.6f; shot(g, i, next("pal").c_str());
    lad(1, 7, 300); g.party = 12; g.feast = true; shot(g, i, next("feast").c_str()); g.t = 5.1f; Input y = i; y.now.mo = 12; y.now.d = 31; g.l.stage = Grown; shot(g, y, next("feast").c_str());
    lad(1, 14, 180); g.inside = true; g.party = 12; g.feast = true; shot(g, i, next("feast").c_str());
    for (int h = 0; h < HOBBIES - 1; h++) for (float left : {8.f, 2.5f}) { lad(9, 14, h == 0 ? EASEL : h == 1 ? GARDEN : h == 4 ? SCOPE : MEADOW); g.inside = h == 0; g.hobby = Hobby(h); g.hobby_t = left; g.l.hobby[h] = left < 5 ? 40 : 1; g.l.paints = left < 5 ? 2 : 0; shot(g, h == 4 ? night : i, next("fun").c_str()); }
    for (float x : {90.f, 340.f, 430.f}) { lad(9, 14, x); g.inside = true; g.l.paints = 4; shot(g, i, next("art").c_str()); }
    lad(9, 14, GARDEN + 20); g.l.hobby[1] = 90; shot(g, i, next("art").c_str()); lad(9, 14, PLANE - 30); shot(g, i, next("art").c_str());
    lad(9, 14, 380); g.going = g.sub = true; g.tools = 3; g.pick = Go::Paint; shot(g, i, next("art").c_str());
    for (float t : {.3f, 1.8f, 6.f, 17.f, 30.6f, 33.2f}) { lad(9, 14, PLANE); g.scene = Scene::Fly; g.scene_t = t; g.height = t < 1 ? 0 : t < 2 ? .3f : t < 30 ? .3f + t * .02f : t < 31 ? .5f : 0; g.climb = t < 1 || t > 32 ? 0 : t < 10 ? .4f : -.3f; g.right = int(t / 2); shot(g, i, next("fly").c_str()); }
  }
  for (const Input &i : {day, night}) for (float t : {.5f, 3.4f, 4.5f, 6.f, 8.4f}) { g = who(4 * COATS, 40, SHIP); g.scene = Scene::Space; g.scene_t = t; g.l.pasts = 2; g.l.past[0] = 0; g.l.past[1] = 5; shot(g, i, next("space").c_str()); }
  n = 700;
  for (const Input &i : {day, night}) {
    auto lad = [&](int k) { g = who(k, 14, PLANE); g.span = 600; g.way[0] = CITY; g.way[1] = CITY + 1; g.t = 2.3f; g.asleep = false; };
    for (int k = 0; k < CITIES; k++) { lad(k * COATS + k % 3); g.place = CITY + k; g.trip = 330; g.l.photo = k & 1; shot(g, i, next("city").c_str()); }
    for (int k = 0; k < CITIES; k += 2) { lad(9); g.way[0] = CITY + k; g.way[1] = CITY + k + 1; g.trip = 580; shot(g, i, next("air").c_str()); }
    lad(9); g.place = CITY + 1; g.trip = 500; shot(g, i, next("air").c_str()); g.trip = 430; shot(g, i, next("air").c_str()); g.trip = 40; g.asleep = i.hour == night.hour; shot(g, i, next("air").c_str());
    lad(9); g.place = CITY; g.trip = 330; g.snap = .3f; shot(g, i, next("air").c_str());
    for (int k = 0; k < CITIES; k++) { lad(9); g.card = FINDS + k + 1; g.l.photo = k & 1; if (i.hour == day.hour) shot(g, i, next("post").c_str()); }
    for (int d : {8, 14, 40}) { lad(9); g.life = d * 86400; g.inside = true; g.x = SHELF + 40; g.l.cities = d > 8 ? 255 : 5; shot(g, i, next("souvenirs").c_str()); }
    lad(9); g.going = g.sub = true; g.tools = 3; g.pick = Go::Trip; shot(g, i, next("suitcase").c_str());
  }
  n = 800;
  for (const Input &i : {day, night}) {  // the one he loves, and the small ones
    auto two = [&](float x, int kids) {
      g = who(9, 36, x); g.t = 3.3f; g.form = 1; g.l.sweet = 3 * COATS + 2; g.l.dates = 3; g.l.wed = 2; g.l.kids = uint8_t(kids);
      for (int k = 0; k < KIDS; k++) { g.l.kid[k] = Kin((k + 3) * COATS + k); g.l.kid_day[k] = uint16_t(36 - (2 - k) * 6 + (k == 2)); g.kid_x[k] = x + 46 + k * 22; g.kid_dir[k] = -1; }
      g.mate_x = x - 28; g.mate_dir = 1; g.asleep = false;
    };
    two(300, 0); g.l.wed = 0; g.l.dates = 1; g.who = g.l.sweet; g.guest = 30; g.guest_x = 346; shot(g, i, next("love").c_str());
    g.inside = g.guest_in = true; g.x = 180; g.guest_x = 226; shot(g, i, next("love").c_str());
    two(300, 0); g.party = 12; g.feast = g.wedding = true; g.l.friends[0] = 5; g.l.friends[1] = 18; shot(g, i, next("love").c_str());
    two(180, 2); g.inside = true; g.party = 12; g.feast = g.wedding = true; shot(g, i, next("love").c_str());
    two(300, 2); shot(g, i, next("love").c_str()); two(300, 3); g.life = 60 * 86400; g.moving = g.mate_moving = g.kid_moving[0] = g.kid_moving[1] = true; shot(g, i, next("love").c_str());
    two(BED - 60, 3); g.inside = true; shot(g, i, next("love").c_str());
    two(BED, 3); g.life = 60 * 86400; g.inside = g.asleep = true; shot(g, i, next("love").c_str());
    two(SHIP, 3); g.l.ship = 1; g.boards = 30; shot(g, i, next("love").c_str()); two(SHIP, 3); g.scene = Scene::Space; g.scene_t = 3.4f; shot(g, i, next("love").c_str());
    two(PLANE, 3); g.life = 60 * 86400; g.span = 600; g.way[0] = CITY; g.way[1] = CITY + 1; g.place = CITY; g.trip = 330; shot(g, i, next("love").c_str()); g.place = NOWHERE; g.trip = 580; shot(g, i, next("love").c_str());
    two(300, 0); g.l.wed = 0; g.l.dates = 1; g.going = g.sub = true; g.tools = 3; g.pick = Go::Date; shot(g, i, next("love").c_str());
    two(300, 1); g.guest = 30; g.who = 24; g.guest_x = 346; shot(g, i, next("love").c_str());
  }
  n = 900;
  for (const Input &i : {day, night}) {  // close to him
    auto close = [&](float x, bool in) { g = who(9, 14, x); g.t = 3.3f; g.inside = in; g.asleep = false; g.zoom = 1; g.tools = 0; };
    close(300, false); g.zoom = 0; shot(g, i, next("near").c_str()); close(300, false); g.zoom = .5f; shot(g, i, next("near").c_str()); close(300, false); shot(g, i, next("near").c_str());
    close(300, false); g.tools = 3; g.tool = Tool::Hand; g.heart = 1; shot(g, i, next("near").c_str());
    close(300, false); g.hunger = 80; shot(g, i, next("near").c_str()); close(700, false); g.love = 80; shot(g, i, next("near").c_str()); close(30, false); g.eat = 1; shot(g, i, next("near").c_str());
    for (float x : {STOVE, SOFA, FIRE, SHELF}) { close(x, true); g.doing = 5; shot(g, i, next("near").c_str()); }
    for (Hobby h : {Hobby::Paint, Hobby::Garden, Hobby::Guitar}) { close(h == Hobby::Garden ? GARDEN : 300, false); g.hobby = h; g.hobby_t = 8; shot(g, i, next("near").c_str()); }
    Input r = i; r.sky = Sky::Rain; r.mail = day.mail; close(300, false); shot(g, r, next("near").c_str());
    close(BED, true); g.asleep = true; g.t = 10; shot(g, i, next("near").c_str());
    close(300, false); Input w = i; w.claude = Claude::Waiting; shot(g, w, next("near").c_str());
  }
  n = 950;
  for (const Input &i : {day, night}) {  // what he shows and says
    auto he = [&](float x, float zoom) { g = who(9, 14, x); g.t = 3.3f; g.asleep = false; g.zoom = zoom; g.tools = 0; };
    static constexpr const char *TEXT[] = {"", "deal with it", "best human", "", "that tickles", "mine!", "hey!", "so close", "phew", "la la la", "again?", "watch me", "can't move"};
    for (int e = 1; e < int(Emote::Count); e++) { he(300, e % 3 > 0); emote(g, Emote(e), TEXT[e]); g.front = true; if (g.emote == Emote::Shades) g.emote_t = 2.5f; shot(g, i, next("emote").c_str()); }
    for (int day : {0, 36}) { he(300, 1); g.life = day * 86400; emote(g, Emote::Shades, "too easy"); g.front = true; for (float t : {3.1f, 2.6f}) { g.emote_t = t; shot(g, i, next("emote").c_str()); } }
    for (float x : {60.f, 660.f}) { he(x, 1); emote(g, Emote::Sweat, "sixteen letters!"); g.tools = 3; shot(g, i, next("emote").c_str()); }
    for (float z : {0.f, 1.f}) for (int k : {1, 9, 17}) { he(300, z); g.species = k / COATS; g.l.coat = k % COATS; g.stuffed = 20; g.front = true; shot(g, i, next("stuffed").c_str()); }
    he(300, 0); g.apples[0] = {360, 80, true, false, true}; g.moving = true; emote(g, Emote::Wow, "food!"); shot(g, i, next("stuffed").c_str());
  }
  { Input h = day; h.linked = true; h.out = {true, true, Sky::Clear, 23, 64, 14 * 60 + 5}; g = at(1, 360); shot(g, h, "hud-1");
    h.out = {true, true, Sky::Snow, -14, 100, 9 * 60}; h.battery = 9; shot(g, h, "hud-2");
    h.battery = 80; h.hour = 23; h.out = {true, true, Sky::Clear, 3, 81, 23 * 60}; shot(g, h, "hud-3");
    h.hour = 12; int n = 4; for (Sky k : {Sky::Clouds, Sky::Overcast, Sky::Rain, Sky::Storm, Sky::Fog}) { h.out = {true, true, k, 8, 90, 12 * 60}; h.sky = k; shot(g, h, ("hud-" + std::to_string(n++)).c_str()); } }

  { // the three menus, and what each thing looks like
    int k = 0;
    auto put = [&](Tool tool, int item, float t, const char *what, bool row) {
      g = at(1, 360); g.zoom = 1; g.t = 3.3f; g.tool = tool; g.item[int(tool)] = uint8_t(item); g.tools = row ? 3 : 0; g.sub = row;
      if (tool == Tool::Hand && !row) { g.pet_t = 1; g.petting = uint8_t(item); }
      if (tool == Tool::Ball && !row) { g.toy_t = t; g.toy = uint8_t(item); }
      if (tool == Tool::Apple && !row) g.apples[0] = {390, 90, true, false, true, 0, 0, uint8_t(item)};
      shot(g, day, (what + std::to_string(k++)).c_str());
    };
    for (int t = 0; t < 3; t++) put(Tool(t), 1, 0, "menu-", true);
    for (float left : {SWEEP * .66f, SWEEP * .33f}) {  // a tool's row sliding in over the tools
      g = at(1, 360); g.zoom = 1; g.t = 3.3f; g.tools = 3; g.sub = true; g.sweep = left; shot(g, day, ("slide-in" + std::to_string(k++)).c_str());
    }
    g = at(1, 360); g.zoom = 1; g.t = 3.3f; g.tools = 3; g.sub = g.back = true; shot(g, day, "menu-back");
    for (float z : {0.f, 1.f}) {  // the menu never hides what he says
      g = at(1, 360); g.zoom = z; g.t = 3.3f; g.tools = 3; emote(g, Emote::Sweat, "hello you"); g.front = true; shot(g, day, ("menu-says" + std::to_string(k++)).c_str());
      g.sub = true; shot(g, day, ("menu-says" + std::to_string(k++)).c_str());
    }
    for (int i = 0; i < ITEMS[0]; i++) put(Tool::Apple, i, 0, "item-", false);
    for (int i = 0; i < ITEMS[1]; i++) put(Tool::Hand, i, 0, "item-", false);
    for (int i = 1; i < ITEMS[2]; i++) put(Tool::Ball, i, 4, "item-", false);
  }
  // his tree in the garden: just hatched, then with years on it; by day and by night
  for (int much : {0, 1}) {
    g = at(1, 300); g.id = 77; tree::born(g);
    if (much) for (int i = 5; i < tree::id::Count && g.tree.n < tree::CAP; i++)
      if (tree::depth(i) == 2) g.tree.twig[g.tree.n++] = {uint8_t(i), 40, uint16_t(1 << 14 | 2)};
    shot(g, day, much ? "tree-grown" : "tree-born"); shot(g, night, much ? "tree-grown-night" : "tree-born-night");
  }
  // Sprint 22: long trips — every place day and night (TR8), plus transit & choice
  for (int pl = 0; pl < journey::PLACES; pl++) {
    const char *slug = journey::place_def(pl).id;
    g = at(1, 360); g.id = 77; g.life = 15 * 86400; g.l.stage = Grown; tree::born(g);
    Input jday = day; jday.hour = 9;
    journey::start(g, jday, pl, 5);
    g.fade = 0;
    g.journey.elapsed = 1 * 3600;  // transit window seat
    shot(g, jday, (std::string("trip-") + slug + "-transit").c_str());
    g.journey.elapsed = 24 * 3600 + 2 * 3600;  // day 1, 11:00 activity
    shot(g, jday, (std::string("trip-") + slug + "-day").c_str());
    g.journey.elapsed = 24 * 3600 + 11 * 3600;  // day 1, 20:00 evening/dusk
    shot(g, night, (std::string("trip-") + slug + "-eve").c_str());
    g.journey.elapsed = 24 * 3600 + 14 * 3600;  // day 1, 23:00 night hotel sleep
    shot(g, night, (std::string("trip-") + slug + "-night").c_str());
  }
  // Sprint 10: shells, stall, wardrobe, and wearing hats (SH4)
  {
    g = at(1, 360); g.shop.shells = 120; g.shop.owned = (1ull << 7) | (1ull << 9) | (1ull << 10);
    g.shop.worn[shop::Head] = 7; g.shop.worn[shop::Face] = 9; g.shop.worn[shop::Neck] = 10;
    g.shell_pop = 1.5f;
    shot(g, day, "shop-worn-day");
    shot(g, night, "shop-worn-night");
    g.scene = Scene::Shop; g.shop_idx = 0;
    shot(g, day, "shop-stall");
    g.scene = Scene::Wardrobe; g.shop_idx = 0;
    shot(g, day, "shop-wardrobe");
  }
  // Sprint 16: the village (café, square with classmates, dusk musician)
  {
    g = at(1, 360); g.id = 777; g.shop.shells = 42;
    street::enter(g); g.fade = 0;
    g.village_x = street::CAFE;
    shot(g, day, "village-cafe");
    g.village_x = street::SQUARE;
    shot(g, day, "village-square");
    Input dusk = day; dusk.hour = 19;
    shot(g, dusk, "village-dusk");
  }
  // Sprint 17: 3 games (Catch, Hop, Runner) and 3 rides (Skateboard, Bicycle, Scooter at dusk)
  {
    g = at(1, 360); g.l.stage = Teen; g.life = 8 * 86400;
    arcade::start(g, arcade::Catch); g.fade = 0; g.arcade.score = 7; shot(g, day, "arcade-catch");
    arcade::start(g, arcade::Hop); g.fade = 0; g.arcade.score = 12; shot(g, day, "arcade-hop");
    arcade::start(g, arcade::Runner); g.fade = 0; g.arcade.obj[0] = {140, 108, 90, 1, true}; g.arcade.score = 5; shot(g, day, "arcade-runner");
    ride::start(g, ride::Skateboard); g.fade = 0; g.ride.trick = .5f; g.ride.y = 84; shot(g, day, "ride-skate");
    ride::start(g, ride::Bicycle); g.fade = 0; g.ride.bell = .5f; shot(g, day, "ride-bike");
    Input dusk = day; dusk.hour = 20;
    ride::start(g, ride::Scooter); g.fade = 0; g.ride.headlight = true; shot(g, dusk, "ride-scooter");
  }
  {  // S6.11: Claude asks, and a short A listens
    Ask ask = {}; snprintf(ask.id, sizeof ask.id, "req_1"); snprintf(ask.tool, sizeof ask.tool, "Bash");
    snprintf(ask.hint, sizeof ask.hint, "rm -rf build && idf.py build, then flash the stick on the desk");
    Input in = day; in.ask = &ask;
    g = at(1, 360); g.screen = Screen::Ask; shot(g, in, "claude-ask");
    g.sent_t = 1; g.decision = 1; shot(g, in, "claude-allowed");
    g = at(1, 360); g.talking = true; shot(g, day, "claude-listening");
  }
  for (int sp : {0, 5, 6}) for (int how = 0; how < 4; how++) {  // S6.16: plain, chubby, slim, athletic
    g = at(1, 360); g.species = sp; g.life = 4 * 86400 * 13; g.weight = how == 1 ? 60 : how == 2 ? -60 : 0; g.fit = how == 3 ? 80 : 0;
    shot(g, day, next("build").c_str());
  }
  {  // S6.13: the screen for the character Claude sends
    Said said; said.beat = true; said.tokens = 51200; said.running = 1;
    snprintf(said.msg, sizeof said.msg, "running the tests for the new screen");
    said.lines = 2; snprintf(said.entries[0], sizeof said.entries[0], "10:42 Bash"); snprintf(said.entries[1], sizeof said.entries[1], "10:41 Read pack.cpp");
    Input in = day; in.claude = Claude::Working; in.said = &said;
    g = at(1, 360); g.screen = Screen::Buddy;
    PackFace face; in.face = &face;
    shot(g, in, "buddy-none");
    face.coming = 42; shot(g, in, "buddy-coming");
    face = PackFace(); face.words = "(^_^)/ hi"; face.body = draw::C(0x6B8E23); face.fg = draw::C(0xffffff); face.dim = draw::C(0x808080); face.bg = draw::C(0); shot(g, in, "buddy-words");
    static uint16_t px[96 * 110];
    for (int y = 0; y < 110; y++) for (int x = 0; x < 96; x++) px[y * 96 + x] = (x - 48) * (x - 48) + (y - 55) * (y - 55) < 1600 ? draw::C(0x6B8E23) : draw::C(0);
    face = PackFace(); face.px = px; face.w = 96; face.h = 110; face.fg = draw::C(0xffffff); face.dim = draw::C(0x808080); shot(g, in, "buddy-gif");
    g = at(1, 360); g.going = g.sub = true; g.tools = 3; g.pick = Go::Buddy; shot(g, in, "buddy-row");
  }
  {  // the winter feasts (docs/specs/festivals.md): the house and the room with all up, by day and by night
    static constexpr int DATE[4][2] = {{12, 5}, {12, 24}, {12, 31}, {1, 5}};
    static constexpr const char *WHO[4] = {"nicholas", "christmas", "newyear", "befana"};
    for (int f = 0; f < 4; f++) {
      Input d = day, k = night;
      for (Input *in : {&d, &k}) { in->dated = true; in->now.y = f == 3 ? 2027 : 2026; in->now.mo = DATE[f][0]; in->now.d = DATE[f][1]; }
      const std::string id = std::string("feast-") + WHO[f];
      for (int l : {1, 3}) {
        g = home(l, 250); g.inside = false; g.boxed = uint16_t(DATE[f][0] * 100 + DATE[f][1]);
        shot(g, d, (id + "-out" + std::to_string(l)).c_str());
        shot(g, k, (id + "-out" + std::to_string(l) + "-night").c_str());
        g = home(l, 180); shot(g, d, (id + "-room" + std::to_string(l) + "a").c_str());
        g = home(l, 300); shot(g, d, (id + "-room" + std::to_string(l) + "b").c_str());
      }
      if (f != 2) {  // the one who comes on the eve, and what is there the morning after
        Input e = d, m = d;
        e.hour = e.now.h = 18;
        m.hour = m.now.h = 8;
        m.now.d = f == 0 ? 6 : f == 1 ? 25 : 6;
        g = home(2, 150); shot(g, e, (id + "-guest-room").c_str());
        g.inside = false; shot(g, e, (id + "-guest-out").c_str());
        g = home(2, 160); g.gift_year = uint8_t(m.now.y % 100); g.gifts = 0xffff; shot(g, m, (id + "-trace-room").c_str());
        g.inside = false; shot(g, m, (id + "-trace-out").c_str());
      } else {
        Input e = k;
        e.hour = e.now.h = 20;
        g = home(2, 122); shot(g, e, (id + "-bang-room").c_str());
        g.inside = false; shot(g, e, (id + "-bang-out").c_str());
      }
      g = home(2, 300); g.inside = false; g.carry = 5; shot(g, d, (id + "-box").c_str());
    }
  }
  {  // Halloween and Easter, and the eggs on the island
    static constexpr const char *WHO[2] = {"halloween", "easter"};
    for (int f = 0; f < 2; f++) {
      Input d = day, k = night;
      for (Input *in : {&d, &k}) { in->dated = true; in->now.y = 2027; in->now.mo = f ? 3 : 10; in->now.d = f ? 27 : 30; }
      const std::string id = std::string("feast-") + WHO[f];
      for (int l : {1, 3}) {
        g = home(l, 250); g.inside = false; g.boxed = uint16_t(d.now.mo * 100 + d.now.d);
        shot(g, d, (id + "-out" + std::to_string(l)).c_str());
        shot(g, k, (id + "-out" + std::to_string(l) + "-night").c_str());
        g = home(l, 180); shot(g, d, (id + "-room" + std::to_string(l) + "a").c_str());
        g = home(l, 300); shot(g, d, (id + "-room" + std::to_string(l) + "b").c_str());
      }
      Input e = d, m = d;
      e.now.d = f ? 28 : 31;
      e.hour = e.now.h = f ? 9 : 18;
      m.now.mo = f ? 3 : 11; m.now.d = f ? 28 : 1;
      m.hour = m.now.h = f ? 13 : 8;
      g = home(2, 150); shot(g, e, (id + "-guest-room").c_str());
      g.inside = false; shot(g, e, (id + "-guest-out").c_str());
      g = home(2, 160); g.gift_year = uint8_t(m.now.y % 100); g.gifts = 0xffff; shot(g, m, (id + "-trace-room").c_str());
      g.inside = false; shot(g, m, (id + "-trace-out").c_str());
      if (f) for (int egg = 0; egg < EGGS; egg += 2) {
        g = home(2, int(egg_at(egg)) + 25); g.inside = false;
        shot(g, e, (id + "-hunt" + std::to_string(egg)).c_str());
      }
    }
  }
  {  // the other seasons, the town and the lighthouse, dressed
    static constexpr const char *WHO[4] = {"valentine", "spring", "harvest", "birthday"};
    static constexpr int DATE[4][3] = {{2, 13, 14}, {3, 30, 31}, {11, 27, 28}, {5, 2, 3}};  // month, eve, day
    for (int f = 0; f < 4; f++) {
      Input d = day, k = night;
      for (Input *in : {&d, &k}) { in->dated = true; in->now.y = 2027; in->now.mo = DATE[f][0]; in->now.d = DATE[f][1]; if (f == 3) { in->owner_mo = 5; in->owner_day = 3; } }
      const std::string id = std::string("feast-") + WHO[f];
      for (int l : {1, 3}) {
        g = home(l, 250); g.inside = false; g.boxed = uint16_t(d.now.mo * 100 + d.now.d);
        shot(g, d, (id + "-out" + std::to_string(l)).c_str());
        shot(g, k, (id + "-out" + std::to_string(l) + "-night").c_str());
        g = home(l, 180); shot(g, d, (id + "-room" + std::to_string(l) + "a").c_str());
        g = home(l, 300); shot(g, d, (id + "-room" + std::to_string(l) + "b").c_str());
      }
      if (f == 1) continue;
      Input e = d, m = d;
      e.hour = e.now.h = 18; m.hour = m.now.h = 8; m.now.d = DATE[f][2];
      g = home(2, 150); shot(g, e, (id + "-guest-room").c_str());
      g.inside = false; shot(g, e, (id + "-guest-out").c_str());
      g = home(2, 160); g.gift_year = 27; g.gifts = 0xffff; shot(g, m, (id + "-trace-room").c_str());
      g.inside = false; shot(g, m, (id + "-trace-out").c_str());
    }
    static constexpr int ALL[10][2] = {{12, 5}, {12, 24}, {12, 31}, {1, 5}, {10, 30}, {3, 27}, {2, 13}, {3, 30}, {11, 27}, {5, 2}};
    for (int f = 0; f < 10; f++) {
      Input d = day;
      d.dated = true; d.now.y = f == 3 || f > 4 ? 2027 : 2026; d.now.mo = ALL[f][0]; d.now.d = ALL[f][1]; d.owner_mo = 5; d.owner_day = 3;
      char nm[32];
      g = at(1, 60); g.finds = 0xFFF; std::snprintf(nm, sizeof nm, "feast-light-%d", f); shot(g, d, nm);
      for (float x : {street::CAFE + 60, street::SQUARE}) {
        g = at(1, 200); g.scene = Scene::Village; g.village_x = x;
        std::snprintf(nm, sizeof nm, "feast-town-%d-%s", f, x < 300 ? "a" : "b"); shot(g, d, nm);
      }
    }
    Input d = day;
    d.dated = true; d.now.y = 2027; d.now.mo = 7; d.now.d = 15;
    g = at(1, 330); shot(g, d, "feast-beach");
  }
  {  // the outings: the menu, then every place, at rest and in the middle of A
    g = home(2, 180); g.scene = Scene::Activity; g.activity = {}; g.activity.menu = true; g.activity.sel = 1;
    shot(g, day, "outing-menu-new");
    g.activity.sel = 9; shot(g, day, "outing-menu-locked");
    g.outings = 200; g.activity.sel = 20; shot(g, day, "outing-menu-all");
    for (int i = 0; i < activity::PLACES; i++) {
      char nm[32];
      g.activity = {}; g.activity.kind = activity::PLACE[i]; g.t = 2.3f + i * .37f;
      std::snprintf(nm, sizeof nm, "place-%02d-a", i); shot(g, day, nm);
      g.activity.action_t = .22f; std::snprintf(nm, sizeof nm, "place-%02d-b", i); shot(g, day, nm);
    }
  }
  {  // playing together: a friend, a partner
    const auto run = [&](Game &q, float s) { for (int i = 0; i < int(s * 20); i++) update(q, day, .05f); };
    Game f = at(1, 300); visit(f, false, 9); run(f, 3);
    Game q = f; q.play = Play::Pass; q.play_t = 5.5f; q.play_gap = q.guest_x - q.x; shot(q, day, "together-ball"); q.play_t = 4.3f; shot(q, day, "together-ball-back");
    q = f; q.toy = 2; q.toy_t = 5; shot(q, day, "together-balloon"); q.toy = 3; shot(q, day, "together-drum");
    q = f; q.dance = 2.5f; q.front = true; shot(q, day, "together-dance"); q.t += .17f; shot(q, day, "together-dance-2");
    q = f; q.hobby = Hobby::Guitar; q.song = &duet_tune(); q.hobby_t = song_length(*q.song) - 2.4f; shot(q, day, "together-duet");
    q = f; q.play = Play::Chase; q.play_t = 4; q.play_from = q.x; q.play_gap = q.guest_x - q.x; run(q, 1.2f); shot(q, day, "together-chase");
    Game m = at(2, 300); m.l.wed = true; m.l.sweet = 9; run(m, 2); q = m; q.dance = 2.5f; q.front = true; shot(q, day, "together-family-dance");
    q = m; q.play = Play::Pass; q.play_t = 5.5f; q.play_gap = q.mate_x - q.x; shot(q, day, "together-family-ball");
  }
}
