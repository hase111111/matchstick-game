//! @file i_game_base.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

namespace sunny {

class AudioContext;
class DrawContext;
class Input;
class ResourceLoader;

//! @brief エンジンが所有し、実行中に呼び出すゲーム処理。
class IGameBase {
 public:
  virtual ~IGameBase() = default;
  //! @brief ゲームを開始する。
  //! @param resources エンジンが所有し、ゲームインスタンスの破棄が完了するまで有効。
  //! @param audio この OnStart の呼び出し中だけ有効。
  virtual bool OnStart(ResourceLoader& resources, AudioContext& audio) = 0;
  //! @brief 固定時間刻みでゲームを更新する。
  //! @param resources OnStart に渡されたものと同じローダー。
  //! @param audio この OnUpdate の呼び出し中だけ有効。
  virtual void OnUpdate(const Input& input, double step_seconds, ResourceLoader& resources,
                        AudioContext& audio) = 0;
  //! @brief この呼び出し中に Draw で記録する。後の Draw は手前に重なる。
  //! @param draw この OnDraw の呼び出し中だけ有効。呼び出し後に備えて参照を保持しない。
  virtual void OnDraw(DrawContext& draw) = 0;
};

}  // namespace sunny
