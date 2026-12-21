#pragma once
#include "pch.hpp"
#include "replay.hpp"

#include "util/file/serializator.hpp"
#include "input-compressor.hpp"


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

inline state g_state {state::idle};   // текущий статус записи реплея
inline Unique<Serializator> g_ser {}; // сериализатор
inline Header g_header {};            // заголовок файла реплея для чтения/записи
inline u64_t g_serialized_keys {};    // сколько паков кнопок прочитали/записали

} // replay ns
