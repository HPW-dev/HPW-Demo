#include "pch.hpp"
#include "cmd-level.hpp"

#include "game/level/level-tutorial.hpp"
#include "game/level/level-empty.hpp"
#include "game/level/level-space.hpp"
#include "game/level/level-mgr.hpp"
#include "game/util/game-archive.hpp"
#include "game/util/anim-mgr.hpp"
#include "game/core/entities.hpp"
#include "game/core/sounds.hpp"


// привязка имён уровней к их конструкторам
static std::unordered_map<Str, level_mgr::Maker> g_game_levels {
#define MAKE_LVL(name) {str_tolower(Str{name::NAME}), []{ return new_shared<name>(); }},
  MAKE_LVL(Level_empty)
  MAKE_LVL(Level_tutorial)
  MAKE_LVL(Level_space)
#undef MAKE_LVL
};

void Cmd_levels::exec(cr<Strs> cmd_and_args) {
  Str list = "Avaliable game levels:\n";
  for (crauto [key, maker]: g_game_levels)
    list += "- " + key + '\n';
  m_master->print(list);
}

// перезагрузка ресурсов
static inline void reload_resources() {
  hpw::sound_mgr->shutup();
  init_archive();
  hpw::entity_mgr->clear();
  anim_mgr::load_animations();
  hpw::entity_mgr->register_types();
}

void Cmd_level::exec(cr<Strs> cmd_and_args) {
  raise_if(cmd_and_args.size() < 2, "need more arguments in level command");
  crauto level_name = str_tolower( cmd_and_args.at(1) );
  crauto level_maker = g_game_levels.at(level_name);
  raise_if(!level_maker, "level_maker is null");
  level_mgr::set(level_maker);
  m_master->print("Level \"" + level_name + "\" selected");
}

Strs Cmd_level::command_matches(cr<Strs> cmd_and_args) {
  ret_if(cmd_and_args.size() > 2, Strs{});

  Strs ret;
  cauto cmd_name = cmd_and_args.at(0);

  // отфильтровать пользоватеьский ввод
  if (cmd_and_args.size() == 2) {
    crauto level_name = cmd_and_args.at(1);
    cauto name_filter = [&](cr<decltype(g_game_levels)::value_type> it)
      { return it.first.find(level_name) == 0; };
    for (crauto [name, maker]: g_game_levels | std::views::filter(name_filter))
      ret.push_back(cmd_name + ' ' + name);
    return ret;
  }

  // предложить уровни из списка
  for (crauto [key, maker]: g_game_levels)
    ret.push_back(cmd_name + ' ' + key);
  return ret;
} // command_matches

void Cmd_restart::exec(cr<Strs> cmd_and_args) {
  reload_resources();
  // рестарт текущего уровня
  cauto level_name = str_tolower( level_mgr::level_name() );
  crauto level_maker = g_game_levels.at(level_name);
  raise_if(!level_maker, "level_maker is null");
  level_mgr::set(level_maker);
  m_master->print("Level \"" + level_name + "\" restarted");
}
