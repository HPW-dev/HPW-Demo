#include "pch.hpp"
#include "replay.hpp"

#include "util/file/serializator.hpp"


namespace replay {

#pragma pack(push, 1)
struct Header {
  constx std::array<uint8_t, 8> EXPECTED_MAGIC {'H', 'P', 'W', 'R', 'e', 'p', '\r', '\n'};
  constx byte CURRENT_VERSION = 4;

  decltype(EXPECTED_MAGIC) magic = EXPECTED_MAGIC;
  byte version = CURRENT_VERSION;
  Seed seed {};
};
#pragma pack(pop)

static state g_state {state::idle};
static Unique<Serializator> g_ser {};
static Header g_header {};


state current_state() { return g_state; }

void stop_recording() {
  log_debug << "stop recording...";
  g_ser = {};
}

// действия перед началом записи
static void preprocess() {
  // перезапускаем генераторы рандома
  cauto seed = get_rnd_seed();
  set_rnd_seed(seed);

  // заполнение хедера:
  g_header.seed = seed;
}

static void postprocess() {
  // грузим сид
  set_rnd_seed(g_header.seed); // перед этим должен быть вызван play
}


void start_recording(cr<Str> file_path) {
  log_debug << std::format("recording replay to file '{}'...", file_path);
  preprocess();
  
  // создаём файл для записи
  g_ser = new_unique<Serializator>(file_path, true);
  // хедер
  *g_ser & g_header;
}

void play(cr<Str> file_path) {
  log_debug << std::format("playing replay from file '{}'...", file_path);

  // создаём файл для чтения
  g_ser = new_unique<Serializator>(file_path, false);
  // хедер
  *g_ser & g_header;

  postprocess();
}

} // replay ns
