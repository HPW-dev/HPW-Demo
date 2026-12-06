#pragma once
#include "vvcard-cmd.hpp"
#include "engine/graphic/image/image-fwd.hpp"


namespace vvcard {

// поставить свою команду на отрисовку
void add(cmd::render_cmd&& cmd);
// отрендерить все команды и удалить их из очереди
void flush(Image& dst);

} // vvcard ns
