#pragma once
#include <expected>

#include "game/util/score-table.hpp"
#include "game/core/difficulty.hpp"
#include "util/num-types.hpp"
#include "util/unicode.hpp"
#include "util/str.hpp"


namespace replay {

// данные о реплее
struct Info {
  struct Problems { // TODO перед запуском сделать менюшку с просмотром проблем
    bool uncompleted  : 1 {}; // реплей не был дописан до конца (нет времени завершения)
    bool diff_build   : 1 {}; // разный тип сборки (ОС + 2010/stable)
    bool diff_gamever : 1 {}; // разные версии игры
  } problems {};
  u64_t recording_start {};
  u64_t recording_end {};
  utf32 nickname {};
  Str recording_start_str {};    // Читаемый вариант recording_start
  Str recording_duration_str {}; // Общая длительность реплея
  u64_t ticks {};                // Число тиков с сохранениями клавишь
  Difficulty difficulty {};      // сложность, на которой играли при записи
  hpw::Score_out score {};       // сколько очков набрали
  Str gamever_and_build {};      // версия игры + инфа о пресете билда
  Str path {}; // путь до файла реплея, чтоб открывать его через менюшки
};


// прочитать инфу из реплея
std::expected<Info, std::string> read_info(cr<Str> file_path);

} // replay ns
