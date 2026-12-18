#include "pch.hpp"
#include "scene-replay-select.hpp"

#include "game/scene/common/scene-loading.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/replay/replay.hpp"
#include "game/core/common.hpp"
#include "game/menu/item/table-row-item.hpp"
#include "game/menu/table-menu.hpp"
#include "game/util/difficulty-helper.hpp"
#include "game/util/locale.hpp"
#include "game/level/level-tutorial.hpp"
#include "game/input/keys.hpp"
#include "scene-game.hpp"
#include "util/unicode.hpp"


struct Scene_replay_select::Impl {
  Unique<Menu> menu {};
  Vector<replay::Info> _replay_info_table {};

  inline Impl() {
    init_menu();
  }

  inline void update(const Delta_time dt) {
    if (is_pressed_once(hpw::keycode::escape))
      scene_mgr::back();
    menu->update(dt);
  }

  inline void draw(Image& dst) const {
    menu->draw(dst);
  }

  inline void init_menu() {
    load_replays();

    init_unique<Table_menu>( menu,
      get_locale_str("replay.name"),
      Table_menu::Rows {
        Table_menu::Row {.name = get_locale_str("replay.table.player"), .sz = 200},
        Table_menu::Row {.name = get_locale_str("replay.table.date"), .sz = 135},
        Table_menu::Row {.name = get_locale_str("replay.table.difficulty"), .sz = 80},
        Table_menu::Row {.name = get_locale_str("replay.table.score")},
      },
      25,
      generate_rows(),
      get_locale_str("replay.no_replay")
    );
  } // init_menu

  inline Menu_items generate_rows() {
    ret_if(_replay_info_table.empty(), {});
    // сортировать реплеи по дате создания
    std::sort(_replay_info_table.begin(), _replay_info_table.end(),
      &Impl::date_comparator);

    Menu_items ret;
    for (crauto replay_info: _replay_info_table) {
      ret.emplace_back( new_shared<Menu_item_table_row>(
        [replay_info] { // запуск файла реплея
          iferror(replay_info.path.empty(), "отсутствует строка пути к файлу реплея");
          scene_mgr::add(new_shared<Scene_loading>( [replay_info]{
            replay::play(replay_info.path);
          } ));
        },
        Menu_item_table_row::Content_getters {
          [replay_info]->utf32 { return replay_info.nickname; },
          [replay_info]->utf32 { return utf8_to_32(replay_info.recording_start_str); },
          [replay_info]->utf32 { return difficulty_to_str(replay_info.difficulty); },
          [replay_info]->utf32 { return n2s<utf32>(replay_info.score); },
        }
      ) );
    }
    return ret;
  } // generate_rows

  inline void load_replays() {
    cauto replay_files = files_in_dir(hpw::cur_dir + hpw::replays_dir);
    ret_if(replay_files.empty());
    for (crauto replay_file: replay_files) {
      try {
        cauto info = replay::read_info(replay_file);
        if (info.has_value())
          _replay_info_table.push_back(*info);
      } catch (cr<hpw::Error> error) {
        log_error << "не удалось загрузить один из реплеев: " << error.what();
      } catch (...) {
        log_error << "не удалось загрузить один из реплеев";
      }
    }
  } // load_replays

  // для сравнения времени создания реплея
  inline static bool date_comparator(cr<replay::Info> a, cr<replay::Info> b) {
    return a.recording_start > b.recording_start;
  }
}; // impl

Scene_replay_select::Scene_replay_select(): impl {new_unique<Impl>()} {}
Scene_replay_select::~Scene_replay_select() {}
void Scene_replay_select::update(const Delta_time dt) { impl->update(dt); }
void Scene_replay_select::draw(Image& dst) const { impl->draw(dst); }
