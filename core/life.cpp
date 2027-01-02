#include "inner.h"
#include "feast.h"
#include <algorithm>
#include <cmath>
using namespace inner;
static constexpr float DAY = 86400;
static constexpr int SUMS = 3;

// 1 human day = 3 pet months (4 human days = 1 pet year):
// Baby <1y (4d), Toddler 1..5y (4..20d), Pupil 5..12y (20..48d), Teen 12..18y (48..72d), Grown 18..60y (72..240d), Elder 60y+ (240d+)
float pet_months(const Game &g) { return float(g.life / DAY * 3.0); }
float pet_years(const Game &g) { return float(g.life / (4.0 * DAY)); }
int stage(const Game &g) {
  const double yrs = g.life / (4.0 * DAY);
  return (yrs >= 1.0) + (yrs >= 5.0) + (yrs >= 12.0) + (yrs >= 18.0) + (yrs >= 60.0);
}
Kin kin(const Game &g) { return Kin(g.species * COATS + g.l.coat); }
static int day_of(const Game &g) { return int(g.life / 86400) + 1; }
uint16_t today(const Game &g, const Input &in) {
  if (!in.dated) return uint16_t(day_of(g));
  return uint16_t(std::max(0, in.now.y - 2000) * 372 + in.now.mo * 31 + in.now.d);
}

static bool knows(const Game &g, Go what) {  // grown into it, whatever the day
  const int s = stage(g);
  switch (what) {
    case Go::Door: case Go::Boat: case Go::Dance: case Go::Fish: case Go::Party: case Go::Shop: case Go::Village: case Go::Play: case Go::Visit: case Go::Activity: return true;
    case Go::Ride: return s >= Pupil;
    case Go::Wardrobe: return g.shop.owned != 0;
    case Go::School: return s == Pupil || s == Teen;
    case Go::Date: return g.l.sweet != NOBODY && !g.l.wed && g.l.dates < DATES;
    case Go::Garden: case Go::Kite: return s >= Toddler;
    case Go::Paint: case Go::Guitar: return s >= Pupil;
    case Go::Stars: case Go::Trip: case Go::Holiday: return s >= Teen;
    case Go::Fly: return s >= Grown;
    case Go::Space: return g.l.ship;
    default: return false;
  }
}
bool can(const Game &g, const Input &in, Go what) {
  if (what == Go::Album) return in.photos > 0;
  if (what == Go::Buddy) return in.claude != Claude::Off;
  if (!knows(g, what)) return false;
  switch (what) {
    case Go::School: return g.l.lesson != today(g, in);
    case Go::Date: return g.l.date_day != today(g, in) && g.guest <= 0;
    case Go::Stars: return dark(in);
    case Go::Holiday: return journey::can_start(g, in);
    case Go::Wardrobe: return g.inside && g.shop.owned != 0;
    case Go::Village: return !pet_night(in.hour) && in.sky != Sky::Storm;
    case Go::Ride: return in.sky != Sky::Storm;
    case Go::Visit: case Go::Activity: return !pet_night(in.hour) && in.sky != Sky::Storm;
    default: return true;
  }
}
// The groups, in menu order. Each thing is in one; Home, Play, Friends, Travel and Town are never empty.
static constexpr Go GROUPED[int(Group::Count)][9] = {
    {Go::Door, Go::Garden, Go::Wardrobe, Go::Album},
    {Go::Play, Go::Dance, Go::Guitar, Go::Kite, Go::Paint, Go::Ride, Go::Fish, Go::Stars},
    {Go::Party, Go::Date, Go::Visit, Go::Village, Go::Buddy},
    {Go::Boat, Go::Fly, Go::Trip, Go::Space, Go::Holiday},
    {Go::School, Go::Shop, Go::Activity},
};
Group group_of(Go what) {
  for (int k = 0; k < int(Group::Count); k++) for (Go w : GROUPED[k]) if (w == what) return Group(k);
  return Group::Home;
}
uint32_t grown_into(const Game &g) {
  uint32_t has = 0;
  for (int i = 1; i < int(Go::Count); i++) if (knows(g, Go(i))) has |= 1u << i;
  return has;
}
int row(const Game &g, const Input &in, Group group, Go *out) {
  int n = 0;
  for (Go w : GROUPED[int(group)]) if (w != Go::None && can(g, in, w)) out[n++] = w;
  return n;
}
int row(const Game &g, const Input &in, Go *out) {
  int n = 0;
  for (int i = 1; i < int(Go::Count); i++) if (can(g, in, Go(i))) out[n++] = Go(i);
  return n;
}

