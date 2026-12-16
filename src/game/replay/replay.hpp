#pragma once
#include "util/str.hpp"


namespace replay {

// состояние реплея
enum class state {
  idle,      // ничего не делать, игнор
  playing,   // воспроизведение
  recording, // запись реплея
};

// узнать идёт ли сейчас запись и т.д
state current_state();
// запустить файл реплея
void play(cr<Str> file_path);
// начать запись реплея
void start_recording(cr<Str> file_path);
// завершить запись файла реплея или воспроизведение
void stop();

} // replay ns
