#include "pch.hpp"
#include "vvcard.hpp"

#include "engine/graphic/util/graphic-util.hpp"
#include "engine/graphic/util/util-templ.hpp"
#include "engine/graphic/font/font-util.hpp"
#include "engine/graphic/image/image.hpp"
#include "game/core/graphic.hpp"
#include "game/core/fonts.hpp"
#include "game/util/sync.hpp"


namespace vvcard {

// исполняет команды для отрисовки
struct Executor {
  uint _rendered_sprite {}; // нужен для разнообразия при мерцании из-за лагов

// заливка
void operator()(cr<cmd::fill> cmd, Image& dst) {
  if (cmd.bf == &blend_past) {
    dst.fill(cmd.color);
  } else {
    for (auto& pixel: dst)
      pixel = cmd.bf(cmd.color, pixel, cmd.bf_opt);
  }
}

// инверсия
void operator()(cr<cmd::invert> _, Image& dst) {
  apply_invert(dst);
}

// яркость
void operator()(cr<cmd::brightness> cmd, Image& dst) {
  apply_brightness(dst, cmd.value);
}

// быстрая вставка
void operator()(cr<cmd::fast_blit> cmd, Image& dst) {
  ret_if (!cmd.img);

  if (cmd.bf == &blend_past)
    insert_fast(dst, *cmd.img);
  else
    insert(dst, *cmd.img, {}, cmd.bf, cmd.bf_opt);
}

// Отрисовка спрайта
void operator()(cr<cmd::sprite> cmd, Image& dst) {
  ret_if(!cmd.spr);
  ++_rendered_sprite;

  // причины, по которым не надо рисовать спрайт:
  bool draw_me = true;
  if (graphic::render_lag) {
    if (cmd.flag_lag_remove
    || (cmd.flag_lag_blink && ((graphic::frame_count + _rendered_sprite) & 1)) )
      draw_me = false;
  }
  
  if (draw_me)
    insert(dst, *cmd.spr, cmd.pos, cmd.bf, cmd.bf_opt);
}

// Отрисовка текста
void operator()(cr<cmd::text> cmd, Image& dst) {
  assert(graphic::font);

  const Veci pos(std::round(cmd.pos.x), std::round(cmd.pos.y));

  // фоновой прямоугольник
  if (cmd.rect_color.has_value()) {
    const Veci border(cmd.rect_border, cmd.rect_border);
    cauto bg = Recti(pos - border, graphic::font->text_size(cmd.txt) + border*2);
    draw_rect_filled(dst, bg, *cmd.rect_color, cmd.rect_bf, cmd.bf_opt);
  }

  graphic::font->draw(dst, pos, cmd.txt, cmd.bf, cmd.bf_opt);
}

// Отрисовка прямоугольника
void operator()(cr<cmd::rect> cmd, Image& dst) {
  if (cmd.filled)
    draw_rect_filled(dst, cmd.rect, cmd.color, cmd.bf, cmd.bf_opt);
  else
    draw_rect(dst, cmd.rect, cmd.color, cmd.bf, cmd.bf_opt);
}

}; // Executor

// пригодится для сортировки по уровням
struct Sort_key {
  Layer layer;
  u32_t index;
};

static Vector<cmd::render_cmd> g_commands {}; // команды на рендер
static Vector<Sort_key> g_keys {}; // для сортировки по уровням
static Executor g_executor {}; // исполнитель команд


void add(cmd::render_cmd&& cmd, Layer layer) {
  cauto index = scast<u32_t>(g_commands.size());
  g_commands.emplace_back(std::move(cmd));
  g_keys.push_back(Sort_key{layer, index});
}

void flush(Image& dst) {
  assert(dst);

  // одинаковые по уровню команды stable_sort не тронет
  std::ranges::stable_sort(g_keys, {}, &Sort_key::layer);

  // подать отрисовщику все команды:
  auto renderer = [&dst](crauto cmd) { g_executor(cmd, dst); };
  for (crauto key : g_keys)
    std::visit(renderer, g_commands[key.index]);

  // в конце кадра комады уже не нужны:
  g_commands.clear();
  g_commands.reserve(32'768);
  g_keys.clear();
  g_keys.reserve(32'768);
}

} // vvcard ns
