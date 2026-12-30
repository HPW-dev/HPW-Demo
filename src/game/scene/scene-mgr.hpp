#pragma once
#include <optional>
#include "engine/graphic/image/image-fwd.hpp"
#include "util/mem-types.hpp"
#include "util/num-types.hpp"
#include "util/macro.hpp"
#include "util/str.hpp"


class Scene;

// управление сценами
namespace scene_mgr {

struct Status {
  bool came_back: 1 {};  // было возвращение из сцены
  bool next_scene: 1 {}; // был переход в новую сцену
  bool empty: 1 {true};  // сцены кончились
};

void add(cr<Shared<Scene>> scene); // добавить новую сцену
void add(cr<Str> name);  // добавить новую сцену по названию
void draw(Image& dst);
void back(uint count=1); // вернуться обратно по стеку сцен <count> раз
void clear();
[[nodiscard]] bool update(Delta_time dt); // @return false если сцены кончились
[[nodiscard]] cr<Status> status();
[[nodiscard]] Shared<Scene> current();
[[nodiscard]] Strs names(); // имена имеющихся сцен
[[nodiscard]] std::optional<Str> current_scene_name(); // имя текущей сцены (которая уже работает)

} // scene_mgr ns
