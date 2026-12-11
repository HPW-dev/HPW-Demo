#include "pch.hpp"
#include "scene-netplay-menu.hpp"

#include "engine/graphic/image/image.hpp"
#include "scene-connect-by-ipv4.hpp"
#include "scene-create-server.hpp"
#include "scene-find-server.hpp"
#include "game/menu/menu-from-json.hpp"
#include "game/menu/item/item.hpp"
#include "game/menu/menu.hpp"
#include "game/util/resource-helper.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/input/keys.hpp"
#include "util/file/file.hpp"


struct Scene_netplay_menu::Impl {
  Unique<Menu> _menu {};

  inline Impl() {
    _menu = menu_from_json(json_from_res("scripts/ui/menu/netplay menu.json"), Action_table {
      {"goto_find_server_scene",     []{ scene_mgr::add(new_shared<Scene_find_server>()); }},
      {"goto_connect_by_ipv4_scene", []{ scene_mgr::add(new_shared<Scene_connect_by_ipv4>()); }},
      {"goto_create_server_scene",   []{ scene_mgr::add(new_shared<Scene_create_server>()); }},
    } );
  }

  inline void update(const Delta_time dt) {
    if (is_pressed_once(hpw::keycode::escape))
      scene_mgr::back();

    assert(_menu);
    _menu->update(dt);
  }

  inline void draw(Image& dst) const {
    dst.fill(Pal8::black);

    assert(_menu);
    _menu->draw(dst);
  }
}; // Impl 

Scene_netplay_menu::Scene_netplay_menu(): _impl {new_unique<Impl>()} {}
Scene_netplay_menu::~Scene_netplay_menu() {}
void Scene_netplay_menu::update(const Delta_time dt) { _impl->update(dt); }
void Scene_netplay_menu::draw(Image& dst) const { _impl->draw(dst); }
