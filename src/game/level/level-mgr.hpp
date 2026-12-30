#pragma once
#include <deque>
#include <functional>

#include "engine/graphic/image/image-fwd.hpp"
#include "util/str.hpp"
#include "util/vec.hpp"


class Level;

// Управление уровнями
namespace level_mgr {

using Maker = std::function<Shared<Level> ()>;
using Makers = std::deque<Maker>;

// так можно проверить что игра кончилась
inline bool end_of_levels {};
inline bool tutorial_first {};


void init(Makers&& _makers = {});
void clear();
// завершить текущий уровень
void finalize_level();
// @param vel смещение фона уровня (внутри dt на него не влияет)
void update(const Vec vel, Delta_time dt);
// отрисовка нижнего слоя уровня
void draw(Image& dst);
// отрисовка вехрнего слоя уровня
void draw_upper_layer(Image& dst);
// позиция игрока с предыдущего уровня
Vec player_prev_lvl_pos();
void set_player_prev_pos(const Vec pos);
// узнать название уровня
Str level_name();
// управляет видимостью фона
void set_visible(bool mode);
// установить текущий уровень
void set(cr<Maker> maker);

} // level_mgr ns
