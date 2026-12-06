#pragma once
#include "engine/graphic/image/image-fwd.hpp"
#include "vvcard-cmd.hpp"


namespace vvcard {

using Layer = i16_t;
constexpr Layer LAYER_LOWER   = -30'000;
constexpr Layer LAYER_DEFAULT =  0;
constexpr Layer LAYER_HIGHER  =  30'000;

// поставить свою команду на отрисовку
void add(cmd::render_cmd&& cmd, Layer layer = LAYER_DEFAULT);
// отрендерить все команды и удалить их из очереди
void flush(Image& dst);

} // vvcard ns
