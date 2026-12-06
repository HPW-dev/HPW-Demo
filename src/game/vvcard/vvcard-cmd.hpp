#pragma once
#include <variant>
#include "engine/graphic/image/color-blend.hpp"
#include "engine/graphic/image/color.hpp"


namespace vvcard {
namespace cmd {

// заливка сплошным цветом
struct fill {
  Pal8 color {Pal8::black};
  blend_pf bf {&blend_past};
  int bf_opt {};
};

// просто инверсия всего кадра
struct invert {};

// прибавка/уменьшение яркости
struct brightness { int value; };


// база для всех команд
using render_cmd = std::variant<
  fill
, invert
, brightness
>;

} // cmd ns
} // vvcard ns
