#pragma once
#include <variant>

#include "engine/graphic/image/color-blend.hpp"
#include "engine/graphic/image/image-fwd.hpp"
#include "engine/graphic/image/color.hpp"
#include "util/unicode.hpp"
#include "util/rect.hpp"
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
struct fast_blit {
  cp<Image> img {};
  blend_pf bf {&blend_past};
  int bf_opt {};
};

// Отрисовка спрайта
struct sprite {
  cp<Sprite> spr {};
  Vec pos {};
  blend_pf bf {&blend_past};
  int bf_opt {};

  // флаги
  bool flag_lag_blink  : 1 {false}; // мигать при лагах
  bool flag_lag_remove : 1 {false}; // не рисовать при лагах
};

// Отрисовка текста
struct text {
  utf32 txt {};
  Vec pos {};

  blend_pf bf {&blend_diff};
  int bf_opt {};

  std::optional<Pal8> rect_color {}; // если задан, то включится фоновой прямоугольник
  blend_pf rect_bf {&blend_readable};
  uint rect_border {4};
};

// Прямоугольник
struct rect {
  Rect rect {};
  Pal8 color {Pal8::black};
  bool filled {true};
  blend_pf bf {&blend_diff};
  int bf_opt {};
};


// база для всех команд
using render_cmd = std::variant<
  fill
, invert
, brightness
, fast_blit
, sprite
, text
, rect
>;

} // cmd ns
} // vvcard ns
