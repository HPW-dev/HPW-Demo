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

// база для всех команд
using render_cmd = std::variant<
  fill
>;

} // cmd ns
} // vvcard ns
