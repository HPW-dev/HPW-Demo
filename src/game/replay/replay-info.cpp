#include "pch.hpp"
#include "input-compressor.hpp"
#include "replay-state.hpp"
#include "replay-info.hpp"


#include "util/file/serializator.hpp"
#include "game/util/version.hpp"
#include "game/core/user.hpp"
#include "port/port-timer.hpp"



namespace replay {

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

} // replay ns