// School: three sums with apples.
int answer(const Game &g) { return g.minus ? g.some - g.more : g.some + g.more; }
static void ask(Game &g) {
  const bool teen = stage(g) >= Teen;
  g.minus = teen && rnd(g) < .5f;
  const int most = teen ? 9 : 6;
  if (g.minus) {
    g.some = 3 + int(rnd(g) * 6.99f);
    g.more = 1 + int(rnd(g) * (g.some - 1.01f));
  } else {
    g.some = 1 + int(rnd(g) * (most - 1.01f));
    g.more = 1 + int(rnd(g) * (most - g.some - .01f));
  }
  const int is = answer(g), off = 1 + int(rnd(g) * 1.99f);
  const int wrong = is - off >= 1 && rnd(g) < .5f ? is - off : is + off;
  const bool up = rnd(g) < .5f;
  g.top = up ? is : wrong;
  g.bottom = up ? wrong : is;
  g.scene_t = 0;
}
static void school(Game &g, const Input &in, float dt, bool b, bool c) {
  if (g.told > 0) {
    if ((g.told = std::max(0.f, g.told - dt)) > 0) return;
    if (++g.sum < SUMS) return ask(g);
    g.l.stars = uint8_t(std::min(250, g.l.stars + g.right));
    g.l.lesson = today(g, in);
    if (g.right) tree::feed(g, tree::Feed::School);
    add(g.fun, -15);
    g.touched = true;
    end_scene(g);
    if (friends(g) == 0 || rnd(g) < .5f) meet(g);
    g.heart = 1.5f;
    return say(g, Sound::Proud);
  }
  g.scene_t += dt;
  const bool own = g.scene_t >= 8;  // you say nothing, so he does
  if (!b && !c && !own) return;
  g.good = own ? rnd(g) < .7f : (b ? g.top : g.bottom) == answer(g);
  g.right += g.good;
  if (g.good) shop::earn(g, in, shop::School);
  g.told = 2;
  say(g, g.good ? Sound::Gift : Sound::Chat);
}

static void space(Game &g, float dt, bool b, bool c) {
  const float was = g.scene_t;
  g.scene_t += dt;
  if (was < 3 && (b || c)) return end_scene(g);
  if (was < 3 && g.scene_t >= 3) say(g, Sound::Launch);
  if (g.scene_t >= 9) leave(g);
}

// Flying: up, through the stars, and down again. Nothing can go wrong.
float star_time(int i) { return 3.5f + i * 1.3f; }
float star_height(int i) { return .5f + .32f * std::sin(i * 1.9f) + .1f * std::sin(i * 4.3f); }
static void fly(Game &g, const Input &in, float dt, bool b) {
  g.scene_t += dt;
  if (b) g.scene_t = std::max(g.scene_t, FLIGHT);
  if (g.scene_t >= FLIGHT) {
    g.height = std::max(0.f, g.height - dt / LANDING);
    g.climb = -.3f;
    if (g.scene_t < FLIGHT + LANDING + .5f) return;
    uint8_t &n = g.l.hobby[int(Hobby::Fly)];
    n += n < 250;
    tree::feed(g, tree::Feed::Fly);
    shop::earn(g, in, shop::Hobby);
    add(g.fun, -25);
    g.touched = true;
    end_scene(g);
    g.heart = 1.5f;
    return say(g, Sound::Proud);
  }
  const float want = g.scene_t < 2 ? .25f : std::fabs(in.tilt) > .08f ? std::clamp(-in.tilt * 1.2f, -.6f, .6f) : 0;  // level: it flies itself
  g.climb += (want - g.climb) * std::min(1.f, 4 * dt);
  g.height = std::clamp(g.height + g.climb * dt, g.scene_t < 2 ? 0.f : .08f, 1.f);
  for (int i = 0; i < FLY_STARS; i++)
    if (!(g.got >> i & 1) && std::fabs(star_time(i) - g.scene_t) < .15f && std::fabs(star_height(i) - g.height) < .14f) {
      g.got |= 1u << i;
      g.right++;
      say(g, Sound::Egg);
    }
}

