#include "ride.h"
#include "inner.h"
#include "shop.h"
#include <algorithm>
#include <cmath>

namespace ride {

bool unlocked(const Game &g, Wheel w) {
  const int s = stage(g);
  if (w == Motorbike || w == Jeep) return s >= Grown;
  if (w == Scooter) return s >= Teen;
  return s >= Pupil;
}

void start(Game &g, Wheel w) {
  if (!unlocked(g, w)) w = Skateboard;
  g.errand = Go::None;
  g.scene = Scene::Ride;
  g.ride = {};
  g.ride.wheel = w;
  g.tools = 0;
  g.fade = DOOR_TIME / 2;
  goodbye(g);
}

void next_wheel(Game &g) {
  for (int i = 1; i <= WHEELS; i++) {
    const Wheel cand = Wheel((int(g.ride.wheel) + i) % WHEELS);
    if (unlocked(g, cand)) {
      g.ride.wheel = cand;
      g.ride.trick = g.ride.vy = 0;
      g.ride.y = 104.f;
      inner::say(g, Sound::Chat);
      return;
    }
  }
}

bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  State &r = g.ride;
  if (c) { end_scene(g); return false; }  // GA7: exit at any second
  r.t += dt;
  if (r.trick > 0) r.trick = std::max(0.f, r.trick - dt);
  if (r.bell > 0) r.bell = std::max(0.f, r.bell - dt);
  r.headlight = (r.wheel == Scooter || r.wheel == Motorbike || r.wheel == Jeep) && dark(in);

  if (b) {
    if (r.wheel == Bicycle) { r.bell = .8f; inner::say(g, Sound::Egg); }  // bell on B
    else next_wheel(g);
  }

  // GA4: one-hand controls + rides smoothly on his own if nothing pressed!
  if (r.wheel == Skateboard) {
    const float target = 55.f + std::clamp(in.tilt * 45.f, -20.f, 45.f);
    r.speed += (target - r.speed) * std::min(1.f, 3.f * dt);
    if (a && r.y >= 103.f) { r.vy = -155.f; r.trick = .7f; inner::say(g, Sound::Happy); }
    r.vy += 320.f * dt;
    r.y = std::min(104.f, r.y + r.vy * dt);
    if (r.y >= 104.f) r.vy = 0;
  } else if (r.wheel == Bicycle) {
    if (a) { r.speed = std::min(115.f, r.speed + 24.f); inner::say(g, Sound::Chat); }
    r.speed = std::max(45.f, r.speed - 18.f * dt);  // coasts smoothly on his own
  } else if (r.wheel == Motorbike) {  // hold A to rev & pop a wheelie
    const float target = in.a ? 135.f : 65.f;
    r.speed += (target - r.speed) * std::min(1.f, 4.f * dt);
    if (a) { r.trick = .6f; inner::say(g, Sound::Happy); }
  } else if (r.wheel == Jeep) {  // rugged shore cruiser, A honks
    const float target = in.a ? 110.f : 58.f;
    r.speed += (target - r.speed) * std::min(1.f, 3.5f * dt);
    if (a) { r.bell = .6f; inner::say(g, Sound::Hello); }
  } else {  // Electric scooter: hold A to go fast, cruises smoothly alone
    const float target = in.a ? 115.f : 52.f;
    r.speed += (target - r.speed) * std::min(1.f, 4.f * dt);
  }

  r.dist += r.speed * dt;
  g.dir = 1;
  g.moving = true;

  if (r.t >= DURATION) {
    inner::add(g.fun, -25);
    shop::earn(g, in, shop::Hobby);
    g.heart = 1.5f;
    g.touched = true;
    inner::say(g, Sound::Happy);
    end_scene(g);
    return false;
  }
  return true;
}

}  // namespace ride
