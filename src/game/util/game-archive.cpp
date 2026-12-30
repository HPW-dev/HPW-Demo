#include "pch.hpp"
#include "game-archive.hpp"

#include "game/core/common.hpp"
#include "game/util/config.hpp"
#include "util/logger.hpp"
#include "util/str-util.hpp"


void init_archive() {
#ifndef DISABLE_ARCHIVE
  try {
    cauto data_path = hpw::config.value(
      nlohmann::json::json_pointer("/path/resources"), hpw::data_path);
    auto path = hpw::cur_dir + data_path;
    conv_sep(path);
    
    log_info("загрузка архива ресурсов из '{}'...", path);
    init_unique(hpw::archive, path);

    log_debug("...загружен.");
    return;
  } catch (cr<hpw::Error> err) {
    log_error("ошибка при чтении архива игры: {}", err.what());
  } catch (...) {
    log_error("неизвестная ошибка при чтении архива игры");
  }
#endif

  log_info("Ресурсы будут грузиться с диска из '{}'", hpw::os_resources_dir);
}
