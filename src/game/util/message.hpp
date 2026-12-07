#pragma once
#include <utility>
#include <deque>

#include "engine/graphic/image/color-blend.hpp"
#include "engine/graphic/image/image-fwd.hpp"
#include "util/unicode.hpp"
#include "util/action.hpp"


namespace message {

// сообщение для игрового лога на экране
struct Msg {
  using Text_gen = std::function<utf32 ()>;

  Delta_time lifetime {2.5}; // сколько секунд показывать сообщение
  utf32 text {};             // основное сообщение
  Text_gen text_gen {};      // колбэк на получение сообщения
  Action on_end_action {};   // колбэк при завершении показа сообщения
  blend_pf bf {&blend_diff}; // режим смешивания пикселей для сообщения
  Pal8 color {Pal8::white};
  uint blink_delay {};       // если > 1, то сообщение будет мерцать с указанной задержкой
};
using Messages = std::deque<Msg>;

void add(utf32 txt);                 // создаёт обычное сообщение с текстом
void add(Msg&& msg);                 // добавить сообщение
cr<Messages> get_all();        // получить все сообщения
void clear();                        // удалить все сообщения
void set_visible(const bool enable); // управление видимостью сообщений

void update(const Delta_time dt);
void draw(Image& dst);

} // message ns
