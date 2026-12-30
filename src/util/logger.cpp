#include "pch.hpp"
#include "logger.hpp"

#include <filesystem>
#include <utility>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <string>
#include <ctime>
#include <mutex>
#include <print>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <io.h>
#endif


namespace logger {

std::atomic<bool> g_alive{false};

namespace {

// Анонимный namespace скрывает State от остальной программы (внутреннее связывание)
struct State {
  std::mutex mtx;
  FILE* file = nullptr;
  bool show_metadata = true;
  std::atomic<Level> min_level{Level::Info};

  State() {
  #ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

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
    g_alive.store(true, std::memory_order_release);
  }

  ~State() {
    g_alive.store(false, std::memory_order_release);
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

// Кроссплатформенное потокобезопасное получение локального времени
std::tm get_local_tm() {
  const auto now = std::chrono::system_clock::now();
  const std::time_t t = std::chrono::system_clock::to_time_t(now);
  std::tm tm_buf{};
#ifdef _WIN32
  localtime_s(&tm_buf, &t);
#else
  localtime_r(&t, &tm_buf);
#endif
  return tm_buf;
}

bool is_stream_valid(std::FILE* stream) {
  if (!stream) return false;
#ifdef _WIN32
  const int fd = _fileno(stream);
  if (fd < 0) return false;
  const intptr_t handle = _get_osfhandle(fd);
  return handle != 0 && handle != -1;
#else
  return true;
#endif
}

} // noname ns

namespace detail {

bool should_log(Level lvl) {
  if (!g_alive.load(std::memory_order_acquire)) {
    // Разрешаем инициализацию при первом обращении, но блокируем после ~State()
    static bool initialized = []() {
      (void)get_state();
      return true;
    }();
    if (!initialized || !g_alive.load(std::memory_order_acquire)) {
      return false;
    }
  }
  return lvl >= get_state().min_level.load(std::memory_order_relaxed);
}

void log_impl(Level lvl, std::source_location loc, std::string_view fmt, std::format_args args) {
  if (!should_log(lvl)) return;

  auto& state = get_state();
  std::lock_guard lock(state.mtx);

  if (!g_alive.load(std::memory_order_acquire)) return;

  std::string message = std::vformat(fmt, args);
  std::FILE* console_out = (lvl == Level::Error) ? stderr : stdout;
  const bool can_write_console = is_stream_valid(console_out);

  if (state.show_metadata) {
    std::string_view filename = extract_filename(loc.file_name());
    auto [lvl_str, color] = get_level_info(lvl);
    constexpr std::string_view reset_color = "\033[0m";
    std::tm tm = get_local_tm();

    if (can_write_console) {
      auto line = std::format("{:04d}-{:02d}-{:02d} {:02d}:{:02d}:{:02d} {}{}{} {}:{}: {}\n",
        tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
        tm.tm_hour, tm.tm_min, tm.tm_sec,
        color, lvl_str, reset_color, filename, loc.line(), message);
      std::fwrite(line.data(), 1, line.size(), console_out);
    }

    if (state.file) {
      auto line = std::format("{:04d}-{:02d}-{:02d} {:02d}:{:02d}:{:02d} {} {}:{}: {}\n",
        tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
        tm.tm_hour, tm.tm_min, tm.tm_sec,
        lvl_str, filename, loc.line(), message);
      std::fwrite(line.data(), 1, line.size(), state.file);
      std::fflush(state.file);
    }
  } else {
    if (can_write_console) {
      constexpr std::string_view reset_color = "\033[0m";
      auto [lvl_str, color] = get_level_info(lvl);
      auto line = std::format("{}{}{}\n", color, message, reset_color);
      std::fwrite(line.data(), 1, line.size(), console_out);
    }

    if (state.file) {
      message.push_back('\n');
      std::fwrite(message.data(), 1, message.size(), state.file);
      std::fflush(state.file);
    }
  }
}


} // namespace detail

bool set_log_file(const char* filename) {
  auto& state = get_state();
  std::lock_guard lock(state.mtx);

  if (state.file) {
    std::fclose(state.file);
    state.file = nullptr;
  }

  if (filename && filename[0] != '\0') {
    // Конвертация UTF-8 строки в системный путь (wchar_t на Windows, char на POSIX)
    std::u8string_view u8_view(reinterpret_cast<const char8_t*>(filename));
    std::filesystem::path filepath(u8_view);

  #ifdef _WIN32
    _wfopen_s(&state.file, filepath.c_str(), L"a");
  #else
    state.file = std::fopen(filepath.c_str(), "a");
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
