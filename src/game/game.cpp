#include "pch.hpp"
#include "game.hpp"

#include "engine/graphic/image/color-table.hpp"
#include "engine/graphic/util/util-templ.hpp"
#include "game/core/graphic.hpp"
#include "game/core/common.hpp"
#include "game/core/canvas.hpp"
#include "game/core/tasks.hpp"
#include "game/core/debug.hpp"
#include "game/core/epges.hpp"
#include "game/core/user.hpp"
#include "game/core/core.hpp"
#include "game/scene/options/scene-graphic.hpp"
#include "game/scene/msgbox/msgbox-enter.hpp"
#include "game/scene/common/scene-cmd.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/vvcard/vvcard.hpp"
#include "game/replay/replay.hpp"
#include "game/util/resource-helper.hpp"
#include "game/util/palette-helper.hpp"
#include "game/util/sound-helper.hpp"
#include "game/util/lag-detector.hpp"
#include "game/util/font-helper.hpp"
#include "game/util/validation.hpp"
#include "game/util/dbg-plots.hpp"
#include "game/util/message.hpp"
#include "game/util/version.hpp"
#include "game/util/config.hpp"
#include "game/util/locale.hpp"
#include "game/util/sync.hpp"
#include "game/util/cmd/cmd.hpp"
#include "game/input/keys.hpp"
#include "port/port-timer.hpp"
#include "port/port.hpp"


extern uint g_ups;

// обработка дополнительных кнопок для PC (фулскрин, скриншот)
static void process_special_keys() {
  if (is_pressed_once(hpw::keycode::fulscrn))
    safe_call(Port::toggle_fullscreen, !graphic::config.fullscreen);

  if (is_pressed_once(hpw::keycode::screenshot))
    safe_call(Port::make_screenshot);

  if (is_pressed_once(hpw::keycode::fps))
    graphic::show_fps = !graphic::show_fps;

#ifdef DEBUG
  // консоль команд
  if (is_pressed_once(hpw::keycode::console)) {
    scene_mgr::add(new_shared<Scene_cmd>());
    release(hpw::keycode::console); // клавиша должна отлипнуть, иначе будет вход и выход сразу
  }
#endif
}

static void check_frame_skip() {
  graphic::skip_cur_frame = false;

  // скип через фаст форвард
  if (graphic::get_fast_forward()) {
    graphic::skip_cur_frame = (graphic::frame_count %
      (1 + graphic::FAST_FWD_FRAMESKIP) == 0);
    graphic::render_lag = true; // для доп. ускорения рендера
  }

  // настраиваемый фреймскип
  /* TODO вернуть
  if (graphic::frame_skip > 0) {
    const bool skip_me = (graphic::frame_count %
      (1 + graphic::frame_skip)) != 0;

    if (graphic::auto_frame_skip) { // скип при лагах
      if (graphic::render_lag)
        graphic::skip_cur_frame = skip_me;
    } else { // постоянный скип
      graphic::skip_cur_frame = skip_me;
    }
  } */
}

static void startup_script() {
  if (!hpw::start_script.empty()) {
  #ifdef DEBUG
    hpw::cmd.exec("script " + hpw::cur_dir + hpw::start_script);
  #else
    log_warning << "startup scripts allowed in DEBUG mode!";
  #endif
  }
}

static void post_draw(Image& dst) {
  if (graphic::show_fps) // отобразить фпс
    draw_fps_info(dst);
  
  if (graphic::config.draw_border) // рамка по краям
    draw_rect(dst, Rect{0,0, dst.X, dst.Y}, Pal8::white);

  hpw::task_mgr.draw(dst);
  message::draw(dst);

  // EPGE effects:
  for (crauto epge: graphic::epges) {
    epge->update(hpw::real_dt);
    epge->draw(dst);
  }
}

