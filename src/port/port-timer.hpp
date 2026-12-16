#pragma once
#include "util/num-types.hpp"
#include "util/macro.hpp"
#include "util/str.hpp"


using Seconds = double;

// подождать секунды
void delay_sec(const Seconds seconds);
// подгонка задержки для повышения точности
void calibrate_delay(const Seconds target);
// выбрать таймер по имени
void set_timer(cr<Str> name);
// унать какой таймер используется сейчас
Str get_timer();
// получить UNIX-время
u64_t get_unix_time();