// Trips by plane
bool flies(const Game &g) { return g.way[0] > NOWHERE; }
bool in_town(const Game &g) { return g.trip > 0 && !g.early && g.place > NOWHERE && g.trip < g.span * .7f && g.trip > g.span * .3f; }

// Friends
bool dark(const Input &in) { return in.hour * 60 < in.rise - 30 || in.hour * 60 > in.set + 30 || in.hour >= 19; }
int friends(const Game &g) {
  int n = 0;
  for (Kin k : g.l.friends) n += k != NOBODY;
  return n;
}
int closeness(const Game &g, Kin k) {
  for (int i = 0; i < FRIENDS; i++) if (g.l.friends[i] == k && k != NOBODY) return g.l.close[i];
  return 0;
}
Kin meet(Game &g) {
  for (int i = 0; i < FRIENDS; i++) {
    if (g.l.friends[i] != NOBODY) continue;
    Kin k = Kin(rnd(g) * (SPECIES - .01f)) * COATS + (rnd(g) < 1 / 12.f ? GOLDEN : int(rnd(g) * 2.99f));
    auto taken = [&] {
      if (k / COATS == g.species || (g.l.sweet != NOBODY && k / COATS == g.l.sweet / COATS)) return true;
      for (Kin f : g.l.friends) if (f != NOBODY && f / COATS == k / COATS) return true;
      return false;
    };
    while (taken()) k = Kin((k + COATS) % (SPECIES * COATS));
    g.l.friends[i] = k;
    g.l.close[i] = 0;
    g.touched = true;
    return k;
  }
  return NOBODY;
}
static bool busy(const Game &g) {
  return g.nap || g.asleep || g.door > 0 || g.casts > 0 || g.dance > 0 || g.sulk > 0 || g.guest > 0 || g.party > 0 || g.hobby_t > 0;
}
void visit(Game &g, bool night, Kin who) {
  if (night || busy(g)) return;
  if (who == NOBODY) g.invited = false;
  g.who = who;
  g.by_ship = false;
  g.guest = 60;
  g.guest_in = g.inside;
  g.led_in = false;
  g.guest_x = beside(g, g.x);
  g.goal = g.x;
  g.doing = 0;
  g.greet = 2;
  g.shared = g.began = false;
  say(g, Sound::Hello);
}
void company(Game &g, const Input &in, float dt) {
  const bool night = pet_night(in.hour);
  if (g.guest > 0) {
    if (g.who == NOBODY) return;
    if (closeness(g, g.who) >= 3 && g.guest > 30 && g.guest - dt <= 30) {  // he brought something
      drop(g, g.guest_x - 14, 80);
      drop(g, g.guest_x + 14, 90);
      add(g.love, -20);
      g.heart = 1.5f;
      say(g, Sound::Gift);
    }
    if (g.guest < 48 && g.guest > 33 && g.guest_in == g.inside && !on_date(g) && g.play == Play::None && g.dance <= 0 && g.toy_t <= 0 && g.hobby_t <= 0 && g.casts <= 0 && g.lost <= 0) {  // catch me
      const float mid = (g.inside ? ROOM : WORLD) / 2.f, way = std::sin(g.guest * .9f);
      g.guest_x = std::clamp(g.guest_x + (way > 0 ? 62 : -62) * dt, mid - (mid - 60), mid + (mid - 60));
    }
    return;
  }
  if (night || in.sky == Sky::Storm) return;
  if ((g.visitor -= dt) > 0) return;
  g.visitor = 0;
  if (g.errand != Go::None || want(g) != Want::None || g.ball.on || busy(g)) return;  // before he meets anyone
  const bool space = g.l.pasts && !g.inside && rnd(g) < .25f;
  const int n = friends(g);
  Kin who;
  if (g.l.sweet != NOBODY && !g.l.wed && rnd(g) < .5f) who = g.l.sweet;
  else if (space) who = g.l.past[int(rnd(g) * (g.l.pasts - .01f))];
  else if (n == FRIENDS || (n && rnd(g) < .7f)) {
    int k = int(rnd(g) * (n - .01f));
    int i = 0;
    while (g.l.friends[i] == NOBODY || k-- > 0) i++;
    who = g.l.friends[i];
  } else who = meet(g);
  visit(g, night, who);
  g.by_ship = space && g.who != g.l.sweet;
  g.visitor = (3600 + rnd(g) * 7200) * pace(g, Gene::Life, 1);
}

