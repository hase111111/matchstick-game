//! @file fixed_update.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <algorithm>

#include "input/win32_input.hpp"

namespace sunny {

//! @class FixedUpdate
//! @brief 経過時間を蓄積し、1/60 秒刻みで入力を渡してゲームを更新する。
class FixedUpdate {
 public:
  static constexpr double kStepSeconds = 1.0 / 60.0;

  void Advance(double elapsed, HWND window, Win32Input& input, const auto& update) {
    // 長い停止のあとに固定更新が一度に集中しないよう、加算する経過時間に上限を設ける。
    constexpr double kMaxCatchUpSeconds = 0.25;
    accumulated_ += std::min(elapsed, kMaxCatchUpSeconds);
    while (accumulated_ >= kStepSeconds) {
      // 押下・解放は、同じフレームで固定更新が複数回走っても一度だけ渡す。
      update(input.Snapshot(window), kStepSeconds);
      input.ClearEdges();
      accumulated_ -= kStepSeconds;
    }
  }

  void Reset() { accumulated_ = 0; }

 private:
  double accumulated_ = 0;
};

}  // namespace sunny
