#pragma once
#include "util/str.hpp"
#include "util/mem-types.hpp"
#include "util/num-types.hpp"
#include "util/macro.hpp"


class Anim;
struct Direct;
using Anims = Vector<Shared<Anim>>;


// управляет доступом к анимациям
namespace anim_mgr {

// если true, анимации будут грузиться по запросу, а не все сразу
inline bool lazy_load_anim {true};


void add_anim(cr<Str> str, cr<Shared<Anim>> new_anim);
void remove_anim(cr<Str> str);
// получить анимацию по её имени
cr<Shared<Anim>> find_anim(cr<Str> name);
// узнать id анимации по её имени
std::size_t get_id(cr<Str> name);
// узнать что есть объект с таким именем (true если есть)
bool name_exist (cr<Str> name);
// получить развороты конкретного фрейма
cp<Direct> get_direct(cr<Str> str, uint frame_num, real degree);
Strs names();
// проверить наличие анимации по имени
bool exist(cr<Str> str);
Anims get_anims();
void clear();
std::size_t anim_count();
// загрузить все анимации
void load_animations();

/** создаёт осветлённую обводку для контуров спрайта
* @details анимация сама сохранится в банк
* @param src с какой анимации взять спрайты
* @param dst как назвать новую анимацию
* @return ссыль получившуюся анимацию */
cr<Shared<Anim>> make_light_mask(cr<Str> src, cr<Str> dst);

} // anim_mgr ns
