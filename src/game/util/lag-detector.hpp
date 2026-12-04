#pragma once
#include "util/num-types.hpp"


// проверить что игра лагает. Если выключить has_fps_limit, то порог будет 48 фпс
[[nodiscard]] bool lag_detect(Delta_time dt, int target_fps, bool has_fps_limit);
// сбросить настройки детектора лагов
void reset_lag_detector();
