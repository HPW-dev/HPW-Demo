#pragma once
#include <functional>
#include <typeinfo>

#include "engine/graphic/image/image-fwd.hpp"
#include "util/num-types.hpp"
#include "util/mem-types.hpp"
#include "util/macro.hpp"
#include "util/str.hpp"

namespace bgp {

// база для создания фонового узора
class Bgp {
public:
  Bgp() = default;
  virtual ~Bgp() = default;
  inline virtual void restart() {}
  inline virtual void update(Delta_time dt) {}
  virtual void draw(Image& dst) const = 0;
};

using Maker = std::function< Unique<Bgp>() >; // конструктор фоновых узоров
[[nodiscard]] Unique<Bgp> make(cr<Str> name); // получить фоновой узор по имениs
[[nodiscard]] Strs all_names();               // узнать какие есть названия фонов
void registrate(cr<Str> name, Maker maker);   // добавить фон в базу фонов

// класс для автодобавления узора в список узоров
template <class BGP> struct Registrator {
  inline Registrator(cr<Str> name = typeid(BGP).name()) {
    registrate(name, []()->Unique<Bgp> { return new_unique<BGP>(); } );
  }
};

} // bgp ns

#define BGP_REG_MAKER(CLASS_NAME) Registrator<CLASS_NAME> CONCAT(_reg_for__, CLASS_NAME) (STRINGIFY(CLASS_NAME));
