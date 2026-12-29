// Writes preview frames as PPM.
#include "../core/game.h"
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
int main() {
  Game g;
  Input day, night;
  night.hour = 23;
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
  g = at(1, 290); g.asleep = true; g.smile = 1; shot(g, night, "16-night");
  g.screen = Screen::Clock; g.field = 1; shot(g, day, "17-clock");
  Input w = day;
  g = at(2, 520);
  w.sky = Sky::Rain; shot(g, w, "18-rain");
  w.sky = Sky::Snow; shot(g, w, "19-snow");
  w.sky = Sky::Fog; shot(g, w, "20-fog");
  w.sky = Sky::Overcast; shot(g, w, "21-overcast");
  w.sky = Sky::Clear; w.hour = 19; shot(g, w, "22-dusk");
  w = night; w.sky = Sky::Snow; g.asleep = true; shot(g, w, "23-snow-night");
  w.sky = Sky::Storm; g.t = 9.1f; shot(g, w, "24-storm-night");
  uint8_t code[QR * QR];
  qr("WIFI:T:WPA;S:Stickagotchi;P:40718265;;", code);
  g = at(1, 360); g.screen = Screen::Setup;
  w = day; w.qr = code; w.code = 40718265; shot(g, w, "25-setup");
  w.link = Link::Busy; shot(g, w, "26-setup-busy");
  w.link = Link::Ok; shot(g, w, "27-setup-ok");
  w.link = Link::Bad; shot(g, w, "28-setup-bad");
}
