#pragma once
#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
namespace svmale {
constexpr uint8_t SOF1 = 0xA5;
constexpr uint8_t SOF2 = 0x5A;
constexpr uint8_t VER = 1;
enum class Msg : uint8_t {
Heartbeat = 1,
Snapshot = 2,
Navigation = 3,
Wind = 4,
Environment = 5,
Tanks = 6,
Engine = 7,
Alarm = 8,
History = 9,
AckAlarm = 0x80,
SetTank = 0x81,
SetHours = 0x82,
RequestHistory = 0x83
};
#pragma pack(push, 1)
struct Header {
uint8_t a;
uint8_t b;
uint8_t v;
uint8_t t;
uint16_t seq;
uint16_t len;
};
#pragma pack(pop)
uint16_t crc16(const uint8_t* data, size_t length, uint16_t seed = 0xFFFF);
}