// Parties
void feast(Game &g) {
  g.party = FEAST;
  g.feast = true;  // what he was on his way to do waits
  g.wedding = false;
  g.doing = g.dance = g.hobby_t = 0;
  note(g, Moment::Party);
  g.touched = true;
  say(g, Sound::Dance);
}
void feast_over(Game &g) {
  g.party = 0;
  g.feast = false;
  add(g.fun, -30);
  add(g.love, -20);
  g.heart = 1.5f;
  g.touched = true;
}

int party_guests(const Game &g, Kin out[GUESTS]) {
  int n = 0; bool taken[FRIENDS] = {};
  for (int i = 0; i < FRIENDS; i++)  // one who is visiting is there already
    if (g.guest > 0 && g.who != NOBODY && g.l.friends[i] == g.who && !n) { taken[i] = true; out[n++] = g.who; }
  while (n < GUESTS) {
    int best = -1;
    for (int i = 0; i < FRIENDS; i++)
      if (!taken[i] && g.l.friends[i] != NOBODY && (best < 0 || g.l.close[i] > g.l.close[best])) best = i;
    if (best < 0) break;
    taken[best] = true; out[n++] = g.l.friends[best];
  }
  return n;
}
static bool company(const Game &g) {
  Kin who[GUESTS];
  return g.feast && g.party > 0 && (mated(g) || party_guests(g, who) > 0);
}
Turn party_turn(const Game &g) {
  if (!company(g)) return Turn::Dance;
  return g.party > 13 ? Turn::Dance : g.party > 7 ? Turn::Song : Turn::Ball;
}
int party_step(const Game &g) { return company(g) && party_turn(g) == Turn::Dance ? int(std::lround(8 * std::sin(g.t * 3))) : 0; }

static void big_day(Game &g, Moment m) {  // a party with a reason: that is what is told
  feast(g);
  g.moments &= uint16_t(~(1 << int(Moment::Party)));
  note(g, m);
}

