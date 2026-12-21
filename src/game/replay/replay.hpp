#pragma once
#include <expected>

#include "game/util/score-table.hpp"
#include "game/core/difficulty.hpp"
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

// Перед стартом игры ставится глака, что можно записывать реплей
inline bool enabled {true};
// Запрет на кнопки из реплея, которые не относятся к игре (дебаг, фулскрин и т.д.)
inline bool disable_non_game_keys {true}; // TODO добавить настройку перед проигрыванием


// узнать идёт ли сейчас запись и т.д
state current_state();
// запустить файл реплея
void play(cr<Str> file_path);
/** начать запись реплея
* @param scene_name сцена, с которой начали запись реплея. Потом откроется именно эта */
void start_recording(cr<Str> file_path, cr<Str> scene_name);
// завершить запись файла реплея или воспроизведение
void stop();
// прочитать инфу из реплея
std::expected<Info, std::string> read_info(cr<Str> file_path);
/** Если реплей в режиме чтения, то нажатия буду заменены на кнопки из файла.
В режиме записи - записываться в файл. */
void process_input(hpw::Keys& input);
// создаёт рандомное имя для реплея с ником игрока
[[nodiscard]] Str generate_path();

} // replay ns
