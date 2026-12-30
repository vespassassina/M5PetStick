#include "arcade.h"
#include "inner.h"
#include "shop.h"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace {

void reset_objs(State &s, Game &g) {
  for (auto &o : s.obj) o = {};
  s.px = s.kind == Runner ? 54.f : 120.f;
  s.py = s.kind == Hop ? 92.f : 104.f;
  s.vy = 0;
  s.t = 0;
  s.spawn = 0.5f;
  s.stumble = 0;
  s.score = 0;
  if (s.kind == Hop) {  // initial clouds
    for (int i = 0; i < 4; i++) s.obj[i] = {float(40 + i * 52), float(108 - i * 24), 16.f, 0, true};
  } else if (s.kind == Catch) {
    s.obj[0] = {40.f + inner::rnd(g) * 160.f, 16.f, 48.f, 0, true};
  }
}

void finish(Game &g, const Input &in) {
  const int k = int(g.arcade.kind) % GAMES;
  if (g.arcade.score > g.arcade_best[k]) g.arcade_best[k] = g.arcade.score;
  // 1 to 3 shells on completion, capped at 10/day (via Hobby/Care or direct small cap)
  const int reward = g.arcade.score >= 12 ? 3 : g.arcade.score >= 5 ? 2 : 1;
  if (g.arcade_day != today(g, in)) { g.arcade_day = today(g, in); g.arcade_shells = 0; }
  const int give = std::min(reward, std::max(0, 10 - int(g.arcade_shells)));
  if (give > 0) {
    g.arcade_shells = uint8_t(g.arcade_shells + give);
    const int before = g.shop.shells;
    g.shop.shells = uint16_t(std::min(shop::MAX_SHELLS, before + give));
    if (g.shop.shells > before) { g.shell_pop = 2.f; g.shell_gain = uint8_t(g.shop.shells - before); }
  }
  inner::add(g.fun, -25);
  g.heart = 1.5f;
  g.touched = true;
  inner::say(g, Sound::Happy);
  end_scene(g);
}

}  // namespace

void start(Game &g, Kind k) {
  g.errand = Go::None;
  g.scene = Scene::Arcade;
  g.arcade.kind = k;
  reset_objs(g.arcade, g);
  g.tools = 0;
  g.fade = DOOR_TIME / 2;
  goodbye(g);
}

void next_game(Game &g) {
  g.arcade.kind = Kind((int(g.arcade.kind) + 1) % GAMES);
  reset_objs(g.arcade, g);
  inner::say(g, Sound::Chat);
}

bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  State &s = g.arcade;
  if (c) { end_scene(g); return false; }  // GA7: exit at any second
  if (b) { next_game(g); return true; }
  s.t += dt;
  if (s.stumble > 0) s.stumble = std::max(0.f, s.stumble - dt);
  if (s.t >= ROUND) { finish(g, in); return false; }

  if (s.kind == Catch) {
    const float vx = std::fabs(in.tilt) > .08f ? in.tilt * 160.f : 0.f;
    s.px = std::clamp(s.px + vx * dt, 24.f, 216.f);
    if (vx != 0) g.dir = vx > 0 ? 1 : -1;
    if ((s.spawn -= dt) <= 0) {
      s.spawn = std::max(.45f, 1.1f - s.t * .008f);
      for (auto &o : s.obj) if (!o.on) { o = {24.f + inner::rnd(g) * 192.f, 10.f, 45.f + inner::rnd(g) * 30.f, uint8_t(int(inner::rnd(g) * 3)), true}; break; }
    }
    for (auto &o : s.obj) if (o.on) {
      o.y += o.v * dt;
      if (std::fabs(o.x - s.px) < 18 && std::fabs(o.y - s.py) < 16) {
        o.on = false;
        s.score++;
        inner::say(g, Sound::Egg);
      } else if (o.y > H + 8) {
        o.on = false;  // missed: no penalty
      }
    }
  } else if (s.kind == Hop) {
    const float vx = std::fabs(in.tilt) > .08f ? in.tilt * 140.f : 0.f;
    s.px = std::clamp(s.px + vx * dt, 20.f, 220.f);
    if (vx != 0) g.dir = vx > 0 ? 1 : -1;
    if (a && s.vy >= -10.f && s.py >= 80.f) { s.vy = -145.f; inner::say(g, Sound::Happy); }
    s.vy += 260.f * dt;
    s.py += s.vy * dt;
    for (auto &o : s.obj) if (o.on) {
      o.y += o.v * dt;
      if (s.vy > 0 && std::fabs(o.x - s.px) < 22 && std::fabs(o.y - (s.py + 10)) < 8) {
        s.vy = -150.f;
        s.score++;
        inner::say(g, Sound::Egg);
      }
      if (o.y > H + 10) { o.y = 12.f; o.x = 30.f + inner::rnd(g) * 180.f; }
    }
    if (s.py > 108.f) { s.py = 108.f; s.vy = -135.f; }  // bounce back up, never lose!
  } else {  // Runner on skateboard
    if (a && s.py >= 103.f) { s.vy = -165.f; inner::say(g, Sound::Happy); }
    s.vy += 360.f * dt;
    s.py = std::min(104.f, s.py + s.vy * dt);
    if (s.py >= 104.f) s.vy = 0;
    const float spd = 85.f + s.t * 1.4f;
    if ((s.spawn -= dt) <= 0) {
      s.spawn = std::max(.7f, 1.5f - s.t * .01f);
      for (auto &o : s.obj) if (!o.on) { o = {252.f, 108.f, spd, uint8_t(int(inner::rnd(g) * 2)), true}; break; }
    }
    for (auto &o : s.obj) if (o.on) {
      o.x -= spd * dt;
      if (std::fabs(o.x - s.px) < 12 && s.py > 92.f && s.stumble <= 0) {
        o.on = false;
        s.stumble = .6f;  // stumbles, gets right back up (no losing!)
        inner::say(g, Sound::No);
      } else if (o.x < -12) {
        o.on = false;
        s.score++;
      }
    }
  }
  return true;
}

}  // namespace arcade
