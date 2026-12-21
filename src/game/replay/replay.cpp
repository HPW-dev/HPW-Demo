#include "pch.hpp"
#include "replay.hpp"
#include "replay-State.hpp"

#include "game/entity/util/entity-util.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/util/version.hpp"
#include "game/util/locale.hpp"
#include "port/port-timer.hpp"
#include "game/core/common.hpp"
#include "game/core/user.hpp"
#include "game/core/core.hpp"


namespace replay {

// общая подготовка игры при чтении/записи реплея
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

// действия перед началом записи + заполнение хедера
static void prepare_header(cr<Str> scene_name) {
  // перезапускаем генераторы рандома
  auto seed = get_rnd_seed();
  seed.old_seed ^= scast<u32_t>(std::time(nullptr)); // TODO надо перегенерацию нормальную
  set_rnd_seed(seed);

  common_preparations();

  // заполнение хедера:
  g_header.seed = seed;
  g_header.recording_start = get_unix_time();
  g_header.nickname = hpw::nickname;
  g_header.scene_name = scene_name;
  // запоминаем сложность игры
  g_header.difficulty = hpw::difficulty;
  // инфа о версии
  g_header.game_ver = get_game_version();
  g_header.build_name = get_game_build_preset();
}

// Применяет данные из хедера. перед этим должен быть вызван play
static void accept_header() {
  // грузим сид
  set_rnd_seed(g_header.seed); 

  common_preparations();

  // вспоминаем сложность игры
  hpw::difficulty = g_header.difficulty;

  // грузим сцену
  scene_mgr::add(g_header.scene_name);

  // меняемся никами
  hpw::oldnick = hpw::nickname;
  hpw::nickname = g_header.nickname;
}

void start_recording(cr<Str> file_path, cr<Str> scene_name) {
  // перед новой записью стопаем текущую
  if (g_state != State::idle)
    stop();

  try {

    log_debug << std::format("recording replay to file '{}'...", file_path);
    g_state = State::recording;
    prepare_header(scene_name);
    
    // создаём файл для записи
    g_ser = new_unique<Serializator>(file_path, true);
    // хедер
    *g_ser & g_header;
  
  } catch (cr<std::exception> ex) {
    hpw::user_warnings = get_locale_str("replay.error.while_recording") + U":\n"
      + utf8_to_32(Str(ex.what()));
    stop();
  } catch (...) {
    hpw::user_warnings = get_locale_str("replay.error.while_recording") + U":\n"
      + U"Unknown replay error";
    stop();
  }
}

void play(cr<Str> file_path) {
  // если чё-то записывали, стопаем и пишем новое
  if (g_state == State::recording)
    stop();

  try {

    log_debug << std::format("playing replay from file '{}'...", file_path);
    g_state = State::playing;

    // создаём файл для чтения
    g_ser = new_unique<Serializator>(file_path, false);
    // хедер
    *g_ser & g_header;

    accept_header();

  } catch (cr<std::exception> ex) {
    hpw::user_warnings = get_locale_str("replay.error.while_playing") + U":\n"
      + utf8_to_32(Str(ex.what()));
    stop();
  } catch (...) {
    hpw::user_warnings = get_locale_str("replay.error.while_playing") + U":\n"
      + U"Unknown replay error";
    stop();
  }
}

void stop() {
  // ничё не делать, если ничего не пишется/проигрывается
  ret_if (g_state == State::idle);

  // сохраняем время останова
  g_header.recording_end = get_unix_time();

  // пытаемся перезаписать обновлённый хедер
  if (g_state == State::recording && g_ser) {
    try {
      g_ser->seek_write_begin();
      *g_ser & g_header;
    } catch (...) {
      log_error << "не удалось перезаписать заголовок реплея";
    }
  }

  log_debug << "stop recording/playing...";
  g_state = State::idle;

  // грузим обратно свой ник
  if (!hpw::oldnick.empty()) {
    hpw::nickname = hpw::oldnick;
    hpw::oldnick.clear();
  }

  clear_keys();  // убрать залипание
  g_header = {}; // хедер больше не нужен
  g_ser = {};    // дестроктуоры допишут файл и закроют
}

// сейвим сжатые кнопки
static void process_keys(hpw::Keys& input, State state) {
  // тег
  Packet_tag tag = Packet_tag::keys;
  *g_ser & tag;

  // номер пакета кнопок
  Packet_keys pak;
  pak.number = g_header.ticks;
  *g_ser & pak.number;

  // пакуем кнопки
  if (state == State::recording)
    pak.keys = compress_input(input);
  if (state == State::playing && disable_non_game_keys)
    clear_keys(); // сбросить остальные кнопки, чтобы не жать всякие коносли в реплее
  assert(g_ser);
  *g_ser & pak.keys; // одинаковая сериализация для чтения/записи
  if (state == State::playing)
    decompress_input(pak.keys, input);
}

void process_input(hpw::Keys& input) {
  ret_if(g_state == State::idle);

  if (g_ser && g_ser->eof()) {
    log_debug << "конец файла реплея";
    stop();
    return;
  }

  try {
    switch (g_state) {
      case State::idle: break; // игнор
      case State::recording:
      case State::playing: {
        ++g_header.ticks;
        process_keys(input, g_state);
        break;
      }
    }
  } catch (cr<std::exception> ex) {
    hpw::user_warnings = get_locale_str("replay.error.while_playing") + U":\n"
      + utf8_to_32(Str(ex.what()));
    stop();
  } catch (...) {
    hpw::user_warnings = get_locale_str("replay.error.while_playing") + U":\n"
      + U"Unknown replay error";
    stop();
  }
}

State current_state() { return g_state; }

Str generate_path() {
  cauto replay_dir = hpw::cur_dir + hpw::replays_dir;
  cauto clean_nick = sanitize_filename(utf32_to_8(strip_nickname(hpw::nickname, 30)));
  cauto timestamp = format_unix_time_local(get_unix_time(), '-');
  cauto random_id = rndu_fast();
  Str path = std::format("{}{} ({}) - {:X}{}",
    replay_dir, clean_nick, timestamp, random_id, hpw::replay_ext);
  conv_sep(path);
  return path;
}

} // replay ns