// Love
bool mated(const Game &g) { return g.l.wed && g.l.sweet != NOBODY; }
bool on_date(const Game &g) { return g.guest > 0 && g.who != NOBODY && g.who == g.l.sweet && !g.by_ship; }
int kid_age(const Game &g, int i) { return day_of(g) - g.l.kid_day[i] - 1; }
int young(const Game &g) {
  int n = 0;
  for (int i = 0; i < g.l.kids; i++) n += kid_age(g, i) >= 0;
  return n;
}
void share(Game &g) {
  add(g.fun, -15);
  add(g.love, -10);
  add(g.lonely, -15);
  if (g.shared || g.guest <= 0 || g.who == NOBODY) return;
  g.shared = true;
  for (int i = 0; i < FRIENDS; i++) if (g.l.friends[i] == g.who) g.l.close[i] += g.l.close[i] < 250;
}
void goodbye(Game &g) {  // he left, and will be thought of
  if (g.guest <= 0) return;
  g.guest = 0;
  g.touched = true;
  tree::feed(g, g.who == NOBODY ? tree::Feed::Robot : g.who == g.l.sweet ? tree::Feed::Sweet : tree::Feed::Friend);
  for (int i = 0; i < FRIENDS; i++) if (g.who != NOBODY && g.l.friends[i] == g.who) g.l.close[i] += g.l.close[i] < 250;
  if (g.l.sweet == NOBODY) {
    if (stage(g) >= Grown && !g.by_ship && closeness(g, g.who) >= FOND) g.l.sweet = g.who;
  } else if (g.who == g.l.sweet && !g.by_ship && !g.l.wed && g.l.date_day != g.today) {
    g.l.date_day = g.today;
    g.l.dates++;
  }
}
static void marry(Game &g) {
  g.l.wed = uint16_t(day_of(g));
  for (int i = 0; i < FRIENDS; i++) if (g.l.friends[i] == g.l.sweet) { g.l.friends[i] = NOBODY; g.l.close[i] = 0; }  // he lives here now
  g.guest = 0;
  gather(g);
  big_day(g, Moment::Wed);
  tree::feed(g, tree::Feed::Family);
  g.wedding = true;
}
void family(Game &g, bool quiet) {
  if (g.l.dates >= DATES && g.l.sweet != NOBODY && !g.l.wed && !quiet && g.party == 0) marry(g);
  if (!mated(g)) return;
  const int now = day_of(g);
  g.l.wed = uint16_t(std::min<int>(g.l.wed, now));
  while (g.l.kids < KIDS) {
    const int n = g.l.kids, due = (n ? g.l.kid_day[n - 1] + 1 : g.l.wed) + EGG_DAYS;
    if (now < due) break;
    const Kin a = kin(g), b = g.l.sweet;
    g.l.kid[n] = rnd(g) < .5f ? Kin(a / COATS * COATS + b % COATS) : Kin(b / COATS * COATS + a % COATS);  // the shape of one, the coat of the other
    g.l.kid_day[n] = uint16_t(due);
    g.l.kids++;
    g.touched = true;
    if (!quiet) { g.heart = 1.5f; say(g, Sound::Gift); }
  }
  for (int i = 0; i < g.l.kids; i++) g.l.kid_day[i] = uint16_t(std::min<int>(g.l.kid_day[i], now));
  if (young(g) > g.young && !quiet) {
    g.greet = 2;
    say(g, Sound::Egg);
    note(g, Moment::Baby);
    g.young = uint8_t(young(g));
  }
}
void gather(Game &g) {
  g.mate_x = beside(g, g.x) > g.x ? g.x - 26 : g.x + 26;
  for (int i = 0; i < KIDS; i++) g.kid_x[i] = g.mate_x;
}
void follow(Game &g, float dt) {
  if (!mated(g)) return;
  const float lo = g.inside ? DOOR - 16 : 16, hi = g.inside ? ROOM - 16 : WORLD - 16;
  auto step = [&](float &x, int &dir, bool &moving, float to, float slack) {
    to = std::clamp(to, lo, hi);
    const float d = to - x, far = std::fabs(d);
    if (far > W) { x = to; return; }  // he was out of sight
    moving = far > (moving ? 2 : slack);
    if (!moving) { dir = g.x > x ? 1 : -1; return; }
    dir = d > 0 ? 1 : -1;
    x += dir * std::min(far, (24 + far) * dt);
  };
  const bool still = g.hobby_t > 0 || g.casts > 0;
  int side = still || (g.guest > 0 && g.guest_x > g.x) ? -1 : g.guest > 0 ? 1 : g.mate_x > g.x ? 1 : -1;
  if (g.x + side * 28 < lo || g.x + side * 28 > hi) side = -side;
  step(g.mate_x, g.mate_dir, g.mate_moving, g.x + side * (28 + 5 * std::sin(g.t * .13f)), 7);
  for (int i = 0; i < g.l.kids; i++) {
    const float to = g.moving ? g.x - g.dir * (38 + i * 15) : g.x + side * 30 + 44 * std::sin(g.t * (.21f + i * .06f) + i * 2.1f);
    step(g.kid_x[i], g.kid_dir[i], g.kid_moving[i], to, 14);
  }
}

