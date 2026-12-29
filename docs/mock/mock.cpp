// Design mock-ups of screens that do not exist yet, drawn with the real renderer.
#include "../../core/render.cpp"
#include <cstdio>
#include <string>
static uint16_t fb[W * H];
static Canvas c{fb};
static void out(const char *name) {
  FILE *f = fopen((std::string("sim/out/mock/") + name + ".ppm").c_str(), "wb");
  fprintf(f, "P6 %d %d 255\n", W, H);
  for (uint16_t p : fb) {
    unsigned char b[3] = {(unsigned char)((p >> 11) * 255 / 31), (unsigned char)((p >> 5 & 63) * 255 / 63), (unsigned char)((p & 31) * 255 / 31)};
    fwrite(b, 1, 3, f);
  }
  fclose(f);
}
static Game at(int sp, float x) { Game g; g.screen = Screen::Island; g.species = sp; g.x = x; g.dir = 1; g.t = 1; return g; }
static void scene(const Game &g, int hour) {
  Input in; in.hour = hour; island(c, g, in);
  c.rect(4, 4, 56, 11, hour >= 19 || hour < 7 ? C(0x141a3a) : C(0x8fd3f4));  // no permanent hunger bar
}
static void bubble(int x, int y, int w, int h) {
  c.rect(x + 2, y, w - 4, h, WHITE); c.rect(x, y + 2, w, h - 4, WHITE); c.rect(x + 1, y + 1, w - 2, h - 2, WHITE);
  c.oval(x - 1, y + h + 2, 2, 2, WHITE); c.oval(x - 5, y + h + 7, 1, 1, WHITE);
}
static void shell(int x, int y) {
  for (int i = 0; i < 8; i++) c.rect(x - i, y - 8 + i, i * 2 + 1, 1, i % 3 == 2 ? C(0xe77fa6) : C(0xffc4d8));
  c.rect(x - 3, y, 7, 2, C(0xe77fa6));
}
static void apple(int x, int y) { c.oval(x, y, 4, 4, RED); c.rect(x, y - 6, 1, 3, C(0x3f8f34)); }
static void hand(int x, int y) {
  for (int i = 0; i < 4; i++) c.rect(x - 5 + i * 3, y - 6 + (i == 0 || i == 3), 2, 7, C(0xffd9b0));
  c.rect(x - 5, y, 11, 6, C(0xffd9b0)); c.rect(x + 6, y + 1, 2, 3, C(0xffd9b0));
}
static void ball(int x, int y) { c.oval(x, y, 5, 5, C(0xffd93b)); c.rect(x - 5, y - 1, 11, 2, RED); }
static void bag(int x, int y) {
  c.rect(x - 6, y - 3, 13, 9, C(0x9a6a3c)); c.rect(x - 3, y - 6, 7, 1, C(0x9a6a3c));
  c.rect(x - 4, y - 5, 1, 2, C(0x9a6a3c)); c.rect(x + 4, y - 5, 1, 2, C(0x9a6a3c)); c.rect(x - 1, y - 1, 3, 3, C(0xffd93b));
}
static void lantern(int x, bool n) {
  if (n) c.oval(x, 88, 11, 9, C(0x5a5a3c));
  c.rect(x, 88, 2, 20, C(0x4a3626)); c.rect(x - 3, 82, 8, 9, n ? C(0xffe28a) : C(0xf3f0dc)); c.rect(x - 4, 80, 10, 2, C(0x8a3410));
}
static void ember(int x, int y, int r, int stage) {  // three ages
  const Look &l = LOOKS[1];
  int ear = 2 + stage * 3;
  for (int s : {-1, 1}) for (int i = 0; i < ear + 3; i++) c.rect(x + s * (r * 2 / 3) - i / 2, y - r - ear + i, i + 1, 1, i < 3 ? l.mark : l.body);
  if (stage) { c.oval(x - r - 3 - stage * 2, y + 1, 4 + stage * 3, 3 + stage * 2, l.body); c.oval(x - r - 6 - stage * 4, y - stage * 2, 2 + stage, 2 + stage, l.belly); }
  c.rect(x - r + 4, y + r - 2, 4, 4, l.mark); c.rect(x + r - 7, y + r - 2, 4, 4, l.mark);
  c.oval(x, y, r, r - 1, l.body); c.oval(x, y + r / 3, r / 2, r / 2 - 1, l.belly);
  int e = r / 2;
  for (int s : {-1, 1}) { c.rect(x + s * e - 1, y - 3, 3, 4, INK); c.rect(x + s * e - 1, y - 3, 1, 1, WHITE); }
  c.rect(x - e - 4, y + 2, 3, 2, BLUSH); c.rect(x + e + 2, y + 2, 3, 2, BLUSH); c.rect(x - 1, y + 3, 3, 1, INK);
  if (stage == 2) { c.rect(x - 10, y + 9, 21, 3, C(0x2a8fd6)); c.rect(x + 7, y + 11, 4, 8, C(0x2a8fd6)); }  // walker's scarf
}
int main() {
  Game g = at(1, 360);                                  // 1 back from a walk, it brought something
  scene(g, 15); shell(143, 108); bubble(134, 58, 30, 22); shell(149, 74);
  for (int i = 0; i < 6; i++) c.rect(20 + i * 14, 112 + (i % 2) * 3, 3, 2, C(0x3f8f34));
  out("1-found");
  g = at(0, 180);                                       // 2 the tool row
  scene(g, 12); c.rect(66, 6, 108, 24, C(0x222b52)); c.rect(64, 8, 112, 20, C(0x222b52));
  c.rect(94, 8, 24, 20, C(0xffd93b)); c.rect(96, 10, 20, 16, C(0x3b477d));
  apple(80, 19); hand(105, 18); ball(133, 18); bag(159, 18);
  out("2-tools");
  g = at(2, 520);                                       // 3 rain
  scene(g, 14); c.rect(0, 0, W, 74, C(0x7f93a8));
  for (int i = 0; i < 5; i++) { c.oval(20 + i * 52, 12 + i % 2 * 6, 28, 9, C(0xa9b6c4)); }
  tree(c, 55, false); palm(c, 225, false);
  creature(c, 2, 120, 104, false, false, false, 1, 1);
  c.rect(136, 78, 2, 34, C(0x3f8f34)); c.oval(124, 76, 24, 6, C(0x4fae4a)); c.rect(101, 76, 46, 1, C(0x2f8f4a));
  for (int i = 0; i < 70; i++) { int rx = (i * 53) % 240, ry = (i * 37) % 130; if (!(rx > 98 && rx < 150 && ry > 70)) c.rect(rx, ry, 1, 5, C(0xd6e6f5)); }
  out("3-rain");
  g = at(1, 360);                                       // 4 it grows up
  Input d; g.x = 360; scene(g, 10);
  c.rect(100, 89, 40, 29, C(0x69b84a));
  ember(50, 109, 8, 0); ember(112, 104, 12, 1); ember(186, 97, 17, 2);
  for (int x : {76, 142}) for (int i = 0; i < 3; i++) c.rect(x + i * 5, 110, 2, 2, WHITE);
  out("4-grows");
  g = at(0, 300); g.asleep = true;                      // 5 night, tucked in
  scene(g, 23); c.oval(202, 20, 9, 9, C(0xf4f1d0)); c.oval(199, 17, 2, 2, C(0xd8d4ae)); c.oval(206, 23, 1, 1, C(0xd8d4ae));
  c.rect(108, 105, 25, 9, C(0xc0566b)); c.rect(108, 105, 25, 2, C(0xf0d8dc)); lantern(154, true);
  for (int i = 0; i < 12; i++) { int fx = 12 + (i * 83) % 220, fy = 78 + (i * 23) % 34; c.rect(fx, fy, 2, 2, C(0xe8ff8a)); }
  out("5-night");
  g = at(0, 520); g.dir = 1;                            // 6 blow: seeds fly, it chases
  scene(g, 11);
  c.rect(62, 92, 1, 20, C(0x3f8f34)); c.oval(62, 90, 4, 4, C(0xf4f7ff));
  for (int i = 0; i < 14; i++) { int fx = 72 + (i * 47) % 150, fy = 44 + (i * 19) % 44; c.rect(fx, fy, 3, 1, WHITE); c.rect(fx + 1, fy + 1, 1, 3, C(0xdfe8f5)); }
  for (int i = 0; i < 3; i++) c.rect(8 + i * 5, 84 + i * 6, 26 - i * 4, 1, WHITE);
  out("6-blow");
  g = at(1, 300);                                       // 7 a lived-in island
  scene(g, 16); lantern(48, false); lantern(196, false);
  c.rect(168, 62, 2, 42, C(0x8a5a32)); c.rect(170, 62, 18, 11, C(0xff8fc0)); c.rect(174, 66, 4, 4, WHITE);
  for (int x : {24, 34}) { c.rect(x, 108, 3, 6, C(0xf5ead2)); c.oval(x + 1, 107, 5, 3, RED); c.rect(x - 1, 106, 1, 1, WHITE); }
  shell(214, 112); shell(228, 115);
  c.rect(14, 80, 26, 5, C(0x8a5a32)); c.rect(26, 58, 1, 22, C(0x5a3a22)); for (int i = 0; i < 16; i++) c.rect(28, 60 + i, 1 + i * 2 / 3, 1, WHITE);
  creature(c, 2, 74, 106, false, false, false, 1, 1);
  out("7-home");
  g = at(1, 360);                                       // 8 desk mode: Claude waits for you
  scene(g, 9); c.rect(142, 88, 2, 26, C(0x8a5a32)); c.rect(130, 66, 28, 24, C(0x8a5a32)); c.rect(132, 68, 24, 20, C(0xfff4dc));
  c.rect(142, 71, 4, 9, RED); c.rect(142, 82, 4, 3, RED);
  out("8-claude");
  // Second sheet: life, adventures, friends
  c.rect(0, 0, W, 98, C(0xf2d9b0)); c.rect(0, 98, W, 37, C(0xa8713f));                      // a: inside the house
  for (int x = 0; x < W; x += 30) c.rect(x, 98, 1, 37, C(0x8a5a32));
  for (int x = 10; x < W; x += 20) c.rect(x, 0, 2, 98, C(0xecd0a2));
  c.rect(98, 18, 44, 36, C(0x8a5a32)); c.rect(101, 21, 38, 30, C(0x8fd3f4)); c.rect(101, 41, 38, 10, C(0x2a9fd6)); c.rect(119, 21, 2, 30, C(0x8a5a32));
  c.rect(8, 84, 56, 26, C(0x8a5a32)); c.rect(10, 78, 52, 14, WHITE); c.rect(26, 80, 36, 18, C(0xc0566b)); c.oval(17, 80, 7, 4, C(0xdfe8f5));  // bed
  c.rect(178, 72, 34, 38, C(0x59627a)); c.rect(182, 86, 26, 18, C(0x2b3147)); c.rect(188, 92, 14, 8, C(0xff9a3c)); c.rect(186, 62, 18, 10, C(0xc9d1de)); c.rect(184, 60, 22, 2, C(0x8b94a8));  // stove
  c.rect(217, 44, 20, 66, C(0x8a5a32)); for (int r = 0; r < 3; r++) for (int b = 0; b < 4; b++) c.rect(219 + b * 4, 48 + r * 20, 3, 14, b % 2 ? C(0x2a8fd6) : r % 2 ? RED : C(0x4fae4a));
  c.oval(120, 118, 40, 9, C(0x3a8f8a)); creature(c, 1, 152, 108, false, true, false, 1.2f, 1); bubble(163, 58, 20, 20); apple(173, 69);
  out("../mock2/a-house");
  c.rect(0, 0, W, 70, C(0xffb27a)); c.rect(0, 40, W, 30, C(0xffcf8f)); c.oval(120, 70, 24, 24, C(0xfff0b0)); c.rect(0, 70, W, 65, C(0x2f6fa8));      // b: at sea, a choice
  for (int i = 0; i < 30; i++) c.rect((i * 71) % 230, 76 + (i * 29) % 56, 10, 1, C(0x7fb4dc));
  c.oval(28, 72, 26, 10, C(0x4b6b52)); c.rect(24, 44, 3, 22, C(0x6b4a32)); c.oval(25, 44, 11, 4, C(0x2f7f4a));
  c.oval(214, 72, 26, 14, C(0x6a5a78)); c.rect(204, 40, 18, 24, C(0x6a5a78)); c.rect(210, 38, 6, 3, RED);
  creature(c, 1, 116, 88, false, false, false, 1, 1);
  for (int i = 0; i < 12; i++) c.rect(88 + i, 100 + i, 64 - 2 * i, 1, C(0x8a5a32)); c.rect(142, 44, 2, 56, C(0x5a3a22));
  for (int i = 0; i < 34; i++) c.rect(145, 48 + i, 1 + i * 3 / 5, 1, WHITE);
  for (int x : {28, 212}) { c.rect(x - 13, 8, 26, 22, C(0x222b52)); c.rect(x - 11, 6, 22, 26, C(0x222b52)); }
  for (int i = 0; i < 8; i++) { c.rect(20 + i, 19 - i, 1, 2 * i + 1, C(0xffd93b)); c.rect(219 - i, 19 - i, 1, 2 * i + 1, C(0xffd93b)); }
  out("../mock2/b-choice");
  c.rect(0, 0, W, H, C(0x3b477d)); c.rect(24, 12, 196, 112, C(0x2a3360)); c.rect(20, 8, 196, 112, WHITE);                        // c: postcard home
  c.rect(28, 16, 130, 96, C(0x1b2350)); for (int i = 0; i < 26; i++) c.rect(30 + (i * 47) % 126, 18 + (i * 13) % 44, 1, 1, WHITE);
  for (int i = 0; i < 40; i++) c.rect(92 - i, 46 + i, 2 * i + 1, 1, i < 11 ? WHITE : C(0x59627a)); c.rect(28, 86, 130, 26, C(0xdfe8f5));
  creature(c, 1, 74, 92, false, false, false, 1, 1); c.oval(118, 96, 9, 8, WHITE); c.oval(118, 82, 6, 6, WHITE); c.rect(115, 81, 1, 2, INK); c.rect(120, 81, 1, 2, INK); c.rect(117, 84, 4, 1, C(0xff9a3c));
  c.rect(172, 18, 34, 38, C(0xf0b0b8)); c.rect(174, 20, 30, 34, C(0xfff4dc)); heart(c, 189, 36); for (int i = 0; i < 4; i++) c.rect(168, 70 + i * 11, 40, 1, C(0xb8c0d0));
  out("../mock2/c-postcard");
  g = at(1, 360); scene(g, 17);                                                                                     // d: the robot comes over
  c.rect(151, 98, 30, 14, C(0xe8ebf2)); c.rect(155, 94, 22, 5, C(0xb8c0d0)); c.rect(146, 66, 40, 28, C(0xe8ebf2)); c.rect(149, 69, 34, 22, INK);
  c.oval(158, 78, 2, 2, WHITE); c.oval(174, 78, 2, 2, WHITE); c.rect(163, 85, 6, 1, WHITE); c.rect(155, 112, 6, 3, C(0x59627a)); c.rect(171, 112, 6, 3, C(0x59627a));
  heart(c, 142, 60);
  out("../mock2/d-stackchan");
}
