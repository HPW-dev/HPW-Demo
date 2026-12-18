#include "pch.hpp"
#include "scene-game.hpp"

#include "scene-game-pause.hpp"
#include "game/util/post-effect/game-post-effects.hpp"
#include "game/util/post-effect/post-effects.hpp"
#include "game/util/virt-joystick.hpp"
#include "game/util/lag-detector.hpp"
#include "game/util/score-table.hpp"
#include "game/util/anim-mgr.hpp"
#include "game/util/cmd/cmd.hpp"
#include "game/util/camera.hpp"
#include "game/util/sync.hpp"
#include "game/scene/common/scene-loading.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/replay/replay.hpp"
#include "game/hud/hud-util.hpp"
#include "game/core/core.hpp"
#include "game/core/user.hpp"
#include "game/core/common.hpp"
#include "game/core/sounds.hpp"
#include "game/core/canvas.hpp"
#include "game/core/graphic.hpp"
#include "game/core/fonts.hpp"
#include "game/core/entities.hpp"
#include "game/core/huds.hpp"
#include "game/core/tasks.hpp"
#include "game/core/debug.hpp"
#include "game/input/keys.hpp"
#include "game/level/level-tutorial.hpp"
#include "game/level/level-space.hpp"
#include "game/level/level-mgr.hpp"
#include "game/entity/player/player-dark.hpp"
#include "game/entity/collider/collider.hpp"
#include "game/entity/util/entity-util.hpp"
#include "game/entity/util/mem-map.hpp"
#include "engine/graphic/util/graphic-util.hpp"
#include "engine/graphic/util/util-templ.hpp"
#include "engine/sound/sound-mgr.hpp"
#include "engine/physic/phys.hpp"
#include "port/port.hpp"

#ifdef DEBUG
#include "game/scene/common/scene-debug.hpp"
#include "game/level/level-empty.hpp"
#include "game/util/dbg-plots.hpp"
//#include "game/level/level-collision-test.hpp"
//#include "game/level/level-debug-1.hpp"
//#include "game/level/level-debug-2.hpp"
//#include "game/level/level-debug-3.hpp"
//#include "game/level/level-debug-bullets.hpp"
#else
#include "game/scene/options/scene-graphic.hpp"
#endif


void Scene_game::init_levels() {
  // запустить только один уровень при отладке
  #ifdef DEBUG
  if (hpw::empty_level_first) {
    level_mgr::init(level_mgr::Makers {
      []{ return new_shared<Level_empty>(); }
    } ); 
    return;
  }
  #endif

  if (m_start_tutorial) { // начать с туториала
    level_mgr::init(level_mgr::Makers{
      [] { return new_shared<Level_tutorial>(); }
    });
    return;
  }

  // стандартный порядок уровней
  level_mgr::init(level_mgr::Makers{
    [] { return new_shared<Level_space>(); },
    //[] { return new_shared<Level_1>(); },
    #ifdef DEBUG
    //[] { return new_shared<Level_debug_bullets>(); },
    //[] { return new_shared<Level_debug_1>(); },
    //[] { return new_shared<Level_debug_2>(); },
    //[] { return new_shared<Level_debug_3>(); },
    //[] { return new_shared<Level_empty>(); },
    //[] { return new_shared<Level_collision_test>(); },
    #endif
  });
} // init_levels

struct Scene_game::Impl {
  Scene_game& m_master;
  #ifdef DEBUG
  Dbg_plots m_dbg_plots {};
  #endif

  inline explicit Impl(Scene_game& master): m_master {master} {}

  inline void update(Delta_time dt) {
    #ifdef DEBUG
    if (graphic::draw_plots)
      m_dbg_plots.update(dt);
    #endif
  }

  inline void post_draw(Image& dst) const {
    #ifdef DEBUG
    if (graphic::draw_plots)
      m_dbg_plots.draw(dst);
    #endif
  }
}; // Impl

static void common_preparations() {
  // сбросить общий счётчик тиков
  hpw::global_ticks = 0;
  
  // дополнительная подготовка игры:
  clear_entity_uid();
  hpw::clear_score();

  // зажатые кнопки отпустить
  hpw::any_key_pressed = false;
  clear_keys();
}

