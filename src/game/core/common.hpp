#pragma once
/** @file общие игровые переменные */

#include "util/platform.hpp"
#include "util/logger.hpp"
#include "util/str.hpp"


namespace hpw {

inline int argc {};            // число аргументов с мейна
inline char** argv {};         // аргументы с мейна
inline Str cur_dir {};         // корневая директория
inline bool shmup_mode {true}; // традиционный shoot'em-up режим
inline Str exe_sha512 {};      // чексумма для экзешника игры
inline Str data_sha512 {};     // чексумма для данных игры
inline bool need_tutorial {true};    // играя первый раз, предлагать туториал первым в списке
inline bool first_start {true};
inline bool save_last_replay {};     // сохранить последний реплей в именной файл?
inline bool sound_mgr_init_error {}; // true, если не удалось инициализировать звуковую систему
inline bool multiple_apps {};        // true - два и более окна с игрой запущено
inline bool rnd_pal_after_death {};  // true - менять палитру при проигрыше
inline bool collider_autoopt {true}; // перебирать разные варианты детекторов коллизий при лагах
inline Priority process_priority {Priority::normal};

inline Str game_dir = "./../"; // корневая папка игры
inline Str screenshots_dir = game_dir + "screenshots/";
inline Str replays_dir = game_dir + "replays/";
constexpr static const Str replay_ext = ".HPW_REPLAY";  // расширение для файлов реплея
inline Str data_path = game_dir + "resources.zip";
inline Str config_dir = game_dir + "configs/";          // папка с конфигами (настройки игрока, ники)
inline Str config_path = config_dir + "config.json";    // файл настроек
inline Str nickname_path = config_dir + "nickname.dat"; // файл с никнеймом
inline Str avatar_path = config_dir + "miniature.dat";  // файл с миниатюркой игрока
inline Str log_file_path = game_dir + "log.txt";
inline Str os_resources_dir = game_dir + "../resources/"; // отсюда брать файлы, если их нет в resources.zip
inline logger::Level log_level = logger::Level::Info;
inline bool forced_debug_level = false;

} // hpw ns
