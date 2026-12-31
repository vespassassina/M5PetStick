#pragma once
// Pick-up: it lay still for a while, then moved. Constant shaking, as in a pocket, does not count.
struct Rest { float x = 0, y = 0, z = 0; int still = -1; };
bool picked_up(Rest &r, float x, float y, float z);  // one sample, in g, every 0.5 s
int battery_percent(int millivolts);
struct Supply { int peak = 0; };
bool plugged(Supply &s, bool line, int millivolts);  // line: something holds the serial line up; not proof on its own

// Tilt. y: g along the screen, + when the left side is up. Gives -1..1, right is +.
// moved: a hand changed it. Left leaning for 20 s it counts as level: that is a stand.
struct Lean { float held = 0, at = 0; };
float lean(Lean &l, float y, float dt, bool &moved);

// Steps of the person carrying it, from the accelerometer in g. Gives the new steps.
// Four even ones in a row before any counts: a knock is not a walk.
struct Steps {
  float mean = 1, since = 9;
  int row = 0;
  bool armed = true;
};
int steps(Steps &s, float x, float y, float z, float dt);

// It speaks only to someone who is there: seconds since the last touch.
bool audible(float since);

// Battery-adaptive screen & sleep policy (USB vs battery >50%, 15..50%, <15%).
struct Power { bool dim; int fps; int sleep_sec; };
Power power_policy(int battery, bool on_usb, float idle_sec);

// Blow & clap detector from short 16-bit PCM blocks (M5StickC Plus2 PDM mic).
struct Mic { float avg = 400.f; float blow_s = 0.f; float cool = 0.f; };
enum class MicEvent : unsigned char { None, Clap, Blow };
MicEvent mic_detect(Mic &m, const short *pcm, int count, float dt);
