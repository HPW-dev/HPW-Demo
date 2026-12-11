#include "pch.hpp"
#include "scene-loading.hpp"

#include "game/scene/scene-mgr.hpp"
#include "engine/graphic/util/graphic-util.hpp"
#include "engine/graphic/util/util-templ.hpp"
#include "engine/graphic/effect/dither.hpp"
#include "engine/graphic/sprite/sprite.hpp"
#include "engine/graphic/image/image.hpp"
#include "game/util/resource-helper.hpp"
#include "game/util/locale.hpp"
#include "game/core/sprites.hpp"
#include "game/core/fonts.hpp"


static Image make_loading_screen(cr<Image> bg_image) {
  assert(bg_image);
  Image dst(bg_image.X, bg_image.Y);

  // нарисовать фон
  insert_fast(dst, bg_image);
  // задизерить
  if ((rndu_fast() % 10) >= 5)
    fast_dither_bayer16x16_4bit(dst);

  // нарисовать надпись с затенением
  cauto loading_txt = get_locale_str("common.loading");
  Image txt_overlay(dst.X, dst.Y, Pal8::black); // верхний белый слой текста
  Vec font_pos (
    (txt_overlay.X - graphic::font->text_width(loading_txt)) / 2.0,
    (txt_overlay.Y / 5.0) * 4
  );
  graphic::font->draw(txt_overlay, font_pos, loading_txt, &blend_max);

  Image txt_shadow(txt_overlay); // нижний слой с тенью текста
  apply_invert(txt_shadow);
  expand_color_8(txt_shadow, Pal8::black); // расширить контур тени
  expand_color_8(txt_shadow, Pal8::black);
  // нарисовать сначала тень, а поверх сам шрифт
  insert_fast<&blend_min>(dst, txt_shadow);
  insert_fast<&blend_max>(dst, txt_overlay);

  return dst;
}

Scene_loading::Scene_loading(std::function<void ()>&& _scene_maker, bool cursed_bg)
: scene_maker {_scene_maker}
{
  const Str loading_dir = cursed_bg
    ? "graphic/images/loading screens/cursed"
    : "graphic/images/loading screens/normal";

  // найти в ресурсах загруженные картинки с фонами 
  auto bg_names = get_all_res_names(false);
  // удалить всё что не содержит в названии logo
  std::erase_if(bg_names, [loading_dir](cr<Str> src) {
    return src.find(loading_dir) == Str::npos;
  });
  assert(!bg_names.empty());

  cauto bg_name = bg_names.at( rndu_fast(bg_names.size()-1) );
  cauto bg = hpw::sprites.find(bg_name).get();
  assert(bg);
  loading_screen = make_loading_screen(bg->image());
}

void Scene_loading::update(const Delta_time dt) {
  // если сцена отработала, можно вернутся обратно
  if (used) {
    if (time_out-- <= 0) // защита от зацикливания
      scene_mgr::back();
  }

  if (drawed && !used) {
    scene_maker();
    used = true;
  }
}

void Scene_loading::draw(Image& dst) const {
  insert_fast(dst, loading_screen);

  if (frames_needed > 0)
    --frames_needed;
  else
    drawed = true;
}
