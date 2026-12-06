#pragma once
#include "engine/graphic/image/image-fwd.hpp"
#include "util/str.hpp"

class Sprite;

// Ищет картинку в банке спрайтов, если нету - взрыв
cr<Image> find_image_safe(cr<Str> name);

// Ищет спрайт, если нету - взрыв
cr<Sprite> find_sprite_safe(cr<Str> name);
