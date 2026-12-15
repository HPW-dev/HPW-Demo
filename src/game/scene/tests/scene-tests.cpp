#include "pch.hpp"
#include "scene-tests.hpp"

#include "game/scene/common/scene-empty.hpp"
#include "game/scene/tests/scene-interpolation-test.hpp"
#include "game/scene/tests/Scene-qr-generator-test.hpp"
#include "game/scene/tests/scene-input-delay-test.hpp"
#include "game/scene/tests/scene-subpixel-test.hpp"
#include "game/scene/tests/scene-vvcard-test.hpp"
#include "game/scene/tests/scene-random-test.hpp"
#include "game/scene/tests/scene-replay-test.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/util/resource-helper.hpp"
#include "game/util/locale.hpp"
#include "game/input/keys.hpp"
#include "game/menu/menu-from-json.hpp"
#include "game/menu/menu.hpp"
#include "util/file/file.hpp"


struct Scene_tests::Impl {
  Unique<Menu> _menu {};

  inline explicit Impl() { init_menu(); }

  inline void update(const Delta_time dt) {
    if (is_pressed_once(hpw::keycode::escape))
      scene_mgr::back();
    
    assert(_menu);
    _menu->update(dt);
  }

  inline void draw(Image& dst) const {
    assert(_menu);
    _menu->draw(dst);
  }

  inline void init_menu() {
    _menu = menu_from_json(
      json_from_res("scripts/ui/menu/tests.json"),
      Action_table {        
        {"vvcard_test", []{ scene_mgr::add(new_shared<Scene_vvcard_test>()); }},
        {"scene_empty", []{ scene_mgr::add(new_shared<Scene_empty>()); }},
        {"random_test", []{ scene_mgr::add(new_shared<Scene_random_test>()); }},
        {"input_delay_test", []{ scene_mgr::add(new_shared<Scene_input_delay_test>()); }},
        {"interpolation_test", []{ scene_mgr::add(new_shared<Scene_interpolation_test>()); }},
        {"qr_generator_test", []{ scene_mgr::add(new_shared<Scene_qr_generator_test>()); }},
        {"subpixel_test", []{ scene_mgr::add(new_shared<Scene_subpixel_test>()); }},
        {"replay_test", []{ scene_mgr::add(new_shared<Scene_replay_test>()); }},
      }
    );
  }
}; // Impl

MAKE_SCENE_CLASS_IMPL(Scene_tests)
