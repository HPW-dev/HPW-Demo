#pragma once
#include "engine/graphic/image/image-fwd.hpp"
#include "vvcard-cmd.hpp"


namespace vvcard {

// поставить свою команду на отрисовку
void add(cmd::render_cmd&& cmd);
// отрендерить все команды и удалить их из очереди
void flush(Image& dst);

} // vvcard ns
