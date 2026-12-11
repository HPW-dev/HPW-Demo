#include "pch.hpp"
#include "scene-locale.hpp"

#include "game/menu/item/table-row-item.hpp"
#include "game/menu/table-menu.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/util/resource-helper.hpp"
#include "game/util/locale.hpp"
#include "game/core/common.hpp"
#include "game/input/keys.hpp"
#include "util/file/file.hpp"


struct Locale_info {
  Str path {};
  utf32 name {};
  utf32 author {};
};

struct Scene_locale_select::Impl {
  Unique<Table_menu> _menu {};
  // промежуточное представление о файлах локализации
  Vector<Locale_info> _locale_infos {};

  inline Impl() {
    load_locale_info();
    init_menu();
  }

  inline void load_locale_info() {
    cauto files = get_all_res_names();
    cauto locale_dir = Str("locales/");
    cauto filter = [locale_dir](cr<Str> fname) {
      bool dir_equ_path = fname.find(locale_dir) == 0;
      bool path_not_dir = fname.size() > locale_dir.size();
      return dir_equ_path && path_not_dir;
    };

    // пойтись по файлам локализаций
    for (crauto path: files | std::views::filter(filter)) {
      try {
        // загрузить инфу об авторе и название локализации
        cauto cfg = json_from_res(path);
        cauto info_node = cfg["info"];

        // засейвить в промежуточное представление
        Locale_info info;
        info.path = path;
        info.name = utf8_to_32(info_node["name"].get<Str>());
        info.author = utf8_to_32(info_node["author"].get<Str>());
        _locale_infos.emplace_back(std::move(info));
      } catch (...) {
        log_info << "проблемы при загрузке локализации в \"" + path + "\"";
      }
    }
  } // load_locale_info

  inline void init_menu() {
    cauto title = U"Язык • Language • 言語 • 언어";
    cauto row_height = 25u;
    cauto elems_empty_txt = get_locale_str("common.empty");
    utf32 translation_str = U"Перевод • Translation • 翻訳";
    utf32 author_str = U"Автор • Author • 著者";
    // переопределить строки хедера, если язык уже выбран
    if (!hpw::first_start) {
      translation_str = get_locale_str("locale_select.translation");
      author_str = get_locale_str("common.author");
    }

    // сортировка по названию:
    std::ranges::stable_sort(_locale_infos, {}, &Locale_info::name);

    // добавление элементов в таблицу:
    Menu_items items;
    for (crauto info: _locale_infos) {
      auto item = new_shared<Menu_item_table_row>(
        [info]{
          load_locale(to_res_path(info.path));
          scene_mgr::back();
        },
        Menu_item_table_row::Content_getters {
          [info]{ return info.name; },
          [info]{ return info.author; },
        }
      );
      
      items.emplace_back(std::move(item));
    }

    Table_menu::Rows rows {{translation_str, 330}, {author_str, 0}};
    init_unique(_menu, title, rows, row_height, items, elems_empty_txt);
  }

  inline void update(const Delta_time dt) {
    if (is_pressed_once(hpw::keycode::escape))
      scene_mgr::back();

    _menu->update(dt);
  }

  inline void draw(Image& dst) const {
    _menu->draw(dst);
  }
}; // impl

Scene_locale_select::Scene_locale_select(): impl {new_unique<Impl>()} {}
Scene_locale_select::~Scene_locale_select() {}
void Scene_locale_select::update(const Delta_time dt) { impl->update(dt); }
void Scene_locale_select::draw(Image& dst) const { impl->draw(dst); }

