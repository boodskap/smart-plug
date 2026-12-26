// Settings built into the smart plug. The parts marked SAME must match the receiver's config.h.
// The same program goes on every sensor: what differs from unit to unit (the link, the LoRaWAN
// keys and so on) is set over USB or by radio, and kept on the sensor.
#pragma once
#include <Arduino.h>
#include <stdint.h>

#include "sensor_link.h"

// SAME: the key that every sensor starts with. It is public, so anybody could pose as your sensor with it.
// You need not change it here: give each sensor the key of your home over USB, which the receiver shows
// under "Add a sensor" on its page. For many units it can be quicker to put your own 16 numbers here.
constexpr uint8_t LINK_KEY[16] = {0x31, 0x9C, 0x47, 0xE0, 0x5B, 0x12, 0xAA, 0x6D,
                                  0x84, 0x3F, 0xC1, 0x70, 0x2E, 0xD9, 0x56, 0x0B};
// SAME: radio settings for the home receiver, inside India's licence-exempt 865-868 MHz band.
constexpr uint32_t LORA_HZ = 865402500;
constexpr uint32_t LORA_BANDWIDTH_HZ = 125000;
constexpr uint8_t LORA_SPREADING = 9;
constexpr uint8_t LORA_CODING = 7;
constexpr uint8_t LORA_SYNC = 0x12;
constexpr uint16_t LORA_PREAMBLE = 12;

constexpr uint32_t ANSWER_WAIT_MS = 1200;  // how long to listen for the receiver's answer

constexpr int8_t POWER_START_DBM = 14;
constexpr int8_t POWER_MIN_DBM = 2;
constexpr int8_t POWER_MAX_DBM = 20;

// LoRaWAN region: IN865, EU868, US915, AU915, AS923, AS923_2, AS923_3, AS923_4, KR920 or CN470.
// US915 and AU915 usually need sub-band 2, CN470 sub-band 1, the others 0.
#define LORAWAN_REGION IN865
constexpr uint8_t LORAWAN_SUB_BAND = 0;
constexpr uint8_t LORAWAN_PORT = 1;
// The Things Network allows 30 s of sending a day, which is 1250 ms an hour.
constexpr uint32_t LORAWAN_AIRTIME_MS_PER_HOUR = 1250;

// What this product is, and its settings with their first values. They can be changed on the
// receiver's web page, from the LoRaWAN gateway and over USB. Codes are in sensor_link.h.
constexpr sensorlink::ProductCode PRODUCT = sensorlink::kPlugProduct;
constexpr const char* PRODUCT_NAME = "Smart plug";
static const sensorlink::Item PRODUCT_SETTINGS[] = {
    {sensorlink::kSwitchOn, 0},         // always 0 after a start, whatever was kept
    {sensorlink::kMaxRunMin, 720},      // off after this many minutes
    {sensorlink::kPeriodS, 60},         // orders come with the answer to a report, so report often
    {sensorlink::kMainsVolts, 230},     // assumed, for the power estimate
    {sensorlink::kClamp1Percent, 100},  // power factor of the load, for the power estimate
};
#define SLEEP_STEP_MS 250  // look for news to report four times a second

// The clamp: SCT-013-005, which gives 1 V at 5 A and has its load resistor inside.
constexpr float CLAMP_AMPS = 5;
constexpr float SMALLEST_MILLIAMPS = 40;  // less than this, about 9 W, counts as nothing
constexpr int CLAMP_SAMPLES = 102;        // at 1024 a second: five waves of 50 Hz

// Switches off when more than this flows for OVERLOAD_MS. It only spares the relay. The breaker in
// the mains enclosure is what protects the wires, and it must stay.
constexpr float MOST_MILLIAMPS = 2300;  // the load may take 2 A, and the clamp is not exact
constexpr uint32_t OVERLOAD_MS = 2000;

// Switched on by radio, and then no answer from the home receiver for this long: off.
constexpr uint32_t LOST_CONTACT_MS = 15 * 60000UL;

// Battery limits for a 3.7 V lithium cell. The battery only keeps the radio going.
constexpr uint16_t BATTERY_SAVE_MV = 3550;    // below this, report seldom
constexpr uint16_t BATTERY_STOP_MV = 3300;    // below this, stop reporting until it is charged
constexpr uint16_t BATTERY_SAVE_PERIOD_S = 3600;
