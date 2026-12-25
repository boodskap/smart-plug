// Lets two tasks share values.
#pragma once
#include <Arduino.h>

// Runs work() while no other task can run. Keep it short.
template <typename Work>
auto locked(Work work) -> decltype(work()) {
  struct Lock {
    Lock() { taskENTER_CRITICAL(); }
    ~Lock() { taskEXIT_CRITICAL(); }
  } lock;
  return work();
}
