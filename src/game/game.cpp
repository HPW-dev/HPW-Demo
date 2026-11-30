#include "pch.hpp"
#include "game.hpp"
#include "game/core/graphic.hpp"
#include "game/core/common.hpp"
#include "game/core/tasks.hpp"
#include "game/core/debug.hpp"
#include "game/core/core.hpp"
#include "game/util/sync.hpp"
#include "port/port-timer.hpp"
#include "port/port.hpp"
#include "game/input/keys.hpp"


extern uint g_ups;

// обработка дополнительных кнопок для PC (фулскрин, скриншот)
static void process_special_keys() {
  if (is_pressed_once(hpw::keycode::fulscrn))
    safe_call(Port::toggle_fullscreen, !graphic::fullscreen);

  if (is_pressed_once(hpw::keycode::screenshot))
    safe_call(Port::make_screenshot);

  if (is_pressed_once(hpw::keycode::fps))
    graphic::show_fps = !graphic::show_fps;
}

namespace Game { //-------------------------------------------------------------

void init() {
  log_info << "Game core initialization...";
  // TODO
}

void update(Delta_time dt) {
  ret_if ((dt <= 0) || (dt >= 5));
  ret_if (!Port::is_ran());

  hpw::any_key_pressed = is_any_key_pressed();

  process_special_keys();
  hpw::task_mgr.update(dt);

  const bool need_update = graphic::step_mode ? hpw::any_key_pressed : true;
  if (need_update) {
    // update(hpw::target_tick_time); TODO
  }
  
  keys_cur_to_prev();
  ++g_ups;
  ++hpw::global_ticks;
}

void render_canvas() {
  // TODO
}

void finalize() {
  log_debug << "Game finalization...";
  // TODO
}

} // Game ns
