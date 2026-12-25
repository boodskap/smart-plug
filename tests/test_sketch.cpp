// Runs the sketch itself against a pretend load, charger, button, receiver and flash: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "smart_plug.ino"

uint32_t fakeMs = 0;
FakePower fakePower = {1};
FakeConverter fakeConverter = {0};
FakeWatchdog fakeWatchdog = {};
FakeScheduler Scheduler;
Settings settings, flash;
bool describeNext = true;
uint16_t silentUplinks = 0;
FakeLorawan lorawan = {true};
uint64_t fakeFile = 0;

static float loadAmps = 0;      // what the load takes when it has power
static int brokenReads = 4095;
static bool welded = false, clampOk = true, pressed = false, coil = false;
void digitalWrite(uint8_t pin, uint8_t level) { if (pin == PIN_COIL) coil = level == HIGH; }
int digitalRead(uint8_t) { return pressed ? LOW : HIGH; }
static bool charger() { return fakePower.USBREGSTATUS & 1; }
static bool lamp() { return welded || (coil && charger()); }  // the coil's supply comes from the charger
int analogRead(uint8_t) {
  if (!clampOk) return brokenReads;
  const double amps = lamp() ? loadAmps * sqrt(2.0) * sin(2 * M_PI * 50 * fakeMs / 1024.0) : 0;
  const double mv = 1500 + amps / 5 * 1000 + rand() % 3 - 1;
  return static_cast<int>(fmin(fmax(mv / 3000 * 4096, 0), 4095));
}

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

// A receiver that does what firmware/receiver does: sends the wanted setting until it is confirmed,
// and gives up after five tries.
static bool wanted = false, listening = true, gaveUp = false;
static int32_t wantedValue = 0, sentTimes = 0, shown = -1;
static void ask(int32_t on) { wanted = true; wantedValue = on; sentTimes = 0; gaveUp = false; }

static std::vector<sensorlink::Report> heard;
static uint32_t lastRound = 0;
static bool soon = false;
static void round() {
  sensorlink::Report r;
  measure(r, 25);
  CHECK(r.values.list[0].code == sensorlink::kSwitchedOn);
  soon = false;
  if (listening) {
    heard.push_back(r);
    if (describeNext) {
      shown = setting(sensorlink::kSwitchOn);
      CHECK(shown == r.values.get(sensorlink::kSwitchedOn, 9));  // the page never shows something else
      if (wanted && shown == wantedValue) wanted = false;
      if (wanted && sentTimes >= 5) wanted = false, gaveUp = true;
    }
    describeNext = false;
    if (wanted) {
      sentTimes++;
      describeNext = true;
      if (setting(sensorlink::kSwitchOn) != wantedValue) {
        settings.product.change(sensorlink::kSwitchOn, wantedValue);
        saveSettings(settings);
        soon = true;
      }
    }
  }
  reported(listening);
  lastRound = millis();
}
static void run(uint32_t ms) {
  const uint32_t start = millis();
  static uint32_t askedAt = 0;
  while (millis() - start < ms) {
    switchTask();
    if (millis() - askedAt < 250) continue;
    askedAt = millis();
    const uint32_t since = millis() - lastRound;
    if ((reportNow() && since >= 5000) || since >= (soon ? 10000u : setting(sensorlink::kPeriodS) * 1000u)) round();
  }
}
static int32_t last(uint8_t code) { return heard.empty() ? -1 : heard.back().values.get(code, -1); }
static void press() { pressed = true; run(300); pressed = false; run(100); }

void beginNode() {
  prepareSensor();
  settings = flash;
  describeNext = true;
}
static void restart() {
  relay = load::Switch();
  contact = plug::StuckRelay();
  told = measured = {};
  everTold = false;
  energyUj = savedUj = 0;
  setup();
}

