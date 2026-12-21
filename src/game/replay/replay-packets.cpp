#include "pch.hpp"
#include "replay-packets.hpp"


namespace replay {

// сейвим сжатые кнопки
void serialize_keys(hpw::Keys& input, State state) {
  // тег
  Packet_tag tag = Packet_tag::keys;
  *g_ser & tag;

  // номер пакета кнопок
  Packet_keys pak;
  pak.number = g_header.ticks;
  *g_ser & pak.number;

  // пакуем кнопки
  if (state == State::recording)
    pak.keys = compress_input(input);
  if (state == State::playing && disable_non_game_keys)
    clear_keys(); // сбросить остальные кнопки, чтобы не жать всякие коносли в реплее
  assert(g_ser);
  *g_ser & pak.keys; // одинаковая сериализация для чтения/записи
  if (state == State::playing)
    decompress_input(pak.keys, input);
}

} // replay ns
