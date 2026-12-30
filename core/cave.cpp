#include "cave.h"
#include "game.h"
#include "life.h"
#include "shop.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace cave {
namespace {

uint32_t lcg(uint32_t &s) {
  s = s * 1664525u + 1013904223u;
  return s;
}

constexpr int DX[4] = {0, 0, 1, -1};
constexpr int DY[4] = {-1, 1, 0, 0};
constexpr int OPP[4] = {South, North, West, East};

constexpr uint16_t WALL_PAL[4]  = {0x3A28, 0x2990, 0x6246, 0x4228};
constexpr uint16_t FLOOR_PAL[4] = {0x1924, 0x10C8, 0x3164, 0x2146};
constexpr uint16_t ACC_PAL[4]   = {0x4E88, 0x3DDF, 0xFD20, 0x9CF3};

bool room_tiles_connected(const Map &m, int idx) {
  uint8_t tiles[GH][GW];
  build_tiles(m, idx, tiles);
  const Room &rm = m.r[idx];
  bool vis[GH][GW] = {};
  int qx[GW * GH], qy[GW * GH], head = 0, tail = 0;
  qx[tail] = GW / 2; qy[tail] = GH / 2; tail++;
  vis[GH / 2][GW / 2] = true;
  while (head < tail) {
    const int x = qx[head], y = qy[head]; head++;
    for (int d = 0; d < 4; d++) {
      const int nx = x + DX[d], ny = y + DY[d];
      if (nx < 0 || nx >= GW || ny < 0 || ny >= GH || vis[ny][nx]) continue;
      if (tiles[ny][nx] == Wall) continue;
      vis[ny][nx] = true;
      qx[tail] = nx; qy[tail] = ny; tail++;
    }
  }
  if (rm.next[North] >= 0 && !vis[0][GW / 2]) return false;
  if (rm.next[South] >= 0 && !vis[GH - 1][GW / 2]) return false;
  if (rm.next[East] >= 0 && !vis[GH / 2][GW - 1]) return false;
  if (rm.next[West] >= 0 && !vis[GH / 2][0]) return false;
  return true;
}

void load_room(State &st, int idx, float ex, float ey) {
  st.room = int8_t(idx);
  st.px = st.entry_x = ex;
  st.py = st.entry_y = ey;
  build_tiles(st.map, idx, st.tiles);
  const Room &rm = st.map.r[idx];
  st.hopper_x = float((GW / 2) * 16 + 8);
  st.hopper_y = float(rm.hopper_y * 16 + 8);
  st.hopper_vx = (idx & 1) ? 34.f : -34.f;
  st.stun_t = 0.f;
}

}  // namespace

void build_tiles(const Map &m, int idx, uint8_t tiles[GH][GW]) {
  const Room &rm = m.r[idx];
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++)
      tiles[y][x] = (x == 0 || x == GW - 1 || y == 0 || y == GH - 1) ? Wall : Floor;

  if (rm.next[North] >= 0) tiles[0][GW / 2] = (rm.locked & (1u << North)) ? LockedDoor : Floor;
  if (rm.next[South] >= 0) tiles[GH - 1][GW / 2] = (rm.locked & (1u << South)) ? LockedDoor : Floor;
  if (rm.next[East] >= 0)  tiles[GH / 2][GW - 1] = (rm.locked & (1u << East)) ? LockedDoor : Floor;
  if (rm.next[West] >= 0)  tiles[GH / 2][0] = (rm.locked & (1u << West)) ? LockedDoor : Floor;

  if (idx == m.key_room && !(rm.flags & 2)) tiles[GH / 2][GW / 2] = Key;
  if (idx == m.chest_room && !(rm.flags & 4)) tiles[GH / 2][GW / 2] = Chest;
  if (rm.block_x > 0 && rm.block_x < GW - 1 && rm.block_y > 0 && rm.block_y < GH - 1 && tiles[rm.block_y][rm.block_x] == Floor)
    tiles[rm.block_y][rm.block_x] = Block;
}

