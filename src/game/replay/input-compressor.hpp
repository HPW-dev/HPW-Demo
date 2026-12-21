#pragma once
#include "game/input/keys.hpp"
#include "util/num-types.hpp"


// для компактного сейва в реплее. 2 бита на хранение cur/prev
struct [[gnu::packed]] Compressed_input {
  byte up : 2 {};
  byte down : 2 {};
  byte left : 2 {};
  byte right : 2 {};
  byte focus : 2 {};
  byte shoot : 2 {};
  byte bomb : 2 {};
  byte mode : 2 {};
  byte escape : 2 {};
  byte enable : 2 {};
  byte text_delete : 2 {};
};

Compressed_input compress_input(hpw::Keys& input);
void decompress_input(cr<Compressed_input> compressed_input, hpw::Keys& dst);
