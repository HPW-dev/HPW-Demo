#pragma once
#include "game/scene/scene.hpp"


class Menu_text_item;

// меню настроек графики
class Scene_graphic final: public Scene {
  nocopy(Scene_graphic);
  struct Impl;
  Unique<Impl> _impl {};

public:
  staticx Cstr NAME = "graphic";

  Scene_graphic();
  ~Scene_graphic();
  void update(const Delta_time dt) override;
  void draw(Image& dst) const override;
  inline Str name() const override { return NAME; }
};

// устанавлиевает выскоие настройки графики
void set_high_quality();
// сброс всех настроек графики (+ сохранение в конфиг)
void reset_graphic();
// пункт меню для выбора .dll/.so плагинов графики
Shared<Menu_text_item> get_shared_plugin_item();
