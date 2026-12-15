#pragma once
#include "util/mem-types.hpp"
#include "util/str.hpp"
#ifdef CLD_DEBUG
#include <atomic>
#endif
#include "engine/graphic/image/image-fwd.hpp"

namespace hpw {
#ifdef CLD_DEBUG
  inline std::atomic_uint64_t circle_checks {}; // сколько проверок круга за тик
  inline std::atomic_uint64_t poly_checks {}; // сколько проверок полигонов за тик
  inline std::atomic_uint64_t total_collided {}; // сколько за тик столкнулось объектов
#endif

inline Shared<Image> hitbox_layer {}; // для рендера хитбоксов поверх канваса
inline bool update_delay {false}; // искусственная задержка игры
inline bool render_delay {false}; // искусственная задержка отрисовки
inline bool show_entity_mem_map {false};
inline Str start_script {}; // выполнить этот скрипт при старте игры
inline Str start_scene {}; // запустить эту сцену, если указано
inline bool empty_level_first {}; // запустить при старте игры пустой уровень
} // hpw ns

namespace graphic {
inline bool show_fps           {}; // отображать инфу о dt и fps
inline bool show_grids         {}; // сетка для разбиения пространства
inline bool draw_hitboxes      {}; // показать хитбокс
inline bool draw_plots         {}; // игровые данные в виде графиков
inline bool draw_full_hitboxes {}; // показать ещё и покрывающий круг с крестом
inline bool draw_entity_pos    {};
inline bool draw_entities      {true};
inline bool draw_level         {true}; // рисовать фон уровня
inline bool show_virtual_joystick      {}; // показать что за кнопки нажимаются
inline bool draw_entity_hp     {}; // показать жизни у объекта
}
