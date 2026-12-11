#pragma once
#include <functional>

#include "game/scene/scene.hpp"
#include "util/vector-types.hpp"
#include "engine/graphic/image/image.hpp"


class Sprite;

// фон загрузки
class Scene_loading final: public Scene {
  std::function<void ()> scene_maker {};
  mutable bool drawed {false};
  mutable int frames_needed {3}; // для предотвращения тёмного экрана при дабл-буфере
  bool used {false};
  int time_out {13};
  Image loading_screen;

public:
  staticx Cstr NAME = "loading";

  /** @brief
  * @param _scene_maker какую сцену запускать после загрузки.
  * @param cursed_bg юзать ли фоны глич-уровней */
  explicit Scene_loading(std::function<void ()>&& _scene_maker, bool cursed_bg=false);
  void update(const Delta_time dt) override;
  void draw(Image& dst) const override;
  inline Str name() const override { return NAME; }
};
