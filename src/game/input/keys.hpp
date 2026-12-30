#pragma once
#include <array>
#include "util/unicode.hpp"
#include "util/vector-types.hpp"
// @file абстракция нажатых клавишь

namespace hpw {

enum class keycode {
  error = 0,
  up,
  down,
  left,
  right,
  focus,       // замедление вращения и концетрация огня
  shoot,       // выстрел вперёд
  bomb,        // заюзать белого
  mode,        // смена режима чего-либо
  escape,
  enable,      // enter

  reset,       // дебажный перезапуск
  fast_forward,// быстрая перемотка
  debug,       // режим отладки
  console,     // открыть командную консоль
  text_delete, // для стирания текстового ввода
  fps,         // показ фпс
  fulscrn,     // открыть на весь экран
  screenshot,  // сделать скриншот

  max_code // всегда держи это снизу списка
}; // Keycode

struct Key {
  bool cur  : 1 {};
  bool prev : 1 {};
};

using Keys = std::array<Key, scast<std::size_t>(keycode::max_code)>;
// таблица с текущими и прошлыми нажатыми клавишами
inline Keys keys {};
// факт нажатия нажатия любой клавиши
inline bool any_key_pressed {};

} // npw ns

//! коды и системные имена клавишь
struct Keys_info {
  struct Item {
    hpw::keycode hpw_key {}; // игровой код клавиши
    utf32 name {}; // системное имя клавиши
    int scancode {}; // сканкод клавиши с клавиатуры
  };
  Vector<Item> keys {};

  cp<Item> find(hpw::keycode hpw_key) const;
}; // Keys_info

namespace hpw {
  // таблица соответствия игровых клавишь и системных сканкодов
  inline Keys_info keys_info {};
}

// установить код нажатой кнопки
void press(hpw::keycode code);
// отпустить кнопку
void release(hpw::keycode code);
// сбросить данные о нажатиях
void clear_keys();
// перенести текущие нажатия в предыдущие
void keys_cur_to_prev();
// узнать что кнопка нажата
bool is_pressed(hpw::keycode code);
// узнать что кнопка нажата один раз
bool is_pressed_once(hpw::keycode code);
// узнать что любая из кнопок нажата
[[nodiscard]] bool is_any_key_pressed();
// Узнать название кнопки. Если не выйдет, вернёт "??"
utf32 get_key_name(hpw::keycode key);
