#include "pch.hpp"
#include "logger.hpp"

#include <print>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif


namespace logger {

namespace {

// Анонимный namespace скрывает State от остальной программы (внутреннее связывание)
struct State {
  std::mutex mtx;
  FILE* file = nullptr;
  bool show_metadata = true;
  std::atomic<Level> min_level{Level::Info};

  State() {
#ifdef _WIN32
    for (DWORD std_handle : {STD_OUTPUT_HANDLE, STD_ERROR_HANDLE}) {
      HANDLE hOut = GetStdHandle(std_handle);
      if (hOut != INVALID_HANDLE_VALUE && hOut != nullptr) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
          dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
          SetConsoleMode(hOut, dwMode);
        }
      }
    }
#endif
  }

  ~State() {
    if (file) {
      std::fclose(file);
      file = nullptr;
    }
  }
};

State &get_state() {
  static State state;
  return state;
}

constexpr std::pair<std::string_view, std::string_view>
get_level_info(Level lvl) {
  switch (lvl) {
    case Level::Debug:   return {"[DEBUG]", "\033[36m"};
    case Level::Info:    return {"[INFO] ", "\033[92m"};
    case Level::Warning: return {"[WARN] ", "\033[33m"};
    case Level::Error:   return {"[ERROR]", "\033[31m"};
    case Level::None:    break;
  }
  return                        {"[LOG]  ", "\033[0m"};
}

// Вспомогательная функция для получения только имени файла (без C:\Users\...)
std::string_view extract_filename(std::string_view path) {
  auto pos = path.find_last_of("/\\");
  return (pos == std::string_view::npos) ? path : path.substr(pos + 1);
}

} // noname ns

namespace detail {

bool should_log(Level lvl) {
  return lvl >= get_state().min_level.load(std::memory_order_relaxed);
}

void log_impl(Level lvl, std::source_location loc, std::string_view fmt, std::format_args args) {
  if (!should_log(lvl)) return;

  auto &state = get_state();
  std::lock_guard lock(state.mtx);

  std::string message = std::vformat(fmt, args);
  std::string_view filename = extract_filename(loc.file_name());

  FILE *console_out = (lvl == Level::Error) ? stderr : stdout;
  auto [lvl_str, color] = get_level_info(lvl);
  constexpr std::string_view reset_color = "\033[0m";

  if (state.show_metadata) {
    auto now = std::chrono::current_zone()->to_local(
        std::chrono::floor<std::chrono::seconds>(
            std::chrono::system_clock::now()));

    // Выводим в формате: 2026-12-28 13:49:00 [INFO]  [main.cpp:42] Сообщение
    std::println(console_out, "{:%Y-%m-%d %H:%M:%S} {}{}{} [{}:{}] {}", 
                 now, color, lvl_str, reset_color, filename, loc.line(), message);

    if (state.file) {
      std::println(state.file, "{:%Y-%m-%d %H:%M:%S} {} [{}:{}] {}", 
                   now, lvl_str, filename, loc.line(), message);
      std::fflush(state.file);
    }
  } else {
    std::println(console_out, "{}{}{} [{}:{}]", color, message, reset_color, filename, loc.line());

    if (state.file) {
      std::println(state.file, "{} [{}:{}]", message, filename, loc.line());
      std::fflush(state.file);
    }
  }
}

} // namespace detail

bool set_log_file(const char *filename) {
  auto &state = get_state();
  std::lock_guard lock(state.mtx);

  if (state.file) {
    std::fclose(state.file);
    state.file = nullptr;
  }

  if (filename && filename[0] != '\0') {
#ifdef _WIN32
    fopen_s(&state.file, filename, "a");
#else
    state.file = std::fopen(filename, "a");
#endif
    return state.file != nullptr;
  }
  return true;
}

void set_show_metadata(bool show) {
  auto &state = get_state();
  std::lock_guard lock(state.mtx);
  state.show_metadata = show;
}

void set_level(Level min_level) {
  get_state().min_level.store(min_level, std::memory_order_relaxed);
}

} // namespace logger
