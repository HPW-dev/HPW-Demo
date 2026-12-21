#pragma once
#include "input-compressor.hpp"
#include "replay-state.hpp"


namespace replay {

enum class Packet_tag : byte {
  unknown = 0, // вылет
  keys,        // delta нажатий
  sync,        // данные для сверки
  eof,         // явный конец реплея
};

struct [[gnu::packed]] Packet_keys {
  u64_t number {}; // связан с g_serialized_keys
  Compressed_input keys {};
};


// сейвим сжатые кнопки
void serialize_keys(hpw::Keys& input, State state);

} // replay ns
