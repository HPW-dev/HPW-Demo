#include "pch.hpp"
#include "scene-replay-test.hpp"

#include "game/scene/scene-mgr.hpp"
#include "game/util/vec-helper.hpp"
#include "game/util/message.hpp"
#include "game/util/locale.hpp"
#include "game/util/version.hpp"
#include "game/replay/replay.hpp"
#include "game/vvcard/vvcard.hpp"
#include "game/input/keys.hpp"
#include "game/core/canvas.hpp"
#include "game/core/common.hpp"
#include "game/core/user.hpp"
#include "game/core/core.hpp"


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
      .txt=U"pos " + utf8_to_32(to_str(player)) + U'\n'
        + strip_nickname(hpw::nickname, 15),
      .pos=player + Vec(-50, 30),
    }, layer );
    vvcard::add(vvcard::cmd::text{.txt=U"#", .pos=player}, layer);
  }
}; // Simulation

struct Scene_replay_test::Impl {
  Simulation sim;
  Delta_time gametime {};
  Str rep_path {};
  std::expected<replay::Info, std::string> info {std::unexpected("")};

  Impl() {
    restart();
    print_inputs();
    rep_path = hpw::cur_dir + hpw::replays_dir + "test" + hpw::replay_ext;

    // я сюда попаду через запуск реплея - он пересоздаст эту сцену:
    if (replay::current_state() == replay::State::playing) {
      info = replay::read_info(rep_path);
      if (!info.has_value())
        log_error("{}", info.error());
    }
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
    static const std::unordered_map<replay::State, utf32> table {
      {replay::State::idle,      U"idle"},
      {replay::State::playing,   U"playing"},
      {replay::State::recording, U"recording"},
    };
    return table.at(replay::current_state());
  }

  void print_replay_info() const {
    ret_if(!info.has_value());

    u64_t ticks = replay::current_state() == replay::State::playing ? hpw::global_ticks : 0;
    utf32 info_txt = U"info:";
    info_txt += U"\n  nickname : " + info->nickname;
    info_txt += U"\n  created : " + utf8_to_32(info->recording_start_str);
    info_txt += U"\n  duration : " + utf8_to_32(info->recording_duration_str);
    info_txt += U"\n  ticks : " + n2s<utf32>(ticks) + U'/' + n2s<utf32>(info->ticks);

    vvcard::add(vvcard::cmd::text{.txt=info_txt, .pos={15, 60},
      .rect_color=Pal8::black}, vvcard::LAYER_LOWER+1);
  }

  void draw(Image& _) const {
    vvcard::add(vvcard::cmd::fill{Pal8(18)}, vvcard::LAYER_LOWER);
    sim.draw();
    vvcard::add(vvcard::cmd::text{
      .txt=U"Replay state: " + state_name() + U"\n"
         + U"Gametime: " + n2s<utf32>(gametime, 0) + U" Sec",
      .pos={15, 15},
      .rect_color=Pal8::black
    }, vvcard::LAYER_HIGHER);

    print_replay_info();
  }

  void replay_record() {
    message::add(U"Запись...");
    replay::start_recording(rep_path, Scene_replay_test::NAME);
    restart();
  }

  void replay_stop() {
    message::add(U"Запись завершена.");
    replay::stop();
    sim.restart();
  }

  void replay_play() {
    scene_mgr::back(); // выходим отсюда - реплей сам переоткрое сцену
    message::add(U"Запуск реплея");
    message::add(get_locale_str("replay.hotkey_for_stop"));
    replay::play(rep_path);
  }
}; // Impl

MAKE_SCENE_CLASS_IMPL(Scene_replay_test)
