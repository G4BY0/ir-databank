// SPDX-License-Identifier: MIT
// Copyright (c) 2023-2026 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
/***********************************************
 * \file
 * How the cursor moves through a list: one item per press, and whole pages while
 * UP or DOWN is held. No hardware in here, so the host tests can check it.
 ***********************************************/
#ifndef LISTNAV_H
#define LISTNAV_H

#include <cstddef>
#include <cstdint>

namespace ListNav {

constexpr uint32_t kDebounceMs = 25;   // a change shorter than this is contact bounce
constexpr uint32_t kHoldMs = 500;      // held this long, UP/DOWN starts jumping by pages
constexpr uint32_t kRepeatMs = 250;    // time between jumps while held

/*! \brief Where the cursor lands after moving `step` items up (-1) or down (+1).
    \note A single step wraps around the ends of the list; a bigger jump stops at them. */
inline size_t move(size_t index, size_t total, int direction, size_t step) {
  if (total == 0) return 0;
  if (step <= 1) {
    if (direction < 0) return index == 0 ? total - 1 : index - 1;
    return index + 1 >= total ? 0 : index + 1;
  }
  if (direction < 0) return index > step ? index - step : 0;
  return index + step < total ? index + step : total - 1;
}

/*! \brief Turns a held UP/DOWN button into moves. Call update() often (every ~10 ms). */
class Repeater {
 public:
  /*! \param direction -1 while UP is pressed, +1 while DOWN is, 0 for neither
      \param jump how many items a held button moves at once (a page)
      \returns how many items to move now: 1 on a press, `jump` while held, 0 otherwise */
  size_t update(int direction, uint32_t nowMs, size_t jump) {
    if (direction != raw_) {
      raw_ = direction;
      rawSince_ = nowMs;
    }
    if (raw_ != held_) {
      if (nowMs - rawSince_ < kDebounceMs) return 0;   // may still be bouncing
      held_ = raw_;
      heldSince_ = nowMs;
      lastJump_ = nowMs;
      return held_ == 0 ? 0 : 1;
    }
    if (held_ == 0 || nowMs - heldSince_ < kHoldMs || nowMs - lastJump_ < kRepeatMs) return 0;
    lastJump_ = nowMs;
    return jump;
  }

 private:
  int raw_ = 0;             // what the buttons read right now
  uint32_t rawSince_ = 0;
  int held_ = 0;            // what they read once debounced
  uint32_t heldSince_ = 0;
  uint32_t lastJump_ = 0;
};

};  // namespace ListNav

#endif  // LISTNAV_H
