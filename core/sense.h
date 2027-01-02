#pragma once
// Pick-up: it lay still for a while, then moved. Constant shaking, as in a pocket, does not count.
struct Rest { float x = 0, y = 0, z = 0; int still = -1; };
bool picked_up(Rest &r, float x, float y, float z);  // one sample, in g, every 0.5 s
// On and on with hard knocks: a pocket or a bag. One sample, in g, each picture.
struct Pocket { float x = 0, y = 0, z = 0, busy = 0, calm = 0; int knocks = 0; bool hard = false; };
bool pocketed(Pocket &p, float x, float y, float z, float dt);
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

// Screen policy. On battery it goes off after sleep_set seconds untouched ("Sleeps after"), sooner when low.
struct Power { bool dim; int fps; int sleep_sec; bool dock = false; };
Power power_policy(int battery, bool on_usb, float idle_sec, int sleep_set);

// Blow & clap detector from short 16-bit PCM blocks (M5StickC Plus2 PDM mic).
struct Mic { float avg = 400.f; float blow_s = 0.f; float cool = 0.f; };
enum class MicEvent : unsigned char { None, Clap, Blow };
MicEvent mic_detect(Mic &m, const short *pcm, int count, float dt);

// Sprint 28.1: Face-down stealth mode (screen facing down >= 0.8 s -> mute + screen off).
struct FaceDown { float held = 0.f; bool down = false; };
bool face_down(FaceDown &f, float ax, float ay, float az, float dt);

// Sprint 28.2: Wrist-flick fishing (forward cast, upward yank on bite).
struct Flick { float cool = 0.f; float prev_x = 0.f, prev_z = 0.f; bool init = false; };
enum class FlickEvent : unsigned char { None, Cast, Yank };
FlickEvent flick_detect(Flick &f, float ax, float ay, float az, float dt);

// Sprint 28.3: PDM mic music beat detector (returns 60..200 BPM on 3+ steady rhythmic peaks, else 0).
struct Beat { float avg = 500.f; float since = 9.f; float last_gap = 0.f; int hits = 0; float cool = 0.f; };
int beat_detect(Beat &b, const short *pcm, int count, float dt);
