#include "pch.hpp"
#include "util/unicode.hpp"
#include "file.hpp"

inline void all_names_in_dir_helper(Strs& v_name, cr<Str> dir) {
  for (crauto entry: std::filesystem::directory_iterator(dir)) {
    auto path = entry.path().string();
    v_name.emplace_back(path);
    if (std::filesystem::is_directory(path))
      all_names_in_dir_helper(v_name, path);
  }
}

Strs all_names_in_dir(Str dir) {
  conv_sep(dir);
  Strs ret;
  all_names_in_dir_helper(ret, dir);
  return ret;
}

Str sanitize_filename(std::string_view input) {
  Str filename(input);

  // Windows запрещает: < > : " / \ | ? * и 0x00..0x1F
  // Linux запрещает: / и 0x00 (также убираем 0x7F DEL для безопасности)
  constexpr std::string_view forbidden = "<>:\"/\\|?*";

  std::erase_if(filename, [&](char c) {
    const auto uc = static_cast<unsigned char>(c);
    return uc <= 0x1F || uc == 0x7F || forbidden.find(c) != std::string_view::npos;
  });

  // Windows запрещает пробел и точку в конце имени (это также автоматически 
  // устраняет зарезервированные в Linux имена "." и "..")
  while (!filename.empty() && (filename.back() == ' ' || filename.back() == '.')) {
    filename.pop_back();
  }

  // Проверка зарезервированных имён устройств Windows (CON, PRN, AUX, NUL, COM1-9, LPT1-9)
  auto is_win_reserved = [](std::string_view s) {
    if (auto dot = s.find('.'); dot != std::string_view::npos)
      s = s.substr(0, dot);

    ret_if (s.size() < 3 || s.size() > 4, false);

    Str upper;
    upper.reserve(s.size());
    for (char c : s) {
      upper.push_back((c >= 'a' && c <= 'z') ? static_cast<char>(c - 32) : c);
    }

    if (upper == "CON" || upper == "PRN" || upper == "AUX" || upper == "NUL")
      return true;

    if (upper.size() == 4 && (upper.starts_with("COM") || upper.starts_with("LPT")))
      return upper[3] >= '1' && upper[3] <= '9';

    return false;
  };

  if (filename.empty() || is_win_reserved(filename))
    filename = "noname";

  return filename;
}
