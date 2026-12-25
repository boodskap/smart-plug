// Decides when a load may be on. It uses no Arduino code, so it can be tested on a computer.
//
// The rules: off after every start and after every loss of power, and only a new order switches on
// again. An order that is left over from before is refused. Whatever switches off here, by the
// button, by a power loss or by too much current, is not undone by an order that was already on
// its way.
#pragma once
#include <stdint.h>

namespace load {

// True once `is` has been true without a break for `ms`.
class Lasting {
 public:
  bool operator()(bool is, uint32_t now, uint32_t ms) {
    if (!is) return running_ = false;
    if (!running_) since_ = now;
    running_ = true;
    return now - since_ >= ms;
  }

 private:
  bool running_ = false;
  uint32_t since_ = 0;
};

class Switch {
 public:
  bool on() const { return on_; }
  // Switched off by too much current. Stays true until somebody switches on or presses the button.
  bool tripped() const { return tripped_; }
  // Whether an order to switch on would be obeyed
  bool ready() const { return power_ && ready_; }

  // The coil's supply, asked often.
  void power(bool there) {
    power_ = there;
    if (!there) offHere();
  }

  void button() {
    if (on_) {
      offHere();
    } else if (tripped_) {
      tripped_ = false;  // the first press only takes note of it
    } else if (power_) {
      on_ = true;
    }
  }

  void tooMuchCurrent() {
    offHere();
    tripped_ = true;
  }

  // An order that came by radio. Returns whether it was obeyed.
  bool order(bool wantOn) {
    if (!wantOn) return on_ = false, true;
    if (on_) return true;
    if (!ready()) return false;
    tripped_ = false;
    return on_ = true;
  }

  // The other side answered and had no order to switch on, so the next one will be a new one.
  void quietAnswer() { ready_ = true; }

 private:
  void offHere() {
    on_ = false;
    ready_ = false;
  }

  bool on_ = false, power_ = false, ready_ = false, tripped_ = false;
};

}  // namespace load
