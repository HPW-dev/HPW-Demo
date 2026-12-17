#pragma once
#include <optional>
#include "game/input/keys.hpp"
#include "util/num-types.hpp"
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
  Str recording_start_str {};    // Читаемый вариант recording_start
  Str recording_duration_str {}; // Общая длительность реплея
  u64_t ticks {}; // Число тиков с сохранениями клавишь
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
/** Если реплей в режиме чтения, то нажатия буду заменены на кнопки из файла.
В режиме записи - записываться в файл. */
void process_input(hpw::Keys& input);

} // replay ns
