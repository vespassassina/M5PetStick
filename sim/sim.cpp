// Writes preview frames as PPM.
#include "../core/game.h"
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
int main() {
  Game g;
  Input day, night;
  night.hour = 23;
  g.species = 1;
  shot(g, day, "1-eggs");
  g.screen = Screen::Hatch; g.hatch = 1.4f; shot(g, day, "2-crack");
  g.screen = Screen::Island;
  g.species = 0; g.x = 180; g.apples[0] = {225, 108, true}; shot(g, day, "3-pip");
  g.species = 1; g.x = 360; g.apples[0].on = false; g.heart = 1; shot(g, day, "4-ember");
  g.species = 2; g.x = 560; g.heart = 0; shot(g, day, "5-bubble");
  g.x = 270; g.asleep = true; shot(g, night, "6-night");
}