// Hobbies
bool outdoors(const Game &g, Go what) {
  switch (what) {
    case Go::Door: return g.inside;
    case Go::None: case Go::Dance: case Go::Paint: case Go::Guitar: return false;
    case Go::Party: return !g.inside;
    default: return true;
  }
}
int knack(const Game &g, Hobby h) { return skill(g.l.hobby[int(h)] * 2); }
int tunes_known(const Game &g) { return std::min(FREE_TUNES, 1 + g.l.hobby[int(Hobby::Guitar)] / 3); }
void play(Game &g, Hobby h, const Song *own) {
  g.errand = Go::None;
  g.hobby = h;
  g.hobby_t = HOBBY_TIME;
  g.doing = 0;
  g.goal = g.x;
  g.dir = 1;
  if (h != Hobby::Guitar) {
    door_for_friend(g);
    if (h != Hobby::Garden && together(g)) share(g);
    return;
  }
  g.song = own && own->count ? own : &free_tune(g.l.hobby[int(h)] % tunes_known(g));
  if (together(g)) {  // your own tune stays as it is, without the friend's voice
    if (!(own && own->count)) g.song = &duet_tune();
    share(g);
  }
  g.hobby_t = song_length(*g.song) + .5f;
  g.strum = true;
}
void playing(Game &g, float dt) {
  if (g.hobby == Hobby::Paint || g.hobby == Hobby::Kite || g.hobby == Hobby::Stars) stand_by(g, dt);
  g.dir = 1;
  g.goal = g.x;
  if ((g.hobby_t -= dt) > 0) return;
  g.hobby_t = 0;
  uint8_t &n = g.l.hobby[int(g.hobby)];
  n += n < 250;
  static constexpr tree::Feed BY[] = {tree::Feed::Paint, tree::Feed::Garden, tree::Feed::Kite, tree::Feed::Guitar, tree::Feed::Stars, tree::Feed::Fly};
  tree::feed(g, BY[int(g.hobby)]);
  if (g.hobby == Hobby::Paint) g.l.paints = uint8_t(std::min(4, g.l.paints + 1));
  add(g.fun, -20);
  g.heart = 1.2f;
  g.touched = true;
  say(g, g.hobby == Hobby::Guitar ? Sound::Sing : Sound::Proud);
}
bool pastime(Game &g, const Input &in) {
  static constexpr Go ALL[] = {Go::Paint, Go::Garden, Go::Kite, Go::Guitar, Go::Stars};
  Go may[5];
  int n = 0;
  for (Go w : ALL) if (can(g, in, w) && !(in.sky == Sky::Storm && outdoors(g, w))) may[n++] = w;
  if (!n || rnd(g) > .12f) return false;
  auto weight = [&](Go w) {  // what you praised comes up more often
    static constexpr Hobby BY[] = {Hobby::Paint, Hobby::Garden, Hobby::Kite, Hobby::Guitar, Hobby::Stars};
    for (int i = 0; i < 5; i++) if (ALL[i] == w) return 1 + g.fond[int(BY[i])] / 50.f;
    return 1.f;
  };
  float all = 0;
  for (int i = 0; i < n; i++) all += weight(may[i]);
  float r = rnd(g) * (all - .01f);
  int k = 0;
  while (k < n - 1 && (r -= weight(may[k])) >= 0) k++;
  const Go w = may[k];
  if (w == Go::Guitar) play(g, Hobby::Guitar, in.own);
  else g.errand = w;
  return true;
}
void run_errand(Game &g, float dt) {
  switch (g.errand) {
    case Go::School: if (reach(g, false, SCHOOL, 45, dt)) begin_scene(g, Scene::School); break;
    case Go::Space: if (reach(g, false, SHIP, 45, dt)) { g.errand = Go::None; g.boards = 60; } break;
    case Go::Paint: if (reach(g, true, EASEL, 45, dt)) play(g, Hobby::Paint); break;
    case Go::Garden: if (reach(g, false, GARDEN, 45, dt)) play(g, Hobby::Garden); break;
    case Go::Kite: if (reach(g, false, MEADOW, 45, dt)) play(g, Hobby::Kite); break;
    case Go::Stars: if (reach(g, false, SCOPE, 45, dt)) play(g, Hobby::Stars); break;
    case Go::Fly: if (reach(g, false, PLANE, 45, dt)) begin_scene(g, Scene::Fly); break;
    case Go::Shop: if (reach(g, false, STALL, 45, dt)) begin_scene(g, Scene::Shop); break;
    case Go::Wardrobe: if (reach(g, true, BED - 36, 45, dt)) begin_scene(g, Scene::Wardrobe); break;
    case Go::Village: if (reach(g, false, VILLAGE_GATE, 45, dt)) street::enter(g); break;
    case Go::Play: arcade::start(g, arcade::Catch); break;
    case Go::Ride: ride::start(g, ride::Skateboard); break;
    case Go::Visit: begin_scene(g, Scene::FriendHouse); break;
    case Go::Activity: stir_rng(g, g.id ^ uint32_t(g.life)); activity::menu(g); break;
    default: g.errand = Go::None;
  }
}

void begin_scene(Game &g, Scene s) {
  g.errand = Go::None;
  g.height = g.climb = 0;
  g.got = 0;
  goodbye(g);
  g.tools = g.boards = g.hobby_t = 0;
  g.scene = s;
  g.scene_t = g.told = 0;
  g.sum = g.right = 0;
  g.shop_idx = 0;
  if (s == Scene::School) ask(g);
}
void end_scene(Game &g) {
  g.boards = 0;
  if (g.scene == Scene::None) return;
  const bool in_house = g.scene == Scene::Wardrobe;
  const float pos = g.scene == Scene::School ? SCHOOL : (g.scene == Scene::Fly || g.scene == Scene::Place) ? PLANE : g.scene == Scene::Shop ? STALL : g.scene == Scene::Wardrobe ? BED - 36 : g.scene == Scene::Village ? VILLAGE_GATE : SHIP;
  put(g, in_house, pos);
  g.scene = Scene::None;
  g.fade = DOOR_TIME / 2;
}

