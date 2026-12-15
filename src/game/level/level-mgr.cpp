#include "pch.hpp"
#include "level-mgr.hpp"

#include "engine/graphic/image/image.hpp"
#include "engine/physic/phys.hpp"
#include "game/entity/player/player.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/util/vec-helper.hpp"
#include "game/level/level-mgr.hpp"
#include "game/core/entities.hpp"
#include "game/core/fonts.hpp"
#include "game/core/debug.hpp"
#include "game/core/tasks.hpp"
#include "game/core/core.hpp"
#include "level.hpp"


namespace level_mgr {
static Makers g_makers {};       // конструкторы уровней
static Shared<Level> g_level {}; // текущий уровень
static bool g_visible {true};    // if false - disable redraw bg
static Vec g_player_pos_from_prev_level {}; // чтобы между уровнями игрок ставился в одно и то же место


void init(Makers&& _makers) {
  g_makers = std::move(_makers);
  if (g_makers.empty())
    log_warning << "Генераторы уровней не заданы";
}

static void accept_maker() {
  // если уровней в очереди нет, то поставить флаг
  if (g_makers.empty()) {
    end_of_levels = true;
    return;
  }

  // взять следующий уровень и убрать его из списка на создание
  auto maker = g_makers.front();
  g_level = maker();
  g_makers.pop_front();
}

static void level_order_update() {
  ret_if (g_level);
  accept_maker(); 
  
  if (cauto name = level_name(); !name.empty()) {
    log_debug << "выбран уровень: \"" << name << "\"";
  }
}

static void on_end_level() {
  // завершить все задачи
  hpw::task_mgr.kill_all();
  // освободить память от объектов
  if (hpw::entity_mgr)
    hpw::entity_mgr->clear();
  // для смены уровня в level_order_update
  g_level = {};
}

static void level_update(const Vec vel, Delta_time dt) {
  ret_if (!g_level);

  g_level->update(vel, dt);
  if (g_level->m_complete)
    on_end_level();
}

void update(const Vec vel, Delta_time dt) {
  level_order_update();
  level_update(vel, dt);
}

void draw(Image& dst) {
  ret_if(!g_visible);

  if (g_level) {
    // показать уровень, иначе залить фон
    if (graphic::draw_level)
      g_level->draw(dst);
    else
      dst.fill({}); // TODO для красивого эффекта это можно вырубить
  } else {
    dst.fill(Pal8::black);
    graphic::font->draw(dst, get_screen_center(), U"冥\n土");
  }
}

void draw_upper_layer(Image& dst) {
  // показать уровень, иначе залить фон
  if (graphic::draw_level && g_level)
    g_level->draw_upper_layer(dst);
}

void finalize_level() {
  auto player = hpw::entity_mgr->get_player();
  assert(player);
  set_player_prev_pos(player->phys.get_pos());
  
  if (g_level)
    g_level->m_complete = true;
}

Vec player_prev_lvl_pos()
  { return g_player_pos_from_prev_level; }

void set_player_prev_pos(const Vec pos)
  { g_player_pos_from_prev_level = pos; }

Str level_name() {
  ret_if (g_level, g_level->level_name());
  log_debug << "empty g_level";
  return {};
}

void set_visible(bool mode) { g_visible = mode; }

void set(cr<Maker> maker) { 
  assert(maker);
  if (g_level)
    on_end_level();
  g_level = maker();
}

void clear() {
  g_makers.clear();
  end_of_levels = false;
  on_end_level();
}

} // level_mgr ns
