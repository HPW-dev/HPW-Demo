#include "pch.hpp"
#include "sprite-helper.hpp"

#include "game/core/sprites.hpp"


cr<Sprite> find_sprite_safe(cr<Str> name) {
  auto spr = hpw::sprites.find(name);
  raise_if(!spr, "sprite \"" << name << "\" not finded");
  return *spr;
}

cr<Image> find_image_safe(cr<Str> name) {
  return find_sprite_safe(name).image();
}