static void stall_scene(Game &g, const Input &in, bool a, bool b, bool c) {
  int items[shop::SHELF];
  const int n = shop::shelf(g, in, items);
  if (c || n == 0) return end_scene(g);
  if (g.shop_idx >= n) g.shop_idx = 0;
  if (b) { g.shop_idx = uint8_t((g.shop_idx + 1) % n); say(g, Sound::Chat); }
  else if (a) {
    if (shop::buy(g, items[g.shop_idx])) { g.heart = 1.5f; say(g, Sound::Gift); }
    else { g.refuse = .8f; say(g, Sound::No); }
  }
}

static void wardrobe_scene(Game &g, bool a, bool b, bool c) {
  int owned[shop::ITEMS], n = 0;
  for (int i = 0; i < shop::ITEMS; i++) if (shop::owns(g, i)) owned[n++] = i;
  if (c || n == 0) return end_scene(g);
  if (g.shop_idx >= n) g.shop_idx = 0;
  if (b) { g.shop_idx = uint8_t((g.shop_idx + 1) % n); say(g, Sound::Chat); }
  else if (a) {
    if (shop::wear_toggle(g, owned[g.shop_idx])) { g.smile = 1.2f; say(g, Sound::Happy); }
  }
}

static void friend_house(Game &g, float dt, bool a, bool c) {
  g.scene_t += dt;
  if (a) { g.heart = 1.5f; add(g.love, -15); say(g, Sound::Hello); }
  if (c || g.scene_t >= 20.f) {
    add(g.love, -20);
    add(g.fun, -15);
    tree::feed(g, tree::Feed::Friend);
    g.touched = true;
    end_scene(g);
  }
}

bool scene_update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  if (g.scene == Scene::None && g.boards == 0) return false;
  for (float *v : {&g.heart, &g.smile, &g.talk, &g.fade, &g.greet, &g.cheer, &g.refuse, &g.shell_pop, &g.undo_t, &g.buzz_t, &g.eat, &g.emote_t}) *v = std::max(0.f, *v - dt);
  if (pet_night(in.hour)) { end_scene(g); return false; }  // bedtime
  if (g.boards > 0) {  // in the ship: it goes when you say so
    g.front = true;
    g.moving = false;
    g.boards = std::max(0.f, g.boards - dt);
    if (a) begin_scene(g, Scene::Space);
    else if (b || c) g.boards = 0;
    return true;
  }
  if (g.scene == Scene::School) school(g, in, dt, b, c);
  else if (g.scene == Scene::Fly) fly(g, in, dt, b);
  else if (g.scene == Scene::Shop) stall_scene(g, in, a, b, c);
  else if (g.scene == Scene::Wardrobe) wardrobe_scene(g, a, b, c);
  else if (g.scene == Scene::Village) street::update(g, in, dt, a, b, c);
  else if (g.scene == Scene::Arcade) arcade::update(g, in, dt, a, b, c);
  else if (g.scene == Scene::Ride) ride::update(g, in, dt, a, b, c);
  else if (g.scene == Scene::FriendHouse) friend_house(g, dt, a, c);
  else if (g.scene == Scene::Place) place::update(g, in, dt, a, b, c);
  else if (g.scene == Scene::Cave) cave::update(g, in, dt, a, b, c);
  else if (g.scene == Scene::Activity) activity::update(g, in, dt, a, b, c);
  else space(g, dt, b, c);
  return true;
}

