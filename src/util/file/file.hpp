#pragma once
#include <utility>

#include "game/util/resource.hpp"
#include "util/bytes.hpp"


// показывает имена всех файлов в директории
Strs all_names_in_dir(Str dir);

// оставляет в строке только разрешённые символы для имени файла
Str sanitize_filename(std::string_view filename);

struct File: public Resource {
  Bytes data {};

  File() = default;
  inline File(cr<Bytes> _data, cr<Str> _path): Resource(_path), data {_data} {}
  inline File(Bytes&& _data, cr<Str> _path): Resource(_path), data {std::move(_data)} {}
  inline operator bool() const { return !data.empty(); }
};
