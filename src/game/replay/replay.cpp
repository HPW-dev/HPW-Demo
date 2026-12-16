#include "pch.hpp"
#include "replay.hpp"

#include "util/file/serializator.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/util/locale.hpp"
#include "port/port-timer.hpp"
#include "game/core/user.hpp"


namespace replay {

constx std::string_view SIGNATURE = "H.P.W::Replay\r\n"; // сигнатура формата
constx byte CURRENT_VERSION = 4; // текущая версия формата

#pragma pack(push, 1)
struct Header {
  
  byte version = CURRENT_VERSION; // версия формата
  Seed seed {};                   // сид рандома
  u64_t unixtime_start {};        // время начала записи
  u64_t unixtime_end {0};         // время конца записи. Если оно 0, то реплей прервался при записи
  Str scene_name {};              // сцена, с которой начали запись реплея
  utf32 nickname {};              // ник того, кто записывал реплей

  void serialize(Serializator& ar) {
    ar.magic(SIGNATURE);

    ar & version;
    iferror(version < 4, "replay format version < 4");

    ar & unixtime_start & unixtime_end;
    ar & scene_name;
    ar & nickname;
  }
};
#pragma pack(pop)

static state g_state {state::idle};   // текущий статус записи реплея
static Unique<Serializator> g_ser {}; // сериализатор
static Header g_header {};            // заголовок файла реплея для чтения/записи


void stop() {
  // ничё не делать, если ничего не пишется/проигрывается
  ret_if (g_state == state::idle);

  log_debug << "stop recording...";
  g_state = state::idle;
  g_header.unixtime_end = get_unix_time();
  // TODO перезаписать хедер
  g_ser = {}; // дестроктуоры допишут файл и закроют
}

// действия перед началом записи + заполнение хедера
static void prepare_header() {
  // перезапускаем генераторы рандома
  cauto seed = get_rnd_seed();
  set_rnd_seed(seed);

  cauto scene_name = scene_mgr::current_scene_name();
  assert(scene_name);

  // заполнение хедера:
  g_header.seed = seed;
  g_header.unixtime_start = get_unix_time();
  g_header.nickname = hpw::nickname;
  g_header.scene_name = *scene_name;
}

// Применяет данные из хедера. перед этим должен быть вызван play
static void accept_header() {
  // грузим сид
  set_rnd_seed(g_header.seed); 
  // грузим сцену
  scene_mgr::add(g_header.scene_name);
}

void start_recording(cr<Str> file_path) {
  // перед новой записью стопаем текущую
  if (g_state != state::idle)
    stop();

  try {

    log_debug << std::format("recording replay to file '{}'...", file_path);
    g_state = state::recording;
    prepare_header();
    
    // создаём файл для записи
    g_ser = new_unique<Serializator>(file_path, true);
    // хедер
    *g_ser & g_header;
  
  } catch (cr<std::exception> ex) {
    hpw::user_warnings = get_locale_str("warning.replay_recording") + U":\n"
      + utf8_to_32(Str(ex.what()));
    stop();
  } catch (...) {
    hpw::user_warnings = get_locale_str("warning.replay_recording") + U":\n"
      + U"Unknown replay error";
    stop();
  }
}

void play(cr<Str> file_path) {
  // если чё-то записывали, стопаем и пишем новое
  if (g_state == state::recording)
    stop();

  try {

    log_debug << std::format("playing replay from file '{}'...", file_path);
    g_state = state::playing;

    // создаём файл для чтения
    g_ser = new_unique<Serializator>(file_path, false);
    // хедер
    *g_ser & g_header;

    accept_header();

  } catch (cr<std::exception> ex) {
    hpw::user_warnings = get_locale_str("warning.replay_playing") + U":\n"
      + utf8_to_32(Str(ex.what()));
    stop();
  } catch (...) {
    hpw::user_warnings = get_locale_str("warning.replay_playing") + U":\n"
      + U"Unknown replay error";
    stop();
  }
}

state current_state() { return g_state; }

} // replay ns