Festival festival(const Game &g, const Input &in) {
  if (in.dated && in.owner_mo && in.now.mo == in.owner_mo && in.now.d == in.owner_day) return Festival::OwnerBirthday;
  if (g.life >= 4.0 * DAY && int(g.life / DAY) % 4 == 0) return Festival::PetBirthday;  // every 4 human days = 1 pet year
  if (!in.dated) return Festival::None;
  const int m = in.now.mo, d = in.now.d;
  const Feast feast = feasting(in.now, true).which;  // one calendar (core/feast.cpp)
  if (feast == Feast::Easter) return Festival::Easter;
  if (feast == Feast::Halloween) return Festival::Halloween;
  if (m == 12 && d >= 20 && d <= 26) return Festival::Christmas;
  if ((m == 12 && d == 31) || (m == 1 && d <= 2)) return Festival::NewYear;
  if (m == 2 && d == 14) return Festival::Valentine;
  if (m == 3 && d >= 20 && d <= 31) return Festival::SpringBreak;
  if (m == 11 && d >= 20 && d <= 28) return Festival::Harvest;
  if ((m == 7 || m == 8) && in.sky == Sky::Clear) return Festival::BeachDay;
  return Festival::None;
}

bool is_shiny(uint32_t id) { return id != 0 && (id & 63u) == 7u; }

const char *evo_name(Evo e) {
  static constexpr const char *NAMES[] = {"", "Professor", "Captain", "Rockstar", "Astral", "Chef"};
  return NAMES[int(e) < 6 ? int(e) : 0];
}

Evo evolution_form(const Game &g) {
  if (stage(g) < Grown) return Evo::None;
  auto bits = [](uint8_t m) { int n = 0; for (; m; m &= m - 1) n++; return n; };
  const int score[5] = {
      int(g.l.caps) * 20 + int(g.trait[2]) + int(g.l.stars) * 4,                         // Professor
      int(g.trips) * 5 + bits(g.l.cities) * 18 + int(g.trait[0]),                        // Captain
      int(g.l.hobby[int(Hobby::Guitar)]) * 6 + int(g.fond[int(Hobby::Guitar)]) + int(g.trait[1]),  // Rockstar
      int(g.l.hobby[int(Hobby::Stars)]) * 6 + int(g.wishes) * 25 + int(g.l.ship) * 40,   // Astral
      int(g.cooked) * 5 + int(g.fed) / 4 + int(g.l.house) * 15,                          // Chef
  };
  int best = 0;
  for (int i = 1; i < 5; i++) if (score[i] > score[best]) best = i;
  return score[best] >= 30 ? Evo(best + 1) : Evo::None;
}

void celebrate(Game &g) {
  const int now = stage(g);
  if (!g.form && now >= Grown) g.form = g.trips + g.caught / 3 >= 7 ? 1 : 2;  // who did he become?
  if (g.l.stage < Grown && now >= Grown && g.l.stars >= 10) g.l.caps = uint8_t(std::min(8, g.l.caps + 1));
  if (now == Elder) g.l.ship = 1;
  g.l.stage = uint8_t(now);
  if (g.inside) g.seen = uint8_t(home_level(g));  // one party for both
  big_day(g, Moment::Grew);
}

void lay(Game &g) {
  g.eggs = 0;
  for (Kin k : g.l.heir) if (k != NOBODY) g.nest[g.eggs++] = k;
  for (int s = 0; s < SPECIES; s++) g.nest[g.eggs++] = Kin(s * COATS + (rnd(g) < 1 / 12.f ? GOLDEN : int(rnd(g) * 2.99f)));
  g.egg = 0;
  g.laid = true;
}

void leave(Game &g) {
  Game n;
  n.rng = g.rng;
  n.t = g.t;
  n.wasA = g.wasA;
  n.wasB = g.wasB;
  n.wasC = g.wasC;
  n.kept = g.kept;
  n.seen = g.seen;
  n.moments = uint16_t(g.moments | 1 << int(Moment::Space));  // told after he is gone
  n.trophies = g.trophies;
  n.finds = g.finds;
  n.heard = g.heard;
  n.claude = g.claude;
  n.shop = g.shop;  // SH6: shells and wardrobe stay for the next pet
  n.l.house = uint8_t(home_level(g));
  n.l.caps = g.l.caps;
  n.l.cities = g.l.cities;
  n.l.paints = g.l.paints;
  n.l.year = g.l.year;
  std::copy(g.l.past, g.l.past + PAST, n.l.past);
  n.l.pasts = g.l.pasts;
  if (n.l.pasts == PAST) {  // the oldest star makes room
    std::copy(n.l.past + 1, n.l.past + PAST, n.l.past);
    n.l.pasts--;
  }
  n.l.past[n.l.pasts++] = kin(g);
  std::copy(g.l.kid, g.l.kid + KIDS, n.l.heir);
  n.l.nobody = 1;
  n.touched = true;
  g = n;
}
