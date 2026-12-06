#include "pch.hpp"
#include "vvcard.hpp"

#include <memory_resource>

#include "engine/graphic/util/graphic-util.hpp"
#include "engine/graphic/util/util-templ.hpp"
#include "engine/graphic/image/image.hpp"


namespace vvcard {

// исполняет команды для отрисовки
struct Executor {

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
  insert_fast(dst, cmd.img);
}

// Отрисовка спрайта
void operator()(cr<cmd::draw_sprite> cmd, Image& dst) {
  insert(dst, cmd.spr, cmd.pos, cmd.bf, cmd.bf_opt);
}

}; // Executor


constexpr std::size_t CHUNK_SZ = 32 * 1024;
std::pmr::monotonic_buffer_resource g_pool{CHUNK_SZ}; // для ускорения g_commands
std::pmr::vector<cmd::render_cmd> g_commands{&g_pool}; // команды на рендер
Executor g_executor {}; // исполнитель команд


void add(cmd::render_cmd&& cmd) {
  g_commands.emplace_back(std::move(cmd));
}

void flush(Image& dst) {
  assert(dst);

  // подать отрисовщику все команды
  auto renderer = [&dst](crauto cmd) { g_executor(cmd, dst); };
  for (crauto cmd: g_commands)
    std::visit(renderer, cmd);

  // в конце кадра комады не нужны
  g_commands.clear();
}

} // vvcard ns
