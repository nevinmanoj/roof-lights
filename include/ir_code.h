#pragma once
#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <vector>

// One recorded remote action. Entries are produced by the Reader project; paste them into codes.h.
//   - Simple protocols (NEC, Samsung, ...):  value + bits
//   - AC protocols (full-state frames):      bits + state bytes
//   - Unknown / forced raw:                  raw mark/space timings in µs, protocol = UNKNOWN
struct IrCode {
  const char *name;           // id used in URLs; prefix before first '_' = device group (fan, ac, ...)
  decode_type_t protocol;
  uint64_t value;
  uint16_t bits;
  std::vector<uint8_t> state;
  std::vector<uint16_t> raw;
};
