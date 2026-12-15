#pragma once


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
//void play(TODO);
// начать запись реплея
//void start_recording(TODO);
// завершить запись файла реплея
void stop_recording();

} // replay ns
