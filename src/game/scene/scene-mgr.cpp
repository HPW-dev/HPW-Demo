#include "pch.hpp"
#include "scene-mgr.hpp"

#include "util/action.hpp"
#include "scene-util.hpp"
#include "scene.hpp"


namespace scene_mgr {

using Scenes = Vector<Shared<Scene>>;
static Status g_status {};
static Scenes g_scenes {};
static std::queue<Action> g_actions {};


void add(cr<Shared<Scene>> scene) {
  assert(scene);

  g_actions.emplace([&, scene]{
    g_scenes.emplace_back(std::move(scene));
    g_status.next_scene = true;
    g_status.empty = false;
  });
}

void add(cr<Str> name) {
  try {
    add(find_scene(name));
  } catch (...) {
    raise("error while going to scene \"" + name + "\"");
  }
}

bool update(Delta_time dt) {
  ret_if (g_scenes.empty() && g_actions.empty(), false);

  g_status.next_scene = false;
  g_status.came_back = false;

  while (!g_actions.empty()) {
    g_actions.front()();
    g_actions.pop();
  }
  g_status.empty = g_scenes.empty();

  cauto cur = current();
  ret_if (!cur, false);
      
  cur->update(dt);
  return true;
}

void draw(Image& dst) {
  ret_if (g_scenes.empty());
  cauto cur = current();
  assert(cur);
  cur->draw(dst);
}

void back(uint count) {
  cfor (i, count) {
    g_actions.emplace ( [&] {
      if (!g_scenes.empty()) {
        g_scenes.pop_back();
        g_status.came_back = true;
      } else {
        g_status.empty = true;
      }
    } );
  }
}

Shared<Scene> current() {
  ret_if (!g_scenes.empty(), g_scenes.back());
  return {};
}

Strs names() {
  Strs ret;
  for (crauto scene: g_scenes)
    ret.emplace_back(scene->name());
  return ret;
}

cr<Status> status() { return g_status; }

void clear() {
  g_status.came_back = false;
  g_status.next_scene = false;
  g_status.empty = true;
  g_actions = {};
  g_scenes.clear();
}

std::optional<Str> current_scene_name() {
  cauto cur = current();
  ret_if (cur, cur->name());
  return {};
}

} // scene_mgr ns
