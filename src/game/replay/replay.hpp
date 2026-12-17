#pragma once
#include <optional>
#include "util/num-types.hpp"
#include "util/unicode.hpp"
#include "util/str.hpp"


namespace replay {

// состояние реплея
enum class state {
  idle,      // ничего не делать, игнор
  playing,   // воспроизведение
  recording, // запись реплея
};

// данные о реплее
struct Info {
  u64_t recording_start {};
  u64_t recording_end {};
  Str recording_start_str {}; // Читаемый вариант recording_start
  Str recording_end_str {};   // Читаемый вариант recording_end
  utf32 nickname {};
};

// узнать идёт ли сейчас запись и т.д
state current_state();
// запустить файл реплея
void play(cr<Str> file_path);
// начать запись реплея
void start_recording(cr<Str> file_path);
// завершить запись файла реплея или воспроизведение
void stop();
// прочитать инфу из реплея
std::optional<Info> read_info(cr<Str> file_path);

} // replay ns
