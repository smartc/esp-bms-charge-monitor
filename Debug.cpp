// Debug.cpp
#include "Debug.h"

#define DEBUG 1

namespace Debug {
  void print(const String& msg) {
    if (DEBUG) {
      Serial.print(msg);
    }
  }

  void println(const String& msg) {
    if (DEBUG) {
      Serial.println(msg);
    }
  }
}
