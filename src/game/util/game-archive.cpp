#include "pch.hpp"
#include "game-archive.hpp"
#include "game/core/common.hpp"
#include "game/util/config.hpp"
#include "util/logger.hpp"

void init_archive() {
#ifndef DISABLE_ARCHIVE
  
  try {
    cauto data_path = hpw::config.value(
      nlohmann::json::json_pointer("/path/resources"), hpw::cur_dir + hpw::data_path);
    log_info("загрузка архива ресурсов из '{}'...", data_path);
    init_unique(hpw::archive, data_path);

    log_debug("...загружен.");
    return;
  } catch (cr<hpw::Error> err) {
    log_error("ошибка при чтении архива игры: {}", err.what());
  } catch (...) {
    log_error("неизвестная ошибка при чтении архива игры");
  }
#endif

  log_info("...не вышло. Ресурсы будут грузиться с диска из '{}'", hpw::os_resources_dir);
}
