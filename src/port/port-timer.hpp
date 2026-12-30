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
[[nodiscard]] u64_t get_unix_time();
/** сделать UNIX-время читаемым с учётом пояса
* @return пример результата '03:19 @ 16.12.2026'.
Если unix_sec - 0, то вернёт '??' */
[[nodiscard]] Str format_unix_time_local(u64_t unix_sec, char time_separator=':');
// Узнать разницу между двумя временными метками в формате HH:MM:SS
[[nodiscard]] Str format_unix_time_duration(u64_t start_ts, u64_t end_ts);
