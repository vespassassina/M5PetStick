// He speaks in sweeps: every meaning has its own tune, every pet its own pitch.
#include "voice.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace {
struct Note { uint16_t from, to, ms; };  // from 0: a rest
constexpr Note EGG[] = {{700, 1100, 70}, {0, 0, 60}, {800, 1300, 70}, {0, 0, 60}, {900, 2600, 220}};
constexpr Note EAT[] = {{900, 500, 60}, {0, 0, 50}, {1000, 550, 60}, {0, 0, 50}, {1100, 600, 60}, {0, 0, 60}, {1300, 1900, 120}};
constexpr Note HAPPY[] = {{1300, 2000, 80}, {1600, 2400, 80}, {2000, 3000, 140}, {3000, 2600, 60}};
constexpr Note NO[] = {{900, 700, 130}, {0, 0, 50}, {750, 450, 220}};
constexpr Note HUNGRY[] = {{1100, 1700, 180}, {1700, 1200, 160}, {0, 0, 90}, {1100, 1900, 260}};   // m-weh?
constexpr Note TIRED[] = {{1000, 1500, 250}, {1500, 500, 600}};                                      // a yawn
constexpr Note BORED[] = {{1400, 1400, 50}, {1400, 900, 300}, {0, 0, 100}, {1200, 2200, 90}, {0, 0, 40}, {1200, 2200, 90}};
constexpr Note LONELY[] = {{1800, 1500, 260}, {0, 0, 120}, {1600, 1000, 420}};
constexpr Note CHAT[] = {{1300, 1700, 80}, {0, 0, 30}, {1800, 1400, 70}, {0, 0, 50}, {1500, 2100, 90}, {0, 0, 30}, {1900, 1600, 110}};
constexpr Note NIGHT[] = {{1600, 1300, 260}, {0, 0, 80}, {1300, 1000, 300}, {0, 0, 80}, {1000, 600, 480}};
constexpr Note HELLO[] = {{1200, 2300, 130}, {0, 0, 60}, {1500, 2700, 130}, {2700, 2000, 110}};
constexpr Note GIFT[] = {{1200, 1250, 80}, {1500, 1560, 80}, {1800, 1870, 80}, {2400, 2900, 260}};
constexpr Note DANCE[] = {{1200, 1500, 110}, {0, 0, 40}, {1500, 1800, 110}, {0, 0, 40}, {1800, 2200, 110}, {0, 0, 40}, {1500, 1800, 110}, {0, 0, 160},
                          {1200, 1500, 110}, {0, 0, 40}, {1800, 2200, 110}, {0, 0, 40}, {2200, 2800, 220}};
constexpr Note ASK[] = {{1300, 1300, 90}, {0, 0, 60}, {1300, 1300, 90}, {0, 0, 60}, {1500, 2400, 240}};  // this way or that?
constexpr Note BITE[] = {{900, 2400, 70}, {0, 0, 40}, {900, 2800, 80}, {0, 0, 40}, {900, 3200, 110}};  // now!
constexpr Note MAIL[] = {{2000, 2100, 60}, {0, 0, 50}, {2000, 2100, 60}, {0, 0, 70}, {1500, 2600, 200}};  // a bicycle bell, and he is curious
constexpr Note LAUNCH[] = {{250, 400, 400}, {400, 900, 700}, {900, 2400, 900}, {2400, 4200, 700}, {0, 0, 200}, {2600, 3400, 160}};  // up, up and away
constexpr Note SNAP[] = {{4200, 1800, 35}, {0, 0, 45}, {1800, 4200, 35}, {0, 0, 120}, {500, 760, 420}};  // click, and the paper comes out
constexpr Note BURP[] = {{420, 260, 90}, {300, 180, 160}, {240, 130, 180}, {0, 0, 200}, {1300, 1600, 90}};  // pardon
// Joy, dancing and purring come in several, and take turns.
constexpr Note HAPPY2[] = {{1500, 2600, 90}, {0, 0, 40}, {1500, 2600, 90}, {0, 0, 40}, {2200, 3400, 130}};                  // yay, yay
constexpr Note HAPPY3[] = {{2400, 1800, 70}, {1800, 2700, 100}, {0, 0, 50}, {2700, 3200, 60}, {3200, 2300, 140}};            // wheee
constexpr Note HAPPY4[] = {{1300, 1350, 60}, {0, 0, 30}, {1750, 1800, 60}, {0, 0, 30}, {2100, 2150, 60}, {0, 0, 30}, {2600, 3100, 110}};  // up the stairs
constexpr Note DANCE2[] = {{900, 900, 90}, {0, 0, 50}, {1800, 1800, 90}, {0, 0, 50}, {900, 900, 90}, {0, 0, 50}, {1800, 1800, 90}, {0, 0, 50},
                           {2000, 2600, 120}, {2600, 2000, 120}, {0, 0, 60}, {2400, 3000, 180}};                             // boom tish
