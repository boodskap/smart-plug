// Smart plug: Seeed XIAO nRF52840 + Wio-SX1262, a relay module and a current clamp in a separate,
// bought mains enclosure, a push button, and a light.
//
// UNCERTIFIED PROOF OF CONCEPT. Mains voltage never comes near this board: it only feeds the
// relay's 5 V coil and reads a clamp that sits around an insulated wire.
//
// The switch has a task of its own, so the button and the overload watch also work while the radio
// is busy. Radio, LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include "converter.h"
#include "locked.h"
#include "plug_power.h"
#include "sensor_node.h"
#include "switch_logic.h"

// D0's pin is cut, so that it does not reach the radio board, which has 10 kohm from D0 to 3V3.
constexpr uint8_t PIN_CLAMP = D0;
constexpr uint8_t PIN_COIL = D6;    // HIGH switches the relay on, through a transistor
constexpr uint8_t PIN_BUTTON = D7;  // to GND
constexpr const char* ENERGY_FILE = "/energy";
constexpr uint32_t ENERGY_SAVE_MS = 3600000;  // at most this much is lost when all power goes

static_assert(MOST_MILLIAMPS <= 2500, "The relay is chosen for a load of 2 A");

// What the reports tell
struct News {
  bool on, tripped, fault, mainsOn;
  bool operator!=(const News& o) const { return on != o.on || tripped != o.tripped || fault != o.fault || mainsOn != o.mainsOn; }
};

// ---------- The switch's own task ----------

// Shared by both tasks. Touch it only inside locked().
load::Switch relay;
plug::StuckRelay contact;
plug::Current current = {true, 0};
uint64_t energyUj = 0;
bool mainsOn = false;
uint32_t onSince = 0, heardAt = 0;
bool onByRadio = false;

bool chargerGives5V() { return NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk; }

// The coil follows the switch and nothing else.
void driveCoil() { digitalWrite(PIN_COIL, relay.on() ? HIGH : LOW); }

// One tick is 1/50 s. A press counts when the button has been down for three of them.
void lookAtButton() {
  static uint8_t held = 0;
  if (digitalRead(PIN_BUTTON) != LOW) {
    held = 0;
    return;
  }
  if (held < 3 && ++held == 3) {
    locked([] {
      relay.button();
      onSince = millis();
      onByRadio = false;
    });
  }
}

// Five waves of the mains, at about 1000 samples a second.
void readClamp() {
  static load::Lasting tooMuch;
  static uint32_t lastAt = millis();
  plug::Rms rms;
  for (int i = 0; i < CLAMP_SAMPLES; i++) {
    rms.add(withConverter([] { return analogRead(PIN_CLAMP); }));
    delay(1);
  }
  const plug::Current now = plug::currentOf(rms, CLAMP_AMPS, SMALLEST_MILLIAMPS);
  const float watts = plug::estimatedWatts(now.milliamps, setting(sensorlink::kMainsVolts), setting(sensorlink::kClamp1Percent));
  const uint32_t at = millis();
  // A broken measuring circuit can't see an overload, so it counts as one.
  const bool trip = tooMuch(!now.valid || now.milliamps > MOST_MILLIAMPS, at, OVERLOAD_MS);
  locked([&] {
    current = now;
    energyUj += plug::microjoules(watts, at - lastAt);
    if (trip && relay.on()) relay.tooMuchCurrent();
    contact.look(relay.on(), now, at);
  });
  lastAt = at;
}

// Whether it has been on for as long as it may.
bool timeIsUp(uint32_t now) {
  int32_t minutes = setting(sensorlink::kMaxRunMin);
  if (!sensorlink::settingInRange(sensorlink::kMaxRunMin, minutes)) minutes = 1;
  if (now - onSince >= static_cast<uint32_t>(minutes) * 60000UL) return true;
  // Switched on from afar, and now nobody could switch it off from there. A LoRaWAN gateway answers
  // seldom, so this counts only for the home receiver.
  return onByRadio && settings.link == kHomeReceiver && now - onSince >= LOST_CONTACT_MS && now - heardAt >= LOST_CONTACT_MS;
}

void switchTick() {
  static uint8_t tick = 0;
  static load::Lasting powerLasts;
  const uint32_t at = millis();
  const bool charger = powerLasts(chargerGives5V(), at, 1000);
  locked([&] {
    mainsOn = charger;
    relay.power(charger);
    // Counts as a press, so that an order on its way does not undo it.
    if (relay.on() && timeIsUp(at)) relay.button();
  });
  lookAtButton();
  driveCoil();
  if (++tick >= 50) {  // once a second
    tick = 0;
    readClamp();
    driveCoil();
  }
}

