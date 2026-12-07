#include "pch.hpp"
#include "message.hpp"

#include "engine/graphic/util/graphic-util.hpp"
#include "engine/graphic/image/image.hpp"
#include "game/core/fonts.hpp"
#include "game/core/core.hpp"
#include "game/util/sync.hpp"


namespace message {

constx uint LINE_LIMIT = 22;
static Messages m_messages {};
static bool m_visible {true};


// проверяет сообщение на валидность
static void test_message(cr<Msg> msg) {
  assert(!msg.text.empty() || msg.text_gen);
  assert(msg.blink_delay < 1000u);
  assert(msg.blink_delay == 0 || msg.blink_delay > 1);
  assert(msg.lifetime > 0);

  if (msg.color != Pal8::white)
    log_error << "Message_mgr: need impl for other colors";
}

void add(utf32 txt) {
  add( Msg {
    .text = txt,
    .bf = &blend_diff
  } );
}

void add(Msg&& msg) {
  test_message(msg);

  // в консоль тоже показать сообщение
  log_debug << "[MSG] " << utf32_to_8(msg.text +
    U" " + (msg.text_gen ? msg.text_gen() : U""));

  // показывать только определённое число сообщений на экране и не показывать старые
  if (m_messages.size() >= LINE_LIMIT)
    m_messages.pop_front();

  m_messages.emplace_back( std::move(msg) );
}

cr<Messages> get_all() {
  return m_messages;
}

void clear() {
  m_messages.clear();
}

void set_visible(const bool enable) {
  m_visible = enable;
}

void update(const Delta_time dt) {
  assert(dt == hpw::target_tick_time);

  // обновить таймер жизни сообщений и удалить истёкшие
  std::erase_if(m_messages, [dt](rauto msg) {
    bool ret = msg.lifetime <= 0;
    msg.lifetime -= dt;
    
    if (ret && msg.on_end_action)
      msg.on_end_action();

    return ret;
  });
}

void draw(Image& dst) {
  ret_if( !m_visible );

  // определить какую область занимают все сообщения
  utf32 concated;
  for (crauto msg: m_messages) {
    concated += msg.text;

    if (msg.text_gen)
      concated += msg.text_gen();

    concated += U'\n';
  }

  Vec pos = center_point({dst.X, dst.Y}, graphic::font->text_size(concated));

  // нарисовать каждую строку со своими настройками
  for (crauto msg: m_messages) {
    auto text = msg.text;
    if (msg.text_gen)
      text += msg.text_gen();

    // определить мигать текстом, или нет
    bool draw_text = msg.blink_delay == 0;
    if (msg.blink_delay > 1)
      draw_text = (graphic::frame_count % msg.blink_delay) >= (msg.blink_delay / 2);

    if (draw_text)
      graphic::font->draw(dst, pos, text, msg.bf, graphic::frame_count);

    pos.y += graphic::font->text_height(text);
  }
}

} // message ns
