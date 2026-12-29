#pragma once
// Pick-up: it lay still for a while, then moved. Constant shaking, as in a pocket, does not count.
struct Rest { float x = 0, y = 0, z = 0; int still = -1; };
bool picked_up(Rest &r, float x, float y, float z);  // one sample, in g, every 0.5 s
int battery_percent(int millivolts);
struct Supply { int peak = 0; };
bool plugged(Supply &s, bool line, int millivolts);  // line: something holds the serial line up; not proof on its own
