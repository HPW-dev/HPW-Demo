#pragma once

#include "game/input/keys.hpp"
#include "replay-info.hpp"


namespace replay {

// состояние реплея
enum class State {
  idle,      // ничего не делать, игнор
  playing,   // воспроизведение
  recording, // запись реплея
};

// Перед стартом игры ставится глака, что можно записывать реплей
inline bool enabled {true};
// Запрет на кнопки из реплея, которые не относятся к игре (дебаг, фулскрин и т.д.)
inline bool disable_non_game_keys {true}; // TODO добавить настройку перед проигрыванием


// узнать идёт ли сейчас запись и т.д
State current_state();
// запустить файл реплея
void play(cr<Str> file_path);
/** начать запись реплея
* @param scene_name сцена, с которой начали запись реплея. Потом откроется именно эта */
void start_recording(cr<Str> file_path, cr<Str> scene_name);
// завершить запись файла реплея или воспроизведение
void stop();
/** Если реплей в режиме чтения, то нажатия буду заменены на кнопки из файла.
В режиме записи - записываться в файл. */
void process_input(hpw::Keys& input);
// создаёт рандомное имя для реплея с ником игрока
[[nodiscard]] Str generate_path();

} // replay ns