constexpr Note DANCE3[] = {{1600, 2000, 140}, {2000, 1600, 140}, {0, 0, 60}, {1600, 2000, 140}, {2000, 1600, 140}, {0, 0, 60},
                           {1800, 1800, 70}, {0, 0, 40}, {2100, 2100, 70}, {0, 0, 40}, {2500, 3200, 200}};                   // swing
constexpr Note PURR[] = {{650, 850, 70}, {850, 650, 70}, {650, 850, 70}, {850, 650, 70}, {650, 900, 70}, {900, 700, 70}, {0, 0, 60}, {1200, 1900, 140}};
constexpr Note PURR2[] = {{1900, 2100, 120}, {2100, 1500, 220}, {0, 0, 70}, {700, 950, 80}, {950, 700, 80}, {700, 1000, 80}, {1000, 750, 120}};  // aww
constexpr Note LALA[] = {{1568, 1568, 180}, {0, 0, 40}, {1760, 1760, 180}, {0, 0, 40}, {1976, 1976, 180}, {0, 0, 40}, {1760, 1760, 180}, {0, 0, 80},
                         {2349, 2349, 200}, {2349, 2260, 80}, {2349, 2440, 80}, {2349, 2260, 80}, {2349, 2440, 80}};         // la la la laaa, held and wobbling
constexpr Note YIP[] = {{1100, 2900, 55}, {0, 0, 70}, {1300, 3400, 75}};                                                     // yip yip!
constexpr Note PROUD[] = {{1047, 1047, 90}, {0, 0, 40}, {1047, 1047, 90}, {0, 0, 40}, {1319, 1319, 90}, {0, 0, 40}, {1568, 1568, 150}, {0, 0, 60},
                          {1319, 1319, 80}, {1568, 2093, 260}};                                                              // ta-daa
struct Tune { const Note *n; int count; };
#define TUNE(x) {x, int(std::size(x))}
constexpr Tune TUNES[] = {{nullptr, 0}, TUNE(EGG), TUNE(EAT), TUNE(HAPPY), TUNE(NO), TUNE(HUNGRY), TUNE(TIRED), TUNE(BORED),
                          TUNE(LONELY), TUNE(CHAT), TUNE(NIGHT), TUNE(HELLO), TUNE(GIFT), TUNE(DANCE), TUNE(ASK), TUNE(BITE), TUNE(MAIL), TUNE(LAUNCH), TUNE(SNAP), TUNE(BURP),
                          TUNE(HAPPY2), TUNE(HAPPY3), TUNE(HAPPY4), TUNE(DANCE2), TUNE(DANCE3), TUNE(PURR), TUNE(PURR2), TUNE(LALA), TUNE(YIP), TUNE(PROUD)};
#undef TUNE
static_assert(std::size(TUNES) == size_t(Sound::Count), "a tune for every sound");
constexpr float PITCH[SPECIES] = {1, .72f, 1.3f, 1.12f, .8f, .92f, 1.5f, 1.2f};
}  // namespace

float voice_length(Sound s) {
  int ms = 0;
  for (int i = 0; i < TUNES[int(s)].count; i++) ms += TUNES[int(s)].n[i].ms;
  return ms / 1000.f;
}

int voice(Sound s, int species, uint32_t seed, float t, uint32_t own) {
  const Tune &u = TUNES[int(s)];
  float ms = t * 1000;
  if (ms < 0) return 0;
  for (int i = 0; i < u.count; ms -= u.n[i++].ms) {
    const Note &n = u.n[i];
    if (ms >= n.ms) continue;
    if (!n.from) return 0;
    // the seed: never quite the same twice, and small talk is a new sentence each time
    const uint32_t h = seed ? (seed * 2654435761u + i * 40503u) >> 16 & 255 : 128;
    const float vary = 1 + (int(h) - 128) / (s == Sound::Chat ? 350.f : 2500.f);
    const float hz = n.from + (n.to - n.from) * ms / n.ms;
    float mine = 1;  // higher or lower than others of his kind, and each note a little his way
    if (own && s != Sound::Snap && s != Sound::Launch)
      mine = (.88f + dice(own, 1) % 25 / 100.f) * (.94f + dice(own, 100 + int(s) * 32 + i) % 13 / 100.f);
    return std::clamp(int(hz * vary * mine * PITCH[species % SPECIES]), 200, 6000);
  }
  return 0;
}
