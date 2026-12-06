#include "pch.hpp"
#include "scene-vvcard-test.hpp"

#include "engine/physic/phys.hpp"
#include "game/vvcard/vvcard.hpp"
#include "game/core/messages.hpp"
#include "game/core/scenes.hpp"
#include "game/core/canvas.hpp"
#include "game/input/keys.hpp"


struct Obj {
  Phys phys {};
  Timer frame_time {1};
  constx uint FRAMES {3};
  uint frame {};
  int layer {};

  void update(Delta_time dt) {
    phys.update(dt);
    frame = (frame + frame_time.update(dt)) % FRAMES;
  }
};

struct Scene_vvcard_test::Impl {
  bool _legacy_render {false};
  constx uint OBJECTS_MAX = 500'000u;
  constx uint OBJECTS_DEF = 250u;
  constx uint OBJECTS_MIN = 0u;
  size_t _objects_count {0};
  Vector<Obj> _objects {};

  Impl() {
    print_inputs();
    reset_objects(OBJECTS_DEF);
  }

  void print_inputs() {
    hpw::message_mgr->text(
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
    if (is_pressed_once(hpw::keycode::escape)) hpw::scene_mgr.back();
  
    for (rauto o: _objects)
      o.update(dt);
  }

  void change_mode() {
    _legacy_render = !_legacy_render;
    hpw::message_mgr->text(U"Рендерер: " +
      utf32(_legacy_render ? U"старый" : U"новый"));
  }

  void reset_objects(uint new_objs) {
    _objects_count = new_objs;
    if (_objects_count >= OBJECTS_MAX)
      _objects_count = OBJECTS_MIN;

    _objects.clear();
    _objects.resize(_objects_count);
    
    hpw::message_mgr->text(U"Объектов на экране: " +
      n2s<utf32>(_objects.size()));
  }

  void draw(Image& dst) const {
    vvcard::add(vvcard::cmd::fill{});
    vvcard::add(vvcard::cmd::invert{});
    vvcard::add(vvcard::cmd::brightness{-49});

    for (rauto o: _objects) {
      // TODO vcard draw objs
    }

    vvcard::flush(dst);
  }
}; // Impl

MAKE_SCENE_CLASS_IMPL(Scene_vvcard_test)
