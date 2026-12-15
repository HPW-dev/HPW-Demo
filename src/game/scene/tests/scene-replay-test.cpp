#include "pch.hpp"
#include "scene-replay-test.hpp"

#include "game/scene/scene-mgr.hpp"
#include "game/util/vec-helper.hpp"
#include "game/util/message.hpp"
#include "game/replay/replay.hpp"
#include "game/vvcard/vvcard.hpp"
#include "game/core/canvas.hpp"
#include "game/input/keys.hpp"


struct Scene_replay_test::Impl {

  Impl() {
    print_inputs();
  }

  void print_inputs() {
    message::add (
      U"Управление:\n"
      U"  " + get_key_name(hpw::keycode::shoot) + U" - старт записи\n"
      U"  " + get_key_name(hpw::keycode::bomb)  + U" - стоп записи\n"
      U"  " + get_key_name(hpw::keycode::focus) + U" - запуск реплея\n"
    );
  }

  void update(const Delta_time dt) {
    if (is_pressed_once(hpw::keycode::shoot))  replay_record();
    if (is_pressed_once(hpw::keycode::bomb))   replay_stop();
    if (is_pressed_once(hpw::keycode::focus))  replay_play();
    if (is_pressed_once(hpw::keycode::escape)) scene_mgr::back();
    // TODO
  }

  cr<utf32> state_name() const {
    static const std::unordered_map<replay::state, utf32> table {
      {replay::state::idle, U"idle"},
      {replay::state::playing, U"playing"},
      {replay::state::recording, U"recording"},
    };
    return table.at(replay::current_state());
  }

  void draw(Image& dst) const {
    vvcard::add(vvcard::cmd::fill{Pal8(18)}, vvcard::LAYER_LOWER);
    vvcard::add(vvcard::cmd::text{
      .txt=U"Replay state: " + state_name(), .pos={10,10}}, vvcard::LAYER_HIGHER);
    vvcard::flush(dst);
  }

  void replay_record() {
    message::add(U"Запись...");
    // TODO
  }

  void replay_stop() {
    message::add(U"Запись завершена.");
    // TODO
  }

  void replay_play() {
    message::add(U"Запуск реплея");
    // TODO
  }
}; // Impl

MAKE_SCENE_CLASS_IMPL(Scene_replay_test)
