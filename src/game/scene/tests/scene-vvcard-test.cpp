#include "pch.hpp"
#include "scene-vvcard-test.hpp"

#include "game/vvcard/vvcard.hpp"
#include "game/core/messages.hpp"
#include "game/core/scenes.hpp"
#include "game/core/canvas.hpp"
#include "game/input/keys.hpp"


struct Scene_vvcard_test::Impl {
  inline Impl() {
    print_inputs();
  }

  inline void print_inputs() {
    hpw::message_mgr->move(Message{ .text=
      U"Управление:\n"
      U"  " + get_key_name(hpw::keycode::left)  + U"/"
            + get_key_name(hpw::keycode::right) + U" - Алгоритм ресайза\n"
      U"  " + get_key_name(hpw::keycode::up)    + U"/"
            + get_key_name(hpw::keycode::down)  + U" - Увел./Умень. скорость зума\n",
      .bf = &blend_diff
    });
  }

  inline void update(const Delta_time dt) {
    /*if (is_pressed_once(hpw::keycode::left)) next_resizer(-1);
    if (is_pressed_once(hpw::keycode::right)) next_resizer(+1);
    if (is_pressed_once(hpw::keycode::up)) add_speed(+0.01);
    if (is_pressed_once(hpw::keycode::down)) add_speed(-0.01); */
    if (is_pressed_once(hpw::keycode::escape)) hpw::scene_mgr.back();
  }

  inline void draw(Image& dst) const {
    dst.fill({});
  }
}; // Impl

MAKE_SCENE_CLASS_IMPL(Scene_vvcard_test)
