#include "pch.hpp"
#include "scene-epge-list.hpp"

#include "engine/graphic/epge/epge-util.hpp"
#include "game/menu/advanced-text-menu.hpp"
#include "game/menu/item/text-item.hpp"
#include "game/menu/item/list-item.hpp"
#include "game/menu/menu-util.hpp"
#include "game/util/palette-helper.hpp"
#include "game/util/glass-ball.hpp"
#include "game/util/locale.hpp"
#include "game/scene/scene-mgr.hpp"
#include "scene-epge-config.hpp"
#include "scene-test-image.hpp"
#include "game/core/epges.hpp"
#include "game/input/keys.hpp"


struct Scene_epge_list::Impl {
  Unique<Advanced_text_menu> _menu {};
  bool _need_bottom_item {}; // переходит на нижний пункт меню
  Glass_ball _gb {};

  inline explicit Impl() {
    init_menu();
  }

  inline void update(const Delta_time dt) {
    assert(_menu);

    if (is_pressed_once(hpw::keycode::escape))
      exit_from_scene();

    if (_need_bottom_item) {
      _menu->next_item();
      _need_bottom_item = false;
    }

    _menu->update(dt);
    _gb.update(dt);
  }

  inline void draw(Image& dst) const {
    draw_test_image(dst);
    
    assert(_menu);
    _menu->draw(dst);

    _gb.draw(dst);
  }

  inline static void exit_from_scene() {
    scene_mgr::back();
  }

  inline void init_menu() {
    Menu_items menu_items;

    // накидать названий эффектов в меню
    cauto epge_list = avaliable_epges();
    for (crauto name: epge_list) {
      cauto epge = make_epge(name);
      assert(epge);
      cauto desc = epge->desc();

      menu_items.push_back( new_shared<Menu_text_item>(
        epge->localized_name(),
        [_name=name]{
          scene_mgr::back();
          auto new_epge = make_epge(_name);
          assert(new_epge);
          scene_mgr::add( new_shared<Scene_epge_config>(new_epge.get()) );
          graphic::epges.emplace_back(std::move(new_epge));
        },
        []{ return utf32{}; },
        desc
      ) );
    } // for epge_list

    menu_items.push_back( make_menu_separator(&_need_bottom_item) );
    menu_items.emplace_back(get_test_image_list());
    menu_items.emplace_back(palette_list_item());
    // Exit item
    menu_items.emplace_back(new_shared<Menu_text_item>( get_locale_str("common.exit"), []{ exit_from_scene(); } ));

    Advanced_text_menu_config config;
    config.bf_border = &blend_avr_max;
    config.bf_bg = &blend_readable;
    init_unique(_menu, get_locale_str("epge.list_title"), menu_items,
      Rect{30, 10, 350, 300}, config);
  }
}; // Impl

Scene_epge_list::Scene_epge_list(): impl {new_unique<Impl>()} {}
Scene_epge_list::~Scene_epge_list() {}
void Scene_epge_list::update(const Delta_time dt) { impl->update(dt); }
void Scene_epge_list::draw(Image& dst) const { impl->draw(dst); }
