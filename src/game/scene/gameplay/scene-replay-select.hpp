#pragma once
#include "game/scene/scene.hpp"

// выбор реплея
class Scene_replay_select final: public Scene {
  struct Impl;
  Unique<Impl> impl {};

public:
  staticx Cstr NAME = "Scene_replay_select";

  Scene_replay_select();
  ~Scene_replay_select();
  void update(const Delta_time dt) override;
  void draw(Image& dst) const override;
  inline Str name() const override { return NAME; }
};