int main() {
  for (const sensorlink::Item& item : PRODUCT_SETTINGS) flash.product.add(item.code, item.value);
  loadAmps = 0.5;

  // Starts off, and an order is obeyed within about a minute
  restart();
  CHECK(!coil);
  run(20000);
  CHECK(!lamp() && last(sensorlink::kSwitchedOn) == 0 && last(sensorlink::kSensorFault) == 0);
  ask(1);
  run(65000);
  CHECK(lamp());
  run(15000);
  CHECK(last(sensorlink::kSwitchedOn) == 1 && !wanted && shown == 1);
  CHECK(labs(last(sensorlink::kPower) - 1150) < 20);  // 115 W
  run(3600000);
  CHECK(lamp() && labs(last(sensorlink::kEnergy) - 117) <= 3);
  ask(0);
  run(75000);
  CHECK(!lamp() && shown == 0 && last(sensorlink::kPower) == 0);

  // The button works at once, both ways, and the receiver is told
  press();
  CHECK(lamp());
  run(6000);
  CHECK(last(sensorlink::kSwitchedOn) == 1 && shown == 1);
  press();
  CHECK(!lamp());
  run(6000);
  CHECK(shown == 0);
  pressed = true; run(5000);  // held down: one press
  CHECK(lamp());
  pressed = false; run(1000);
  CHECK(lamp());

  // A power cut: off, and it stays off when the power is back
  run(6000);
  fakePower.USBREGSTATUS = 0;
  run(8000);
  CHECK(!coil && last(sensorlink::kMainsOn) == 0 && shown == 0);
  press();  // nothing to switch
  fakePower.USBREGSTATUS = 1;
  run(600000);
  CHECK(!lamp() && last(sensorlink::kMainsOn) == 1);
  ask(1); run(75000);
  CHECK(lamp());

  // Restarted while on: off, whatever the flash says
  CHECK(flash.product.get(sensorlink::kSwitchOn, 0) == 1);
  restart();
  CHECK(!coil && flash.product.get(sensorlink::kSwitchOn, 9) == 0);
  run(600000);
  CHECK(!lamp());

  // An order that waited while the unit was away is refused, and a new one is obeyed
  ask(1);
  restart();
  run(300000);
  CHECK(!lamp() && gaveUp && !wanted && shown == 0);
  run(130000);
  ask(1); run(75000);
  CHECK(lamp());
  // The same when only the power was away
  ask(0); run(75000);
  fakePower.USBREGSTATUS = 0; run(6000);
  ask(1); run(100000);
  fakePower.USBREGSTATUS = 1; run(400000);
  CHECK(!lamp() && gaveUp);
  run(70000);

  // Switched off by hand while the order to switch on is still not confirmed: stays off
  ask(1);
  for (int i = 0; i < 700 && !lamp(); i++) run(100);
  CHECK(lamp() && wanted);
  press();
  run(400000);
  CHECK(!lamp());

  // No receiver: the button still works, and an order is not obeyed twice
  listening = false;
  press(); run(300000);
  CHECK(lamp());
  press();
  CHECK(!lamp());
  listening = true;
  run(700000);

  // Switched on from afar and then out of touch: off after a quarter of an hour. By hand: stays on.
  ask(1); run(75000);
  CHECK(lamp());
  listening = false;
  run(14 * 60000);
  CHECK(lamp());
  run(2 * 60000);
  CHECK(!lamp());
  press(); run(40 * 60000);
  CHECK(lamp());
  listening = true;
  // On for as long as it may be: off
  settings.product.change(sensorlink::kMaxRunMin, 60);
  run(19 * 60000);
  CHECK(lamp());
  run(2 * 60000);
  CHECK(!lamp() && shown == 0);
  settings.product.change(sensorlink::kMaxRunMin, 720);
  run(130000);

  // LoRaWAN: a report that was sent but not answered does not make an old order a new one
  settings.link = kLorawan;
  restart(); settings.link = kLorawan; run(3000);
  silentUplinks = 5; round();
  CHECK(silentUplinks == 24 && !relay.ready());   // asked for an answer, none came
  silentUplinks = 25; round();
  CHECK(!relay.ready());
  sensorlink::Report r1;
  measure(r1, 25); silentUplinks = 1; reported(true);  // answered, with no order
  CHECK(relay.ready());
  measure(r1, 25); settings.product.change(sensorlink::kSwitchOn, 1); silentUplinks = 1; reported(true);
  run(100);
  CHECK(lamp());
  settings.link = kHomeReceiver; press(); run(130000);

  // Too much current: off after about two seconds, told as an alarm, and it stays off
  loadAmps = 2.6f;
  press();
  CHECK(lamp());
  run(1500);
  CHECK(lamp());
  run(2500);
  CHECK(!lamp());
  run(6000);
  CHECK(last(sensorlink::kAlarm) == 1 && shown == 0);
  run(300000);
  CHECK(!lamp() && last(sensorlink::kAlarm) == 1);
  press();  // takes note
  CHECK(!lamp());
  run(6000);
  CHECK(last(sensorlink::kAlarm) == 0);
  // A short rush of current when a load starts is let through
  press(); run(700);
  loadAmps = 0.4; run(60000);
  CHECK(lamp() && last(sensorlink::kAlarm) == 0);

  // The contact has welded: the coil is off but current flows
  welded = true;
  press(); run(12000);
  CHECK(!coil && last(sensorlink::kSensorFault) == 1 && last(sensorlink::kSwitchedOn) == 0 && last(sensorlink::kPower) > 800);
  welded = false; run(12000);
  CHECK(last(sensorlink::kSensorFault) == 0);

  // The measuring circuit is broken: told, and no made-up power
  clampOk = false; run(12000);
  CHECK(last(sensorlink::kSensorFault) == 1 && last(sensorlink::kPower) == -1);
  clampOk = true; run(12000);
  CHECK(last(sensorlink::kSensorFault) == 0);
  // It can't see an overload then, so it does not stay on. The 1 Mohm pulls a broken lead to 0 V.
  // With the radio board's 10 kohm to 3V3 still on D0 (its pin was not cut), D0 sits near 3 V with
  // the clamp and at 3.27 V, which is over the converter's range, without it.
  for (int reads : {0, static_cast<int>(3000 / 3300.0 * 4096), 4095}) {
    brokenReads = reads;
    press(); run(500);
    CHECK(lamp());
    clampOk = false; run(12000);
    CHECK(!coil && last(sensorlink::kAlarm) == 1 && last(sensorlink::kSensorFault) == 1 && last(sensorlink::kPower) == -1);
    press(); press(); run(12000);
    CHECK(!coil && last(sensorlink::kAlarm) == 1 && last(sensorlink::kSensorFault) == 1);
    clampOk = true;
    press(); run(12000);
    CHECK(!coil && last(sensorlink::kAlarm) == 0 && last(sensorlink::kSensorFault) == 0);
  }

  // Small loads: 5 W counts as nothing, 12 W does not
  press();
  loadAmps = 5 / 230.0f; run(70000);
  CHECK(last(sensorlink::kPower) == 0);
  loadAmps = 12 / 230.0f; run(70000);
  CHECK(labs(last(sensorlink::kPower) - 120) < 12);
  loadAmps = 2; run(70000);
  CHECK(lamp() && labs(last(sensorlink::kPower) - 4600) < 60);

  // The energy outlives a restart
  const int32_t before = last(sensorlink::kEnergy);
  beforeRestart();
  CHECK(!coil);
  restart(); run(10000);
  CHECK(before > 0 && last(sensorlink::kEnergy) >= before);

  // With an empty pack, sensor_node.h waits an hour. The charger makes it report on time.
  roundAt = millis();
  run(1000);
  CHECK(!reportNow());
  fakeMs += 60000;
  CHECK(reportNow());

  // The clock starts again at 0 after 49.7 days
  fakeMs = 0xFFFFFFFFu - 30000; lastRound = roundAt = savedAt = fakeMs;
  loadAmps = 0.5; run(20000);
  press();
  if (!lamp()) press();
  run(120000);
  CHECK(lamp() && labs(last(sensorlink::kPower) - 1150) < 20);

  std::printf(failures ? "%d checks failed\n" : "Sketch: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