static void check_errors() {
  // ошибка при загрузке звуковой системы
  if (hpw::sound_mgr_init_error) {
    hpw::sound_mgr_init_error = false;
    scene_mgr::add(new_shared<Scene_msgbox_enter>(
      get_locale_str("sound_settings.device_init_error"),
      get_locale_str("common.error"),
      []{}, 15. // автоскип предупреждения через несколько сек
    ));
  }

  // предупреждение при мультиоконном запуске
  if (hpw::multiple_apps) {
    log_warning << "multiwindow start";
    hpw::multiple_apps = false;
    scene_mgr::add(new_shared<Scene_msgbox_enter>(
      get_locale_str("warning.multiapp"),
      get_locale_str("warning.title"),
      []{}, 15. // автоскип предупреждения через несколько сек
    ));
  }

  // пользовательские сообщения
  if (!hpw::user_warnings.empty()) {
    scene_mgr::add( new_shared<Scene_msgbox_enter>(
      hpw::user_warnings, get_locale_str("warning.title")) );
    hpw::user_warnings.clear();
  }
}

// настройка стартовых сцен
static void startup_scene() {
  log_info << "настройка игровых сцен...";

  #ifndef DEBUG
    hpw::empty_level_first = false;
  #else
    // запустить только то, что указано в конфиге
    if (!hpw::start_scene.empty()) {
      scene_mgr::add(hpw::start_scene);
      return;
    }
  #endif

  if (hpw::empty_level_first) {
    log_info << "start debug level...";
    scene_mgr::add("Scene_game");
  } else {
    scene_mgr::add("Scene_epiwarn"); // отсюда в глав. меню попадаем
  }
}

namespace Game { //-------------------------------------------------------------

void init() {
  log_info << "Game core initialization...";

  #ifdef RELEASE
    cauto build_preset = Str(get_game_build_preset());
    if (build_preset != "fast-build-x32"
    &&  build_preset != "fast-build-x64")
      init_validation_info();
  #endif

  check_color_tables();
  load_resources();
  load_locale();
  load_fonts();

  /* к этому моменту кеймапер будет инициализирован и
  управление можно будет переназначить с конфига */
  load_config();
  load_sounds();

  startup_scene();
  startup_script();

  if (hpw::first_start) {
    #ifndef DEBUG
    // поставить хороший графон в релизной версии
    set_high_quality();
    #endif

    safe_call(Port::set_resize_mode, graphic::config.default_resize_mode);

    // на моём ноуте эта палитра больше всего подходит:
    if (Str(get_game_build_preset()) == "atom-x32")
      safe_call(Port::set_palette, "graphic/images/palettes/TV+BW (OkLab, Gradient).png");
  }

  /* снести LOADING, а то фон меню где первый кадр не
  перерисовывается, будет отображать эту надпись */
  graphic::canvas.fill(Pal8::black);

  log_info << "загрузка игры завершена";
}

void update(Delta_time dt) {
  ret_if ((dt <= 0) || (dt >= 5));
  ret_if (!Port::is_ran());

  // кноки могут браться из реплея
  replay::process_input(hpw::keys);
  // узнать что нажали чё-нибудь
  hpw::any_key_pressed = is_any_key_pressed();
  // обработка спец-клавишь
  process_special_keys();

  hpw::task_mgr.update(dt);

  const bool need_update = graphic::step_mode ? hpw::any_key_pressed : true;
  if (need_update) {

    if ( !scene_mgr::update(dt) ) {
      log_debug << "scenes are over, call soft_exit";
      safe_call(Port::soft_exit);
    }

    message::update(dt);
  }
  
  keys_cur_to_prev();
  check_errors();
  graphic::effect_state = std::fmod(graphic::effect_state + dt, 1.0);
  ++g_ups;
  ++hpw::global_ticks;
}

void render_canvas() {
  ret_if (!graphic::enable_render);

  check_frame_skip();
  if (!graphic::skip_cur_frame) {
    scene_mgr::draw(graphic::canvas); // сцена рисует себя
    vvcard::flush(graphic::canvas);   // отобразить всё что понарендерили
    post_draw(graphic::canvas);       // TODO, заменить на компанды vvcard и flush передвинуть вниз
  }

  ++graphic::frame_count;
}

void finalize() {
  log_debug << "Game finalization...";
  
#ifndef DISABLE_CONFIG
  save_config();
#endif

  scene_mgr::clear();
}

} // Game ns
