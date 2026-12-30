#include "pch.hpp"
#include "input-compressor.hpp"


[[nodiscard]] constexpr hpw::Key to_hpwkey (byte compressed) noexcept {
  return hpw::Key {
    .cur = scast<bool>((compressed >> 1) & 1),
    .prev = scast<bool>(compressed & 1)
  };
}

[[nodiscard]] constexpr byte to_compressed(cr<hpw::Key> key) noexcept {
  return scast<byte>((key.cur ? 2 : 0) | (key.prev ? 1 : 0));
}

#define IDX_CAST(NAME) scast<size_t>(hpw::keycode::NAME)

Compressed_input compress_input(hpw::Keys& input) {
  Compressed_input ret;
  ret.up          = to_compressed(input[IDX_CAST(up)]);
  ret.down        = to_compressed(input[IDX_CAST(down)]);
  ret.left        = to_compressed(input[IDX_CAST(left)]);
  ret.right       = to_compressed(input[IDX_CAST(right)]);
  ret.focus       = to_compressed(input[IDX_CAST(focus)]);
  ret.shoot       = to_compressed(input[IDX_CAST(shoot)]);
  ret.bomb        = to_compressed(input[IDX_CAST(bomb)]);
  ret.mode        = to_compressed(input[IDX_CAST(mode)]);
  ret.escape      = to_compressed(input[IDX_CAST(escape)]);
  ret.enable      = to_compressed(input[IDX_CAST(enable)]);
  ret.text_delete = to_compressed(input[IDX_CAST(text_delete)]);
  return ret;
}

void decompress_input(cr<Compressed_input> compressed_input, hpw::Keys& dst) {
  dst[IDX_CAST(up)]          = to_hpwkey(compressed_input.up);
  dst[IDX_CAST(down)]        = to_hpwkey(compressed_input.down);
  dst[IDX_CAST(left)]        = to_hpwkey(compressed_input.left);
  dst[IDX_CAST(right)]       = to_hpwkey(compressed_input.right);
  dst[IDX_CAST(focus)]       = to_hpwkey(compressed_input.focus);
  dst[IDX_CAST(shoot)]       = to_hpwkey(compressed_input.shoot);
  dst[IDX_CAST(bomb)]        = to_hpwkey(compressed_input.bomb);
  dst[IDX_CAST(mode)]        = to_hpwkey(compressed_input.mode);
  dst[IDX_CAST(escape)]      = to_hpwkey(compressed_input.escape);
  dst[IDX_CAST(enable)]      = to_hpwkey(compressed_input.enable);
  dst[IDX_CAST(text_delete)] = to_hpwkey(compressed_input.text_delete);
}

#undef IDX_CAST
