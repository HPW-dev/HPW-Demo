#include "pch.hpp"
#include "replay.hpp"

#include "game/entity/util/entity-util.hpp"
#include "util/file/file.hpp"
#include "util/file/serializator.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/util/locale.hpp"
#include "game/util/version.hpp"
#include "game/input/keys.hpp"
#include "input-compressor.hpp"
#include "game/core/common.hpp"
#include "game/core/user.hpp"
#include "game/core/core.hpp"
#include "port/port-timer.hpp"


namespace replay {

// сигнатура формата
constx std::string_view SIGNATURE = "H.P.W:REPLAY\r\n\x1A\n";
// текущая версия формата
constx u16_t CURRENT_VERSION = 7;
// через сколько тиков (минимум) можно начать сейвить данные синхронизации
constx u64_t MIN_SYNC_PACKET_STEPS = 240 * 10;

struct Header {
  u16_t version = CURRENT_VERSION; // версия формата
  Seed seed {};             // сид рандома
  u64_t recording_start {}; // время начала записи
  u64_t recording_end {};   // время завершения записи
  u64_t ticks {};           // сколько раз сейвились кнопки за весь реплей
  Difficulty difficulty {}; // сложность, на которой играли при записи
  hpw::Score_out score {};  // сколько очков набрали
// переменный размер данных:
  Str scene_name {}; // сцена с которой начали запись реплея
  Str build_name {}; // название билда (stable, 2010)
  Str game_ver {};
  utf32 nickname {}; // ник того, кто записывал реплей

  void serialize(Serializator& ar) {
    ar.magic(SIGNATURE);

    ar & version;
    fail_if(version != CURRENT_VERSION, "replay format version != CURRENT_VERSION");

    ar & seed;
    ar & recording_start & recording_end;
    ar & ticks;
    ar & difficulty;
    ar & score;
// переменный размер данных:
    ar & scene_name;
    ar & build_name & game_ver;
    ar & nickname;
  }
};

enum class Packet_tag : byte {
  unknown = 0, // вылет
  keys,        // delta нажатий
  sync,        // данные для сверки
  eof,         // явный конец реплея
};

#pragma pack(push, 1)
struct Packet_keys {
  u64_t number {}; // связан с g_serialized_keys
  Compressed_input keys {};
};
#pragma pack(pop)

static state g_state {state::idle};   // текущий статус записи реплея
static Unique<Serializator> g_ser {}; // сериализатор
static Header g_header {};            // заголовок файла реплея для чтения/записи
static u64_t g_serialized_keys {};    // сколько паков кнопок прочитали/записали

// общая подготовка игры при чтении/записи реплея
static void common_preparations() {
  // сбросить общий счётчик тиков
  hpw::global_ticks = 0;
  g_serialized_keys = 0;
  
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

std::expected<Info, std::string> read_info(cr<Str> file_path) {
  Str error_msg;
  try {
    Info info;

    // читаем хедер:
    Serializator ar(file_path, false);
    Header header;
    ar & header;

    // режем ник:
    info.nickname = strip_nickname(header.nickname, 20);
    // оформляем временные метки:
    info.recording_start = header.recording_start;
    info.recording_end = header.recording_end;
    info.recording_start_str = format_unix_time_local(header.recording_start);
    if (header.recording_end > header.recording_start) {
      info.recording_duration_str = format_unix_time_duration(
        header.recording_start, header.recording_end);
    } else {
      info.recording_duration_str = "??";
      info.problems.uncompleted = true;
    }
    // sync:
    info.ticks = header.ticks;
    // путь нужен для открытия через меню:
    info.path = file_path; conv_sep(info.path);
    // сложность:
    info.difficulty = header.difficulty;
    // очки
    info.score = header.score;
    // чекаем версию игру
    info.gamever_and_build = header.game_ver + header.build_name;
    info.problems.diff_gamever = (header.game_ver != get_game_version());
    info.problems.diff_build = (header.build_name != get_game_build_preset());
    
    return info;
  } catch(cr<std::exception> ex) {
    error_msg = std::format("ошибка при чтении реплея '{}':\n{}", file_path, ex.what());
  } catch(...) {
    error_msg = std::format("неизвестная ошибка при чтении реплея '{}'", file_path);
  }

  return std::unexpected(error_msg);
}

void start_recording(cr<Str> file_path, cr<Str> scene_name) {
  // перед новой записью стопаем текущую
  if (g_state != state::idle)
    stop();

  try {

    log_debug << std::format("recording replay to file '{}'...", file_path);
    g_state = state::recording;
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
  ret_if (g_state == state::idle);

  // сохраняем время останова
  g_header.recording_end = get_unix_time();

  // пытаемся перезаписать обновлённый хедер
  if (g_state == state::recording && g_ser) {
    try {
      g_ser->seek_write_begin();
      *g_ser & g_header;
    } catch (...) {
      log_error << "не удалось перезаписать заголовок реплея";
    }
  }

  log_debug << "stop recording/playing...";
  g_state = state::idle;

  // грузим обратно свой ник
  if (!hpw::oldnick.empty()) {
    hpw::nickname = hpw::oldnick;
    hpw::oldnick.clear();
  }

  clear_keys();  // убрать залипание
  g_header = {}; // хедер больше не нужен
  g_ser = {};    // дестроктуоры допишут файл и закроют
}

void process_input(hpw::Keys& input) {
  ret_if(g_state == state::idle);

  if (g_ser && g_ser->eof()) {
    log_debug << "конец файла реплея";
    stop();
    return;
  }

  try {

    switch (g_state) {
      case state::idle: break; // игнор

      case state::recording:
      case state::playing: {
        ++g_header.ticks;

        // сейвим сжатые кнопки
        Packet_tag tag = Packet_tag::keys;
        *g_ser & tag;

        Packet_keys pak;
        pak.number = ++g_serialized_keys;
        *g_ser & pak.number;

        if (g_state == state::recording)
          pak.keys = compress_input(input);
        if (g_state == state::playing && disable_non_game_keys)
          clear_keys(); // сбросить остальные кнопки, чтобы не жать всякие коносли в реплее
        assert(g_ser);
        *g_ser & pak.keys; // одинаковая сериализация для чтения/записи
        if (g_state == state::playing)
          decompress_input(pak.keys, input);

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

state current_state() { return g_state; }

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
