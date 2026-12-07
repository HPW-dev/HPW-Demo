#include "pch.hpp"
#include "microfont-mono.hpp"
#include "engine/graphic/sprite/sprite.hpp"
#include "engine/graphic/image/image-io.hpp"
#include "engine/graphic/image/image.hpp"
#include "engine/graphic/util/graphic-util.hpp"
#include "game/util/resource-helper.hpp"

struct Glyph {
  Veci offset {};
  Sprite spr {};
};

struct Microfont_mono::Impl {
  Microfont_mono& _master;
  std::array<Glyph, 128> _glyphs {};

  inline Impl(Microfont_mono& master, cr<Str> path)
  : _master {master} {
    cauto config = json_from_res(path);
    assert(!config.empty());

    cauto glyph_node = config["glyph"];
    assert(!glyph_node.empty());
    cauto w = glyph_node["w"].get<int>();
    cauto h = glyph_node["h"].get<int>();
    cauto space_w = glyph_node["space_w"].get<int>();
    cauto space_h = glyph_node["space_h"].get<int>();
    _master.set_w(w);
    _master.set_h(h);
    _master.set_space(Veci(space_w, space_h));

    cauto glyphs_image_path = config["glyphs_file"].get<Str>();
    assert(!glyphs_image_path.empty());
    cauto glyphs_file = load_res(glyphs_image_path);
    Image glyphs_image;
    load(glyphs_image, glyphs_file.data);

    cauto grid_node = config["grid"];
    assert(!grid_node.empty());
    cauto grid_x = grid_node["w"].get<int>();
    cauto grid_y = grid_node["h"].get<int>();
    cauto grid_space = grid_node["space"].get<int>();

    std::size_t charcode = 0;
    cfor (x, grid_x)
    cfor (y, grid_y) {
      break_if(charcode >= _glyphs.size());
      Glyph glyph;
      glyph.spr.init(w, h);
      glyph.spr.image().fill(Pal8::white);

      Veci pos(x * (w + grid_space), y * (h + grid_space));
      const Recti rect(pos, Veci(w, h));
      auto tile = cut(glyphs_image, rect, Image_get::NONE);

      cfor (ty, h)
      cfor (tx, w) {
        const bool is_letter = tile.get(tx, ty).val > 127;
        glyph.spr.mask().fast_set(tx, ty,
          is_letter ? Pal8::mask_visible : Pal8::mask_invisible, {});
      }

      _glyphs.at(charcode) = std::move(glyph);
      ++charcode;
    }

    // Реализация TODO: смещения глифов из JSON
    if (config.contains("offsets")) {
      for (cauto& item : config["offsets"]) {
        cauto ch_str = item["char"].get<Str>();
        if (!ch_str.empty()) {
          const auto code = static_cast<unsigned char>(ch_str[0]);
          if (code < _glyphs.size()) {
            _glyphs[code].offset.x = item.value("x", 0);
            _glyphs[code].offset.y = item.value("y", 0);
          }
        }
      }
    }
  }

  inline void draw(Image& dst, const Veci pos, utf32sv txt, blend_pf bf, const int opt) const {
    assert(dst);
    return_if(txt.empty());
    int posx = pos.x;
    int posy = pos.y;
    
    for (uint limit = 0; auto ch: txt) {
      ++limit;

      // столько текста на экран не влезет
      break_if(limit >= 8'580);

      // пропуск строки
      if (ch == U'\n') {
        posy += _master.h() + _master.space().y;
        posx = pos.x;
        continue;
      }
      // \r возврат каретки
      if (ch == '\r') {
        posx = pos.x;
        continue;
      }

      cauto glyph = _glyphs.at(ch < _glyphs.size() ? ch : 127);
      insert(dst, glyph.spr, {posx + glyph.offset.x, posy + glyph.offset.y}, bf, opt);
      posx += _master.w() + _master.space().x;
    } // for text size
  }
};

Microfont_mono::Microfont_mono(cr<Str> path): _impl {new_unique<Impl>(*this, path)} {}
Microfont_mono::~Microfont_mono() {}
void Microfont_mono::draw(Image& dst, const Veci pos, utf32sv txt, blend_pf bf, const int opt) const
  { _impl->draw(dst, pos, txt, bf, opt); }