Map generate_raw(uint32_t seed) {
  Map m;
  m.seed = seed;
  uint32_t rng = seed ^ 0x9E3779B9u;
  const int pal = int(lcg(rng) & 3u);
  m.wall_col = WALL_PAL[pal];
  m.floor_col = FLOOR_PAL[pal];
  m.accent_col = ACC_PAL[pal];

  const int target = 5 + int(lcg(rng) % 5u);  // 5..9 rooms
  int8_t grid[5][5];
  memset(grid, -1, sizeof grid);
  grid[2][2] = 0;
  m.r[0].gx = 2; m.r[0].gy = 2;
  m.rooms = 1;

  int parent[MAX_ROOMS] = {-1};
  int depth[MAX_ROOMS] = {0};

  int guard = 0;
  while (m.rooms < target && guard++ < 200) {
    const int from = int(lcg(rng) % m.rooms);
    const int d = int(lcg(rng) & 3u);
    const int nx = m.r[from].gx + DX[d];
    const int ny = m.r[from].gy + DY[d];
    if (nx < 0 || nx >= 5 || ny < 0 || ny >= 5 || grid[ny][nx] >= 0) continue;
    const int id = m.rooms++;
    grid[ny][nx] = int8_t(id);
    m.r[id].gx = int8_t(nx);
    m.r[id].gy = int8_t(ny);
    m.r[from].next[d] = int8_t(id);
    m.r[id].next[OPP[d]] = int8_t(from);
    parent[id] = from;
    depth[id] = depth[from] + 1;
  }

  int chest = m.rooms - 1;
  for (int i = 1; i < m.rooms; i++)
    if (depth[i] > depth[chest]) chest = i;
  m.chest_room = int8_t(chest);

  const int p = parent[chest];
  if (p >= 0) {
    for (int d = 0; d < 4; d++)
      if (m.r[p].next[d] == chest) m.r[p].locked |= uint8_t(1u << d);
  }

  int key = 0;
  for (int i = 1; i < m.rooms; i++)
    if (i != chest) { key = i; if (depth[i] >= 1) break; }
  m.key_room = int8_t(key);

  for (int i = 1; i < m.rooms; i++) {
    if (i == chest) continue;
    m.r[i].block_x = uint8_t((lcg(rng) & 1) ? 4 : GW - 5);
    m.r[i].block_y = uint8_t((lcg(rng) & 1) ? 2 : GH - 3);
    if ((lcg(rng) % 3) != 0) m.r[i].flags |= 1;  // has_hopper
    m.r[i].hopper_y = int8_t((lcg(rng) & 1) ? 2 : GH - 3);
  }
  return m;
}

bool solvable(const Map &m) {
  if (m.rooms < 5 || m.rooms > MAX_ROOMS) return false;
  if (m.start_room < 0 || m.start_room >= m.rooms) return false;
  if (m.chest_room < 0 || m.chest_room >= m.rooms) return false;
  if (m.key_room < 0 || m.key_room >= m.rooms) return false;
  for (int i = 0; i < m.rooms; i++)
    if (!room_tiles_connected(m, i)) return false;

  bool vis[MAX_ROOMS][2] = {};
  int qr[MAX_ROOMS * 2], qk[MAX_ROOMS * 2], head = 0, tail = 0;
  const int k0 = (m.start_room == m.key_room) ? 1 : 0;
  vis[m.start_room][k0] = true;
  qr[tail] = m.start_room; qk[tail] = k0; tail++;

  while (head < tail) {
    const int rm = qr[head], hk = qk[head]; head++;
    if (rm == m.chest_room) return true;
    for (int d = 0; d < 4; d++) {
      const int nxt = m.r[rm].next[d];
      if (nxt < 0 || nxt >= m.rooms) continue;
      if ((m.r[rm].locked & (1u << d)) && !hk) continue;
      const int nhk = hk || (nxt == m.key_room);
      if (!vis[nxt][nhk]) {
        vis[nxt][nhk] = true;
        qr[tail] = nxt; qk[tail] = nhk; tail++;
      }
    }
  }
  return false;
}

Map generate(uint32_t seed) {
  for (uint32_t tries = 0; tries < 64; tries++) {
    Map m = generate_raw(seed + tries);
    if (solvable(m)) return m;
  }
  return generate_raw(seed);
}

uint32_t daily_seed(const Game &g, const Input &in) {
  return uint32_t(today(g, in)) * 2654435761u ^ g.id;
}

void enter(Game &g, uint32_t seed) {
  g.card = 0;
  g.scene = Scene::Cave;
  g.scene_t = 0;
  g.cave = State{};
  g.cave.map = generate(seed);
  load_room(g.cave, g.cave.map.start_room, float((GW / 2) * 16 + 8), float((GH / 2) * 16 + 8));
}

void enter_custom(Game &g, uint32_t seed, uint16_t wall, uint16_t floor, uint16_t acc) {
  enter(g, seed);
  if (wall) g.cave.map.wall_col = wall;
  if (floor) g.cave.map.floor_col = floor;
  if (acc) g.cave.map.accent_col = acc;
}

bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c) {
  if (c) {
    end_scene(g);
    return false;
  }
  State &st = g.cave;
  st.t += dt;
  st.swing_t = std::max(0.f, st.swing_t - dt);
  Room &rm = st.map.r[st.room];

  if (b) {
    st.swing_t = 0.25f;
    g.sound = Sound::Chat;
    if ((rm.flags & 1) && std::hypot(st.hopper_x - st.px, st.hopper_y - st.py) < 28.f) {
      st.stun_t = 3.f;
      g.sound = Sound::Happy;
    }
  }

  float vx = std::fabs(in.tilt) > 0.15f ? std::clamp(in.tilt, -1.f, 1.f) * 70.f : 0.f;
  float vy = 0.f;
  if (a && std::fabs(vx) < 5.f) vy = (st.dir == North) ? -65.f : (st.dir == South) ? 65.f : 0.f;
  if (vx > 5.f) st.dir = East;
  else if (vx < -5.f) st.dir = West;
  else if (vy < -5.f) st.dir = North;
  else if (vy > 5.f) st.dir = South;

  const float nx = std::clamp(st.px + vx * dt, 8.f, float(GW * 16 - 8));
  const float ny = std::clamp(st.py + vy * dt, 8.f, float(GH * 16 - 8));
  const int tx = std::clamp(int(nx) / 16, 0, GW - 1);
  const int ty = std::clamp(int(ny) / 16, 0, GH - 1);
  uint8_t &tile = st.tiles[ty][tx];

  if (tile == Block && a) {
    const int px2 = tx + DX[st.dir], py2 = ty + DY[st.dir];
    if (px2 > 0 && px2 < GW - 1 && py2 > 0 && py2 < GH - 1 && st.tiles[py2][px2] == Floor) {
      st.tiles[py2][px2] = Block;
      rm.block_x = uint8_t(px2);
      rm.block_y = uint8_t(py2);
      tile = Floor;
      g.sound = Sound::Chat;
    }
  } else if (tile == LockedDoor && st.has_key) {
    tile = Floor;
    rm.locked = 0;
    g.sound = Sound::Happy;
  }

  if (tile != Wall && tile != Block && tile != LockedDoor) {
    st.px = nx;
    st.py = ny;
  }

  const int cx = std::clamp(int(st.px) / 16, 0, GW - 1);
  const int cy = std::clamp(int(st.py) / 16, 0, GH - 1);
  if (st.tiles[cy][cx] == Key) {
    st.tiles[cy][cx] = Floor;
    rm.flags |= 2;
    st.has_key = true;
    g.sound = Sound::Happy;
    g.emote = Emote::Star;
    g.emote_t = 2.f;
  } else if (st.tiles[cy][cx] == Chest) {
    st.tiles[cy][cx] = Floor;
    rm.flags |= 4;
    st.won = true;
    shop::earn(g, in, shop::Pay::Trip);
    g.fun = std::min(100.f, g.fun + 20.f);
    g.cheer = 2.5f;
    g.sound = Sound::Gift;
    g.touched = true;
    end_scene(g);
    return false;
  }

  auto step_room = [&](Dir d, float ex, float ey) {
    if (rm.next[d] >= 0 && !(rm.locked & (1u << d))) load_room(st, rm.next[d], ex, ey);
  };
  if (cy == 0 && cx == GW / 2) step_room(North, float((GW / 2) * 16 + 8), float((GH - 2) * 16 + 8));
  else if (cy == GH - 1 && cx == GW / 2) step_room(South, float((GW / 2) * 16 + 8), float(1 * 16 + 8));
  else if (cx == GW - 1 && cy == GH / 2) step_room(East, float(1 * 16 + 8), float((GH / 2) * 16 + 8));
  else if (cx == 0 && cy == GH / 2) step_room(West, float((GW - 2) * 16 + 8), float((GH / 2) * 16 + 8));

  if (rm.flags & 1) {
    st.stun_t = std::max(0.f, st.stun_t - dt);
    if (st.stun_t <= 0.f) {
      st.hopper_x += st.hopper_vx * dt;
      if (st.hopper_x < 28.f || st.hopper_x > float(GW * 16 - 28)) st.hopper_vx = -st.hopper_vx;
      if (std::hypot(st.hopper_x - st.px, st.hopper_y - st.py) < 12.f) {
        st.px = st.entry_x;
        st.py = st.entry_y;
        g.sound = Sound::Chat;
      }
    }
  }
  return true;
}

}  // namespace cave
