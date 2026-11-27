#include "pch.hpp"
#include "game.hpp"
#include "game/core/graphic.hpp"
#include "port/port-timer.hpp"
#include "port/port.hpp"


namespace Game {

void init() {
  log_info << "Game core initialization...";
  // TODO
}

void update(Delta_time dt) {
  // TODO
}

void render_canvas() {
  // TODO
  log_info << "acc:" << Port::frame_time_accum
    << ", alph:" << graphic::render_alpha;
}

void finalize() {
  log_info << "Game finalization...";
  // TODO
}

} // Game ns
