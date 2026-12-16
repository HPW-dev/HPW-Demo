#include "pch.hpp"
#include "scene-replay-test.hpp"

#include "game/scene/scene-mgr.hpp"
#include "game/util/vec-helper.hpp"
#include "game/util/message.hpp"
#include "game/replay/replay.hpp"
#include "game/vvcard/vvcard.hpp"
#include "game/core/canvas.hpp"
#include "game/core/common.hpp"
#include "game/input/keys.hpp"


/* простой тест - игрок в виде крестика бегает
по экрану и может вставать на мишени. */
struct Simulation {
  Vector<Vec> targets;
  Vec player;
  Image path;

  void restart() {
    path.init(graphic::canvas.X, graphic::canvas.Y, Pal8::black);

    targets.clear();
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

  void draw(vvcard::Layer layer=vvcard::LAYER_DEFAULT) const {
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
  Delta_time gametime {};
  Str rep_path {};

  Impl() {
    restart();
    print_inputs();
    rep_path = hpw::cur_dir + hpw::replays_dir + "test.HPWRep";
  }

  void restart() {
    sim.restart();
    gametime = {};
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
    gametime += dt;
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
    sim.draw();
    vvcard::add(vvcard::cmd::text{
      .txt=U"Replay state: " + state_name() + U"\n"
         + U"Gametime: " + n2s<utf32>(gametime, 0) + U" Sec",
      .pos={15, 15},
      .rect_color=Pal8::black
    }, vvcard::LAYER_HIGHER);
  }

  void replay_record() {
    message::add(U"Запись...");
    replay::start_recording(rep_path);
    restart();
  }

  void replay_stop() {
    message::add(U"Запись завершена.");
    replay::stop_recording();
    sim.restart();
  }

  void replay_play() {
    message::add(U"Запуск реплея");
    replay::play(rep_path);
    restart();
  }
}; // Impl

MAKE_SCENE_CLASS_IMPL(Scene_replay_test)
