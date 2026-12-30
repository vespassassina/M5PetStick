#include "place.h"
#include "game.h"
#include "life.h"
#include "shop.h"
#include <algorithm>
#include <cmath>

namespace place {

bool found(const Game &g, uint8_t id, int item) {
  if (id >= COUNT || item < 0 || item >= 3) return false;
  return (g.place_finds >> (id * 3 + item)) & 1;
}

int found_count(const Game &g, uint8_t id) {
  int n = 0;
  for (int i = 0; i < 3; i++) n += found(g, id, i);
  return n;
}

bool gold(const Game &g, uint8_t id) {
  return id < COUNT && found_count(g, id) == 3;
}

uint8_t postcard_id(uint8_t id) {
  if (id == Paris) return uint8_t(FINDS + 1);
  if (id == Rome) return uint8_t(FINDS + 2);
  return uint8_t(FINDS + CITIES + 1);  // Pisa (new city #8)
}

int walk_id_for_card(uint8_t card) {
  if (card == FINDS + 1) return Paris;
  if (card == FINDS + 2) return Rome;
  if (card == FINDS + CITIES + 1) return Pisa;
  return -1;
}

const char *name(uint8_t id) {
  static constexpr const char *NAMES[COUNT] = {"Paris", "Rome", "Pisa"};
  return NAMES[id % COUNT];
}

void enter(Game &g, uint8_t id) {
  id %= COUNT;
  g.card = 0;
  g.scene = Scene::Place;
  g.scene_t = 0;
  g.walk = State{};
  g.walk.id = id;
  g.walk.x = 40.f;
  g.walk.arch_lit = uint8_t((g.id + id + 1) % 3);
  if (id == Pisa) g.pisa_visited = 1;
  else g.l.cities |= uint8_t(1u << id);
  g.touched = true;
}

static void finish_mini(Game &g, const Input &in) {
  g.walk.in_game = false;
  g.walk.won = true;
  g.walk.mini_t = 0;
  shop::earn(g, in, shop::Pay::Trip);
  g.fun = std::min(100.f, g.fun + 15.f);
  g.cheer = 2.5f;
  g.sound = Sound::Happy;
  g.emote = Emote::Star;
  g.emote_t = 2.5f;
  g.touched = true;
}

bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  if (c) {
    end_scene(g);
    return false;
  }
  State &w = g.walk;
  w.t += dt;

  if (!w.in_game) {
    // Walk 3 screens wide with tilt (or B steps forward for one-hand play)
    float vx = 0.f;
    if (std::fabs(in.tilt) > 0.15f) vx = std::clamp(in.tilt, -1.f, 1.f) * 95.f;
    if (b) vx = 95.f;
    w.x = std::clamp(w.x + vx * dt, 16.f, PLACE_W - 24.f);
    if (vx != 0.f) g.dir = vx > 0 ? 1 : -1;
    g.moving = std::fabs(vx) > 2.f;

    // Collect any of the 3 hidden items on the walk
    for (int i = 0; i < 3; i++) {
      if (!found(g, w.id, i) && std::fabs(w.x - FIND_X[i]) < 20.f) {
        g.place_finds |= uint16_t(1u << (w.id * 3 + i));
        g.sound = Sound::Happy;
        g.emote = Emote::Star;
        g.emote_t = 2.f;
        g.touched = true;
        if (gold(g, w.id)) {
          g.card = postcard_id(w.id);
          g.cheer = 3.f;
        }
      }
    }

    // Start the landmark's short game with A when near the landmark
    if (a && std::fabs(w.x - LANDMARK_X) < 55.f) {
      w.in_game = true;
      w.mini_t = 0.f;
      w.climb_y = 0.f;
      w.bird_x = 220.f;
      w.arch_round = 0;
      w.arch_pick = 1;
      w.arch_lit = uint8_t((g.rng ^ uint32_t(w.t * 10)) % 3);
      w.tower_angle = 4.f;
      w.tower_vel = 0.f;
      g.sound = Sound::Chat;
    }
    return true;
  }

  // Short games (never lose; stop any time with C)
  w.mini_t += dt;
  if (w.id == Paris) {
    // Eiffel Tower: climb stairs with A, dodge birds/lifts with tilt
    w.bird_x -= 75.f * dt;
    if (w.bird_x < -20.f) w.bird_x = 250.f;
    if (a) w.climb_y += 14.f;
    // Gentle wobble if bird hits near pet center without dodging
    const float pet_dx = std::clamp(in.tilt, -1.f, 1.f) * 30.f;
    if (std::fabs(w.bird_x - (120.f + pet_dx)) < 10.f && std::fmod(w.climb_y, 25.f) > 10.f) {
      w.climb_y = std::max(0.f, w.climb_y - 12.f * dt);
    }
    if (w.climb_y >= 100.f || w.mini_t >= 20.f) finish_mini(g, in);
  } else if (w.id == Rome) {
    // Colosseum: pick the lit arch with B, step through with A (3 rounds)
    if (b) w.arch_pick = uint8_t((w.arch_pick + 1) % 3);
    if (a) {
      if (w.arch_pick == w.arch_lit) {
        w.arch_round++;
        w.arch_lit = uint8_t((w.arch_lit + 1 + w.arch_round) % 3);
        g.sound = Sound::Happy;
        if (w.arch_round >= 3) finish_mini(g, in);
      } else {
        g.sound = Sound::Chat;  // cute wobble, no penalty
      }
    }
  } else {
    // Pisa: tilt to keep the leaning tower balanced for 15 s
    const float lean = (w.tower_angle >= 0.f ? 1.f : -1.f) * 9.f;
    const float control = -std::clamp(in.tilt, -1.f, 1.f) * 32.f + (a ? -w.tower_angle * 1.5f : 0.f);
    w.tower_vel = std::clamp((w.tower_vel + (lean + control) * dt) * std::max(0.f, 1.f - 2.5f * dt), -28.f, 28.f);
    w.tower_angle += w.tower_vel * dt;
    if (std::fabs(w.tower_angle) > 25.f) {
      // Wobble reset, no losing
      w.tower_angle *= 0.4f;
      w.tower_vel = 0.f;
      w.mini_t = std::max(0.f, w.mini_t - 2.f);
    }
    if (w.mini_t >= 15.f) finish_mini(g, in);
  }
  return true;
}

}  // namespace place
