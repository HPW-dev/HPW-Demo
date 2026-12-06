#pragma once
#include <variant>

#include "engine/graphic/image/color-blend.hpp"
#include "engine/graphic/image/image-fwd.hpp"
#include "engine/graphic/image/color.hpp"
#include "util/vec.hpp"


class Sprite;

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

// прямая вставка в экран
struct fast_blit { const Image& img; };

// Отрисовка спрайта
struct draw_sprite {
  const Sprite& spr;
  Vec pos {};
  blend_pf bf {&blend_past};
  int bf_opt {};
};


// база для всех команд
using render_cmd = std::variant<
  fill
, invert
, brightness
, fast_blit
, draw_sprite
>;

} // cmd ns
} // vvcard ns
