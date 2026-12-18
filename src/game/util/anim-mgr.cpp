#include "pch.hpp"
#include "anim-mgr.hpp"

#include "engine/graphic/animation/anim-io.hpp"
#include "engine/graphic/animation/frame.hpp"
#include "engine/graphic/animation/anim.hpp"
#include "engine/graphic/util/util-templ.hpp"
#include "engine/graphic/sprite/sprite.hpp"
#include "game/core/sprites.hpp"


namespace anim_mgr {

std::unordered_map<Str, Shared<Anim>> g_table {};


std::size_t anim_count() { return g_table.size(); }

void add_anim(cr<Str> str, cr<Shared<Anim>> new_anim) {
  log_debug << "Anim_mgr.add_anim: \"" + str + "\"";
  auto str_low = str_tolower(str);
  new_anim->set_name(str_low);
  g_table[str_low] = new_anim; 
}

// грузит одну анимацию из конфига
static Shared<Anim> load_from_config(cr<Str> name) {
  cauto cfg = get_anim_config();
  if (cfg.contains("animations")) {
    cauto animations_node = cfg["animations"];
    if (animations_node.contains(name))
      return read_anim(animations_node[name]);
  }
  
  return read_anim({});
}

cr<Shared<Anim>> find_anim(cr<Str> name) {
  static Shared<Anim> null_anim {}; // заглушка для анализатора
  ret_if (name.empty(), null_anim);

  try {
    return g_table.at(str_tolower(name));
  } catch (...) {
    if (anim_mgr::lazy_load_anim) {
      log_debug << "анимация \"" + name + "\" не загружена.\n"
        "загрузка \"" + name + "\"";
      add_anim(name, load_from_config(name));

      try {
        return g_table.at(str_tolower(name));
      } catch (...) {
        log_error << "не удалось загрузить \"" + name + "\"";
      }
    } else {
      log_error << "Anim_mgr.find_anim: animation \"" << name << "\" not found";
    }
  }

  return null_anim; // заглушка для анализатора
}

cp<Direct> get_direct(cr<Str> str, uint frame_num, real degree) {
  cauto anim {find_anim(str)};
  cauto frame {anim->get_frame(frame_num)};
  cauto direct {frame->get_direct(degree)};
  return direct;
}

void remove_anim(cr<Str> str) { g_table.erase(str); }

Strs names() {
  Strs v_name;
  for (crauto [key, _]: g_table)
    v_name.push_back(key);
  return v_name;
}

bool exist(cr<Str> str) {
  return g_table.find(str_tolower(str)) != g_table.end();
}

Anims get_anims() {
  Anims anims;
  for (crauto [_, anim]: g_table)
    anims.emplace_back(anim);
  return anims;
}

void clear() { g_table.clear(); }

/** ищет анимаю по имени
* @details вернёт список анимаций и итератор на найденую */
static auto find_helper (cr<Str> name) {
  auto anims = get_anims();
  auto finded = std::find_if(
    anims.begin(), anims.end(),
    [&name](crauto in) { return in->get_name() == name; }
  );
  return std::tuple(std::move(anims), std::move(finded));
}

std::size_t get_id(cr<Str> name) {
  auto [anims, finded] = find_helper(name);
  raise_if(finded == anims.end(), "entity name \"" << name << "\" not found");
  return std::distance(anims.begin(), finded);
}

bool name_exist (cr<Str> name) {
  auto [anims, finded] = find_helper(name);
  return finded != anims.end();
}

void load_animations() {
  anim_mgr::clear();

  if (!anim_mgr::lazy_load_anim)
    read_anims( get_anim_config() );
}

// создаёт спрайт только с белыми контурами по исходному спрайту
static Sprite extract_contour(cr<Sprite> src) {
  if (!src) {
    log_warning << "extract_contour src is empty";
    return {};
  }
  // расширение спрайта во все стороны на 1 пиксель (нужна только маска)
  Image ext_mask(src.X() + 2, src.Y() + 2, Pal8::mask_invisible);
  // вставить целевой спрайт в центр расширенного
  insert(ext_mask, src.mask(), Vec(1, 1));

  Sprite ret (ext_mask.X, ext_mask.Y);
  // определить контуры
  for (int y = 1; y < ext_mask.Y - 1; ++y)
  for (int x = 1; x < ext_mask.X - 1; ++x) {
    cauto mask_pix = ext_mask[x, y];
    cont_if (mask_pix == Pal8::mask_invisible);

    #define set_white(x0, y0) if (ext_mask[x0, y0] == Pal8::mask_invisible) { \
      ret.image().fast_set(x0, y0, Pal8::white, {}); \
      ret.mask().fast_set(x0, y0, Pal8::mask_visible, {}); \
    }
    set_white(x+1, y+0);
    set_white(x-1, y+0);
    set_white(x+0, y-1);
    set_white(x+0, y+1);
    #undef set_white
  } // for x/y

  ret.set_generated(true);
  ret.set_path(src.get_path() + ".extended");
  return ret;
}

cr<Shared<Anim>> make_light_mask(cr<Str> src, cr<Str> dst) {
  auto dst_anim = new_shared<Anim>();
  auto src_anim = anim_mgr::find_anim(src);
  assert(src_anim);

  *dst_anim = *src_anim;
  dst_anim->set_name(dst);
  // замена рисунка спрайта на обведёные контуры
  for (crauto frames: dst_anim->get_frames()) {
    for (crauto _direct: frames->get_directions()) {
      // допустимое преобразование:
      rauto direct = ccast<Direct&>(_direct);
      crauto sprite_for_contour = *direct.sprite.lock();

      direct.offset += -Vec(1, 1);
      direct.sprite = hpw::sprites.push(
        sprite_for_contour.get_path() + ".contour",
        new_shared<Sprite>(extract_contour(sprite_for_contour))
      );
    } // for directs
  } // for frames

  // закинуть новую анимацию в банк
  anim_mgr::add_anim(dst, dst_anim);
  return anim_mgr::find_anim(dst);
}

} // anim_mgr ns
