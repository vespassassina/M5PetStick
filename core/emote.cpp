#include "emote.h"
#include "draw.h"

void emote(Game &g, Emote e, const char *text) {
  if (e >= Emote::Count) e = Emote::None;
  int n = 0;
  for (; text && *text && n < SAYS; text++) if (*text >= 32 && *text <= 126) g.says[n++] = *text;
  g.says[n] = 0;
  g.emote = e;
  g.emote_t = e == Emote::None && !n ? 0 : e == Emote::Shades ? COOL : 2.6f;
  if (n > 0) g.speak_line = true;
}

struct Line { Emote e; const char *text; };
struct Lines { const Line *l; int n; };
#define LINES(X) {X, int(sizeof X / sizeof *X)}
static constexpr Line PETTED[] = {{Emote::Love, "again!"}, {Emote::Shades, "deal with it"}, {Emote::Laugh, "that tickles"}, {Emote::Love, "best human"}, {Emote::Music, "la la la"}, {Emote::Star, ""}};
static constexpr Line FOOD[] = {{Emote::Wow, "mine!"}, {Emote::Wow, "food!"}, {Emote::Star, "coming!"}};
static constexpr Line TOY[] = {{Emote::Wow, "got it!"}, {Emote::Idea, "watch me"}, {Emote::Laugh, ""}};
static constexpr Line FETCHED[] = {{Emote::Shades, "too easy"}, {Emote::Question, "again?"}, {Emote::Sweat, "phew"}};
static constexpr Line FED[] = {{Emote::Love, "yum"}, {Emote::Star, "tasty"}, {Emote::Love, ""}};
static constexpr Line SNACK[] = {{Emote::Sweat, "one more..."}, {Emote::Laugh, "for me?"}};
static constexpr Line FULL[] = {{Emote::Stuffed, "so full..."}, {Emote::Stuffed, "can't move"}};
static constexpr Line REFUSED[] = {{Emote::Stuffed, "no more"}, {Emote::Sweat, "I'll burst"}, {Emote::Angry, "nope"}};
static constexpr Line SHAKEN[] = {{Emote::Angry, "hey!"}, {Emote::Question, "earthquake?"}, {Emote::Wow, "whoa"}};
static constexpr Line BUMPED[] = {{Emote::Tear, "ouch"}, {Emote::Angry, "my nose!"}};
static constexpr Line LOSTFISH[] = {{Emote::Tear, "so close"}, {Emote::Angry, "my fish!"}, {Emote::Tear, ""}};
static constexpr Line HELLO[] = {{Emote::Love, "you're back"}, {Emote::Wow, "it's you!"}, {Emote::Shades, "hey you"}};
static constexpr Line LOVED[] = {{Emote::Love, "my favourite!"}, {Emote::Star, "the best!"}, {Emote::Love, ""}};
static constexpr Line YUCK[] = {{Emote::Stuffed, "yuck"}, {Emote::Sweat, "if I must"}, {Emote::Tear, "not that"}};
static constexpr Line MEH[] = {{Emote::Angry, "not that"}, {Emote::Sweat, "no thanks"}};
static constexpr Line GRUMP[] = {{Emote::Angry, "mmph"}, {Emote::Angry, "hmpf"}};
static constexpr Lines ALL[] = {LINES(PETTED), LINES(FOOD), LINES(TOY), LINES(FETCHED), LINES(FED), LINES(SNACK), LINES(FULL), LINES(REFUSED), LINES(SHAKEN), LINES(BUMPED), LINES(LOSTFISH), LINES(HELLO), LINES(LOVED), LINES(YUCK), LINES(MEH), LINES(GRUMP)};
static_assert(sizeof ALL / sizeof *ALL == int(Event::Count) && int(Event::Count) == EVENTS);

bool idle(const Game &g) {
  return !g.asleep && g.casts == 0 && g.lost <= 0 && g.haul_t <= 0 && g.hobby_t <= 0 && g.doing <= 0 && g.errand == Go::None && g.door <= 0 &&
         g.party <= 0 && g.dance <= 0 && g.aside == Aside::None && !g.work;
}
void react(Game &g, Event e) {
  g.news |= uint16_t(1u << int(e));
  const Lines &a = ALL[int(e)];
  uint8_t &k = g.line_of[int(e)];
  const uint32_t own = gene(g, Gene::Manners);
  const int bent = own ? int(dice(own, 10 + int(e)) % 97) : 0;  // each has his own way through the lines
  k = uint8_t((k + 1 + (int(g.t * 20) + bent) % (a.n - 1)) % a.n);  // the clock is his dice: the game's own stay as they fall
  if (a.l[k].e == Emote::Shades && !idle(g)) k = uint8_t((k + 1) % a.n);  // no hand free for them
  emote(g, a.l[k].e, a.l[k].text);
}

