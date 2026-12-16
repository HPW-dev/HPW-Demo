#include "pch.hpp"
#include "replay.hpp"

#include "util/file/serializator.hpp"
#include "port/port-timer.hpp"


namespace replay {

#pragma pack(push, 1)
struct Header {
  // ожидаемая сигнатура файла
  constx std::array<uint8_t, 8> EXPECTED_MAGIC {'H', 'P', 'W', 'R', 'e', 'p', '\r', '\n'};
  // текущая версия формата
  constx byte CURRENT_VERSION = 4;
  
  
  decltype(EXPECTED_MAGIC) magic = EXPECTED_MAGIC; // сигнатура файла
  byte version = CURRENT_VERSION; // версия формата
  Seed seed {};                   // сид рандома
  u64_t unixtime_start {};        // время начала записи
  u64_t unixtime_end {0};         // время конца записи. Если оно 0, то реплей прервался при записи
};
#pragma pack(pop)

static state g_state {state::idle};   // текущий статус записи реплея
static Unique<Serializator> g_ser {}; // сериализатор
static Header g_header {};            // заголовок файла реплея для чтения/записи


void stop() {
  ret_if (g_state == state::idle);

  log_debug << "stop recording...";
  g_state = state::idle;
  g_header.unixtime_end = get_unix_time();
  // TODO перезаписать хедер
  g_ser = {}; // дестроктуоры допишут файл и закроют
}

// действия перед началом записи
static void preprocess() {
  // перезапускаем генераторы рандома
  cauto seed = get_rnd_seed();
  set_rnd_seed(seed);

  // заполнение хедера:
  g_header.seed = seed;
  g_header.unixtime_start = get_unix_time();
}

static void postprocess() {
  // грузим сид
  set_rnd_seed(g_header.seed); // перед этим должен быть вызван play
}

void start_recording(cr<Str> file_path) {
  if (g_state != state::idle)
    stop();

  log_debug << std::format("recording replay to file '{}'...", file_path);
  g_state = state::recording;
  preprocess();
  
  // создаём файл для записи
  g_ser = new_unique<Serializator>(file_path, true);
  // хедер
  *g_ser & g_header;
}

void play(cr<Str> file_path) {
  if (g_state == state::recording)
    stop();

  log_debug << std::format("playing replay from file '{}'...", file_path);
  g_state = state::playing;

  // создаём файл для чтения
  g_ser = new_unique<Serializator>(file_path, false);
  // хедер
  *g_ser & g_header;

  postprocess();
}

state current_state() { return g_state; }

} // replay ns
