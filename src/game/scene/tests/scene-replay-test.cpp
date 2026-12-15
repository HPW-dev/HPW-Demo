#include "pch.hpp"
#include "scene-replay-test.hpp"

#include "game/scene/scene-mgr.hpp"
#include "game/util/vec-helper.hpp"
#include "game/util/message.hpp"
#include "game/replay/replay.hpp"
#include "game/vvcard/vvcard.hpp"
#include "game/core/canvas.hpp"
#include "game/input/keys.hpp"


/* простой тест - игрок в виде крестика бегает
по экрану и может вставать на мишени. */
struct Simulation {
  Vec player;
  Vector<Vec> targets;
  Image path;

  void restart() {
    path.init(graphic::canvas.X, graphic::canvas.Y, Pal8::black);
    cfor (_, 4)
      targets.push_back(rnd_screen_pos_safe());
    player = get_screen_center();
  }

  void update(Delta_time dt) {
    const auto speed = 1.0_pps;
    if (is_pressed(hpw::keycode::left))  player.x -= speed * dt;
    if (is_pressed(hpw::keycode::right)) player.x += speed * dt;
    if (is_pressed(hpw::keycode::up))    player.y -= speed * dt;
    if (is_pressed(hpw::keycode::down))  player.y += speed * dt;
    path.set(player.x, player.y, Pal8::red, {});
  }

  void draw(vvcard::Layer layer) const {
    vvcard::add(vvcard::cmd::fast_blit{.img=&path, .bf=&blend_max}, layer-1);

    for (crauto target: targets)
      vvcard::add(vvcard::cmd::text{.txt=U"X", .pos=target}, layer);
    
    vvcard::add( vvcard::cmd::text {
      .txt=U"pos " + utf8_to_32(to_str(player)),
      .pos=player + Vec(-50, 30),
    }, layer );
    vvcard::add(vvcard::cmd::text{.txt=U"#", .pos=player}, layer);
  }
}; // Simulation

struct Scene_replay_test::Impl {
  Simulation sim;

  Impl() {
    sim.restart();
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
    sim.update(dt);
  }

  cr<utf32> state_name() const {
    static const std::unordered_map<replay::state, utf32> table {
      {replay::state::idle,      U"idle"},
      {replay::state::playing,   U"playing"},
      {replay::state::recording, U"recording"},
    };
    return table.at(replay::current_state());
  }

  void draw(Image& dst) const {
    vvcard::add(vvcard::cmd::fill{Pal8(18)}, vvcard::LAYER_LOWER);
    sim.draw(vvcard::LAYER_DEFAULT);
    vvcard::add(vvcard::cmd::text{
      .txt=U"Replay state: " + state_name(),
      .pos={10,10},
      .rect_color=Pal8::black
    }, vvcard::LAYER_HIGHER);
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