// If this task ever stops, the chip starts again after two minutes, with the relay off. Uploading a
// new program has to fit into that time too, because the watchdog goes on through a restart by
// software.
void startWatchdog() {
  NRF_WDT->CONFIG = WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos;
  NRF_WDT->CRV = 120 * 32768 - 1;
  NRF_WDT->RREN = WDT_RREN_RR0_Msk;
  NRF_WDT->TASKS_START = 1;
}

void switchTask() {
  switchTick();
  NRF_WDT->RR[0] = WDT_RR_RR_Reload;
  delay(mainsOn ? 20 : 200);  // on the battery there is nothing to switch, so take it slowly
}

// ---------- What sensor_node.h asks for ----------

News measured = {}, told = {};
bool everTold = false;
uint32_t roundAt = 0;
uint64_t savedUj = 0;
uint32_t savedAt = 0;
bool wasInNetwork = false;

News latest() {
  return locked([] { return News{relay.on(), relay.tripped(), contact.stuck() || !current.valid, mainsOn}; });
}

void prepareSensor() {
  digitalWrite(PIN_COIL, LOW);
  pinMode(PIN_COIL, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  digitalWrite(PIN_CHARGING_CURRENT, LOW);  // charge the pack with 100 mA and not 50
  pinMode(PIN_CHARGING_CURRENT, OUTPUT);
}

void saveEnergy() {
  const uint64_t now = locked([] { return energyUj; });
  savedAt = millis();
  if (now / plug::kMicrojoulesPerWh == savedUj / plug::kMicrojoulesPerWh) return;  // spares the flash
  if (writeFile(ENERGY_FILE, &now, sizeof(now))) savedUj = now;
}

// Makes the setting say what the switch really does, so that the receiver shows the truth. It is
// written to flash as well, but never read as an order: every start is off.
void matchSetting(bool on) {
  if (setting(sensorlink::kSwitchOn) == on) return;
  settings.product.change(sensorlink::kSwitchOn, on);
  saveSettings(settings);
  describeNext = true;
}

// Asked several times a second while the unit waits.
bool reportNow() {
  const News now = latest();
  matchSetting(now.on);
  if (millis() - savedAt >= ENERGY_SAVE_MS) saveEnergy();
  if (!everTold || now != told) return true;
  // With the charger there is no reason to save the battery, so orders are fetched on time even
  // while an empty pack is filling.
  return now.mainsOn && settings.link == kHomeReceiver && millis() - roundAt >= setting(sensorlink::kPeriodS) * 1000UL;
}

void measure(sensorlink::Report& report, float) {
  measured = latest();
  matchSetting(measured.on);
  const plug::Current amps = locked([] { return current; });
  // A slow LoRaWAN link may leave out the last ones.
  report.values.add(sensorlink::kSwitchedOn, measured.on);
  report.values.add(sensorlink::kAlarm, measured.tripped);
  report.values.add(sensorlink::kSensorFault, measured.fault);
  if (amps.valid) report.values.add(sensorlink::kPower, lroundf(plug::estimatedWatts(amps.milliamps, setting(sensorlink::kMainsVolts), setting(sensorlink::kClamp1Percent)) * 10));
  report.values.add(sensorlink::kEnergy, static_cast<int32_t>(locked([] { return energyUj; }) / plug::kMicrojoulesPerWh));
  report.values.add(sensorlink::kMainsOn, measured.mainsOn);

  if (settings.link != kLorawan) return;
  // Until an answer has shown that no old order is waiting, ask the network for one each time.
  wasInNetwork = lorawan.isActivated();
  if (measured.mainsOn && !locked([] { return relay.ready(); })) silentUplinks += LINK_CHECK_EVERY - silentUplinks % LINK_CHECK_EVERY;
}

// By now an order that came with the answer is in the settings, and it differs from what was
// reported.
void reported(bool delivered) {
  roundAt = millis();
  if (!delivered) return;
  told = measured;
  everTold = true;
  // Over LoRaWAN "delivered" only means sent. After an answer the count of silent ones is 1.
  const bool answered = settings.link != kLorawan || (wasInNetwork && silentUplinks == 1);
  const bool wantOn = setting(sensorlink::kSwitchOn);
  locked([&] {
    if (answered) heardAt = roundAt;
    if (wantOn != measured.on) {
      const bool wasOn = relay.on();
      relay.order(wantOn);
      if (relay.on() && !wasOn) {
        onSince = roundAt;
        onByRadio = true;
      }
    }
    if (answered && (!wantOn || measured.on)) relay.quietAnswer();
  });
  matchSetting(latest().on);
}

void beforeRestart() {
  digitalWrite(PIN_COIL, LOW);
  saveEnergy();
}

void setup() {
  beginNode();
  matchSetting(false);
  uint64_t kept;
  if (readFile(ENERGY_FILE, &kept, sizeof(kept))) energyUj = savedUj = kept;
  startWatchdog();
  Scheduler.startLoop(switchTask, 1024, TASK_PRIO_NORMAL, "switch");
}

void loop() { runNode(); }