namespace draw {
void shades(Canvas &c, int x, int y, float t) {  // they come down from above, then a glint
  const float k = std::min(1.f, t / .7f);
  y -= std::lround((1 - k * k) * 44);
  c.rect(x - 11, y - 3, 23, 2, INK);
  for (int s : {-6, 6}) {
    c.rect(x + s - 4, y - 2, 9, 3, INK);
    c.rect(x + s - 3, y + 1, 7, 1, INK);
    c.rect(x + s - 2, y + 2, 5, 1, INK);
    for (int i = 0; i < 3; i++) c.rect(x + s - 2 + i, y + 1 - i, 1, 1, WHITE);
  }
  if (t > .8f && t < 1.5f) sparkle(c, x + 11, y - 4);
}
static void round(Canvas &c, int x, int y, uint16_t col) { c.oval(x, y, 8, 8, col); }
static void sign(Canvas &c, Emote e, int x, int y, float t) {  // 17x17 round its middle
  constexpr uint16_t SUN = C(0xffc928), SKY = C(0x3aa0e8), LEAF = C(0x8fc24a);
  const auto eyes = [&] { for (int s : {-3, 3}) c.rect(x + s - (s > 0 ? 0 : 1), y - 3, 2, 3, INK); };
  switch (e) {
    case Emote::Love: heart(c, x, y - 1 - (std::fmod(t, .6f) < .3f)); break;
    case Emote::Star:
      for (int i = 0; i < 9; i++) { const int w = i < 5 ? i / 2 : 8 - (i - 5) * 2; c.rect(x - w, y - 8 + i, w * 2 + 1, 1, SUN); }
      for (int i = 0; i < 7; i++) { const int out = 3 + i * 2 / 3, in = std::max(0, i - 2) + (i > 2); c.rect(x - out, y + 1 + i, out - in + 1, 1, SUN); c.rect(x + in, y + 1 + i, out - in + 1, 1, SUN); }
      break;
    case Emote::Shades: round(c, x, y, SUN); c.rect(x - 7, y - 3, 15, 1, INK); for (int s : {-4, 4}) c.rect(x + s - 2, y - 2, 5, 3, INK); c.rect(x - 2, y + 4, 6, 1, INK); break;
    case Emote::Laugh: round(c, x, y, SUN); for (int s : {-4, 4}) { c.rect(x + s - 1, y - 3, 3, 1, INK); c.rect(x + s - 2, y - 2, 1, 1, INK); c.rect(x + s + 2, y - 2, 1, 1, INK); } c.rect(x - 4, y + 1, 9, 2, INK); c.rect(x - 3, y + 3, 7, 2, RED); break;
    case Emote::Wow: c.rect(x - 2, y - 8, 5, 10, RED); c.rect(x - 1, y + 2, 3, 1, RED); c.rect(x - 2, y + 5, 5, 4, RED); break;
    case Emote::Angry: round(c, x, y, RED); eyes(); for (int s : {-1, 1}) for (int i = 0; i < 4; i++) c.rect(x + s * (2 + i), y - 4 - i / 2, 1, 2, INK); c.rect(x - 3, y + 3, 7, 1, INK); c.rect(x - 4, y + 4, 1, 1, INK); c.rect(x + 4, y + 4, 1, 1, INK); break;
    case Emote::Tear: round(c, x, y, SUN); eyes(); c.rect(x - 2, y + 3, 5, 1, INK); c.rect(x - 3, y + 4, 1, 1, INK); c.rect(x + 3, y + 4, 1, 1, INK); c.rect(x + 4, y + 1 + int(t * 6) % 5, 3, 4, SKY); break;
    case Emote::Sweat: for (int i = 0; i < 9; i++) c.rect(x - i / 2, y - 8 + i, i / 2 * 2 + 1, 1, SKY); c.oval(x, y + 3, 5, 5, SKY); c.rect(x - 3, y + 2, 2, 3, WHITE); break;
    case Emote::Music: note(c, x - 1, y + int(2 * std::sin(t * 8)), C(0x7a4fd0)); break;
    case Emote::Question: c.rect(x - 4, y - 8, 9, 3, SKY); c.rect(x + 2, y - 5, 3, 4, SKY); c.rect(x - 1, y - 1, 5, 3, SKY); c.rect(x - 1, y + 2, 3, 1, SKY); c.rect(x - 1, y + 5, 3, 3, SKY); break;
    case Emote::Idea: c.oval(x, y - 2, 6, 6, int(t * 4) % 4 ? SUN : C(0xfff0a0)); c.rect(x - 2, y + 4, 5, 3, STONE); c.rect(x - 1, y + 7, 3, 1, INK); break;
    case Emote::Stuffed: round(c, x, y, LEAF); eyes(); for (int i = 0; i < 9; i++) c.rect(x - 4 + i, y + 3 + (i / 2) % 2, 1, 1, INK); break;
    default: break;
  }
}
void says(Canvas &c, const Game &g, int x, int y) {  // x: his head, y: the top
  int n = 0;
  while (g.says[n]) n++;
  const bool pic = g.emote != Emote::None;
  const int w = 8 + pic * 23 + n * 12 - (n ? 2 : 0), h = 24;
  y = std::max(y, c.under + 1);
  int l = std::clamp(x - w / 2, 3, W - 3 - w);
  const int tail = std::clamp(x, l + 5, l + w - 8);
  const auto shape = [&](int d, uint16_t col) {
    c.rect(l + 2 - d, y - d, w - 4 + 2 * d, h + 2 * d, col);
    c.rect(l - d, y + 2 - d, w + 2 * d, h - 4 + 2 * d, col);
    for (int i = 0; i < 5; i++) c.rect(tail - 4 + i - d, y + h + i, 9 - 2 * i + 2 * d, 1 + d, col);
  };
  shape(1, C(0x59627a));
  shape(0, WHITE);
  if (pic) sign(c, g.emote, l + 14, y + 12, g.t);
  text(c, g.says, l + 5 + pic * 23, y + 5, INK);
}
}  // namespace draw
