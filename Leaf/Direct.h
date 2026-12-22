#pragma once
#include <stdint.h>

namespace Direct {
// This transport only starts after a physical hold without the Mac.
struct Request {
  char action[16];
  int value,sec,east,rise,set,weather,wind,temp;
  uint32_t epoch;
};
bool start();
void stop();
bool active();
const char* code();
bool changed();
bool receive(Request &req);
void reply(const char *json);
void selfTest();
} // namespace Direct
