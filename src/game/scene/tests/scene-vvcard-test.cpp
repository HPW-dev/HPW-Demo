#include "pch.hpp"
#include "scene-vvcard-test.hpp"

#include "engine/graphic/util/graphic-util.hpp"
#include "engine/graphic/util/util-templ.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/util/sprite-helper.hpp"
#include "game/util/vec-helper.hpp"
#include "game/util/message.hpp"
#include "game/util/sync.hpp"
#include "engine/physic/phys.hpp"
#include "game/vvcard/vvcard.hpp"
#include "game/core/canvas.hpp"
#include "game/core/fonts.hpp"
#include "game/core/core.hpp"
#include "game/input/keys.hpp"
#include "game/bgp/bgp.hpp"


constexpr auto AREA_X = graphic::width;
constexpr auto AREA_Y = graphic::height;

struct Obj {
  Phys phys {};
  Timer frame_time {1};
  constx uint FRAMES {5};
  uint frame {};
  int layer {};
  blend_pf bf {&blend_past};

  void update(Delta_time dt) {
    phys.update(dt);
    frame = (frame + frame_time.update(dt)) % FRAMES;
    
    // отскок:
    cauto pos = phys.get_pos();
    cauto vel = phys.get_vel();
    if (pos.x < 0      ) { phys.set_pos({0,        pos.y   }); phys.set_vel({-vel.x,  vel.y}); }
    if (pos.y < 0      ) { phys.set_pos({pos.x,    0       }); phys.set_vel({ vel.x, -vel.y}); }
    if (pos.x >= AREA_X) { phys.set_pos({AREA_X-1, pos.y   }); phys.set_vel({-vel.x,  vel.y}); }
    if (pos.y >= AREA_Y) { phys.set_pos({pos.x,    AREA_Y-1}); phys.set_vel({ vel.x, -vel.y}); }
  }
};

struct Scene_vvcard_test::Impl {
  bool _legacy_render {false};
  constx uint OBJECTS_MAX = 500'000u;
  constx uint OBJECTS_DEF = 250u;
  constx uint OBJECTS_MIN = 0u;
  size_t _objects_count {0};
  Vector<Obj> _objects {};
  std::unordered_map<uint, cp<Sprite>> _frames {};
  Unique<bgp::Bgp> _bg_effect {};

  Impl() {
    _bg_effect = bgp::make("bgp_liquid");
    init_frames();
    reset_objects(OBJECTS_DEF);
    print_inputs();
  }

  void print_inputs() {
    message::add (
      U"Управление:\n"
      U"  " + get_key_name(hpw::keycode::left)  + U"/"
            + get_key_name(hpw::keycode::right) + U" - Режим рендера\n"
      U"  " + get_key_name(hpw::keycode::up)    + U"/"
            + get_key_name(hpw::keycode::down)  + U" - Увел./Умень. на 250 число объектов на экране\n"
    );
  }

  void update(const Delta_time dt) {
    if (is_pressed_once(hpw::keycode::left))   change_mode();
    if (is_pressed_once(hpw::keycode::right))  change_mode();
    if (is_pressed_once(hpw::keycode::up))     reset_objects(_objects_count + 250);
    if (is_pressed_once(hpw::keycode::down))   reset_objects(_objects_count - 250);
    if (is_pressed_once(hpw::keycode::escape)) scene_mgr::back();
  
    for (rauto o: _objects)
      o.update(dt);
    
    _bg_effect->update(dt);
  }

  void change_mode() {
    _legacy_render = !_legacy_render;
    message::add(U"Рендерер: " + utf32(_legacy_render ? U"старый" : U"новый"));
  }

  void reset_objects(uint new_objs) {
    _objects_count = new_objs;
    if (_objects_count >= OBJECTS_MAX)
      _objects_count = OBJECTS_MIN;

    _objects.clear();
    _objects.resize(_objects_count);

    for (rauto o: _objects) {
      // рандомная раскидка по экрану
      o.phys.set_pos(rnd_screen_pos_safe());
      // случайный вектор движения
      o.phys.set_vel(rand_normalized_stable());
      o.phys.set_speed(rndr(0, 4.0_pps));
      // случайный кадр
      o.frame_time = Timer(rndr(0.5, 1.0));
      o.frame_time.randomize_stable();
      o.frame = rndu(Obj::FRAMES-1);
    }
  }

  void init_frames() {
    _frames[0] = &find_sprite_safe("graphic/images/gameplay/bullets/blinker/1.png");
    _frames[1] = &find_sprite_safe("graphic/images/gameplay/bullets/blinker/2.png");
    _frames[2] = &find_sprite_safe("graphic/images/gameplay/bullets/blinker/3.png");
    _frames[3] = &find_sprite_safe("graphic/images/gameplay/bullets/blinker/4.png");
    _frames[4] = &find_sprite_safe("graphic/images/gameplay/bullets/blinker/5.png");
  }

  [[nodiscard]] cp<Sprite> get_frame(uint frame) const {
    cauto res = _frames.at(frame);
    assert(res);
    return res;
  }

  void draw_legacy(Image& dst) const {
    #ifdef DEBUG
      dst.fill(Pal8(18));
    #else
      _bg_effect->draw(dst);
    #endif

    for (rauto o: _objects)
      insert(dst, *get_frame(o.frame), o.phys.get_pos());

    // показать фпс
    cauto fps_txt = U"FPS " + n2s<utf32>(graphic::cur_fps, 1) + U'\n'
                  + U"UPS " + n2s<utf32>(hpw::cur_ups, 0) + U'\n'
                  + U"OBJ " + n2s<utf32>(_objects_count);
    cauto fps_pos = get_screen_center() + Vec(-50, 0);
    assert(graphic::font);
    const Veci pos(std::round(fps_pos.x), std::round(fps_pos.y));
    // фоновой прямоугольник
    {
      cauto rect_border = 8;
      const Veci border(rect_border, rect_border);
      cauto bg = Recti(pos - border, graphic::font->text_size(fps_txt) + border*2);
      draw_rect_filled<blend_readable>(dst, bg, Pal8::black);
    }
    graphic::font->draw(dst, pos, fps_txt, &blend_max);
  }

  void draw_vvcard(Image& dst) const {
    #ifdef DEBUG
      vvcard::add(vvcard::cmd::fill{Pal8(18)}, vvcard::LAYER_LOWER);
    #else
      _bg_effect->draw(dst);
    #endif

    for (rauto o: _objects) {
      vvcard::add(vvcard::cmd::sprite{
        .spr = get_frame(o.frame),
        .pos = o.phys.get_pos(),
        .bf = blend_past,
        .flag_lag_blink = true,
      });
    }

    // показать фпс
    vvcard::add(
      vvcard::cmd::text{
        .txt = U"FPS " + n2s<utf32>(graphic::cur_fps, 1) + U'\n'
             + U"UPS " + n2s<utf32>(hpw::cur_ups, 0) + U'\n'
             + U"OBJ " + n2s<utf32>(_objects_count),
        .pos = get_screen_center() + Vec(-50, 0),
        .bf = &blend_max,
        .rect_color = Pal8::black,
        .rect_bf = &blend_readable,
        .rect_border = 8,
      },
      vvcard::LAYER_HIGHER
    );

    vvcard::flush(dst);
  }

  void draw(Image& dst) const {
    if (_legacy_render)
      draw_legacy(dst);
    else
      draw_vvcard(dst);
  }
}; // Impl

MAKE_SCENE_CLASS_IMPL(Scene_vvcard_test)