Scene_game::Scene_game(const bool start_tutorial)
: m_start_tutorial {start_tutorial}
, m_impl {new_unique<Impl>(*this)}
{
  level_mgr::tutorial_first = start_tutorial;

  common_preparations();

  if (replay::enabled // если реплеи разрешено писать и...
  && (replay::current_state() != replay::state::playing)) //...если реплей уже не смотрят
    replay::start_recording(replay::generate_path(), this->name());

  init_shared<Effect_mgr>(graphic::post_effects);
  init_entitys();
  anim_mgr::load_animations();

  hpw::entity_mgr->register_types();
  init_levels();
  init_shared(graphic::camera);

  // когда игра грузиться, она думает что лагает
  graphic::render_lag = false;
  reset_lag_detector();

  // на средних настройках закэшировать вспышки перед запуском игры
  if (graphic::config.light_quality == Light_quality::medium)
    cache_light_spheres();
  graphic::hud = make_hud(graphic::cur_hud);
  hpw::save_last_replay = false;
  hpw::sound_mgr->shutup();
} // c-tor

Scene_game::~Scene_game() {
  hpw::sound_mgr->shutup();
  if (graphic::get_fast_forward())
    graphic::set_fast_forward(false);
  replay::stop();
  graphic::post_effects = {};
  hpw::entity_mgr = {};
  graphic::camera = {};
  hpw::hitbox_layer = {};
  level_mgr::clear();
  anim_mgr::clear();
} // d-tor

void Scene_game::update(const Delta_time dt) {
  assert(dt == hpw::target_tick_time);
  m_impl->update(dt);

  // input:
  if (is_pressed_once(hpw::keycode::escape))
    scene_mgr::add(new_shared<Scene_game_pause>());
  #ifdef DEBUG
    if (is_pressed_once(hpw::keycode::debug))
      scene_mgr::add(new_shared<Scene_debug>());
    if (is_pressed_once(hpw::keycode::fast_forward))
      graphic::set_fast_forward( !graphic::get_fast_forward() );
  #endif

  level_mgr::update(get_level_vel(), dt);
  if (level_mgr::end_of_levels) {
    scene_mgr::back(3); // cur->loading screen->diffuculty->main menu
    log_debug << "уровни кончились, выход из сцены игры";
  }

  if (graphic::hud)
    graphic::hud->update(dt);
  hpw::entity_mgr->update(dt);
  graphic::camera->update(dt);
  graphic::post_effects->update(dt);
} // update

void Scene_game::draw(Image& dst) const {
  level_mgr::draw(dst);
  hpw::task_mgr.draw_post_bg(dst);
  hpw::entity_mgr->draw(dst, graphic::camera->get_offset());
  level_mgr::draw_upper_layer(dst);
  graphic::post_effects->draw(dst);
  if (graphic::hud)
    graphic::hud->draw(dst);
  post_draw(dst);
} // draw

void Scene_game::init_entitys() {
  // для показа хитбоксов
  init_shared(hpw::hitbox_layer, graphic::canvas.X, graphic::canvas.Y);
  init_unique(hpw::entity_mgr);
}

void Scene_game::post_draw(Image& dst) const {
  if (graphic::draw_hitboxes) { // показать хитбоксы
    insert<&blend_no_black>(dst, *hpw::hitbox_layer, {});
    hpw::hitbox_layer->fill(Pal8::black);
  }
  if (graphic::show_grids) // сетки системы коллизий
    hpw::entity_mgr->debug_draw(dst);
  if (graphic::show_virtual_joystick) // нажимаемые кнопки
    draw_virtual_joystick(dst);
  if (hpw::show_entity_mem_map) // память занятая объектами
    draw_entity_mem_map(dst, Vec(5, 5));
  m_impl->post_draw(dst);
}

Vec Scene_game::get_level_vel() const {
  cauto player = hpw::entity_mgr->get_player();
  ret_if (player, player->phys.get_vel());
  return {};
}
