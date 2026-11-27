#pragma once
#include "util/num-types.hpp"


namespace Game {

void init();
void update(Delta_time dt);
void render_canvas();
void finalize();

} // Game ns
