#pragma once
#include <format>
#include <string_view>


namespace logger {
  // Значения идут по возрастанию важности
  enum class Level { Debug, Info, Warning, Error, None };

  namespace detail {
    void log_impl(Level lvl, std::string_view fmt, std::format_args args);
    bool should_log(Level lvl);
  }

  bool set_log_file(const char *filename);
  void set_show_metadata(bool show);
  void set_level(Level min_level);
}

template <typename... Args>
void log_debug(std::format_string<Args...> fmt, Args &&...args) {
  if (!logger::detail::should_log(logger::Level::Debug)) return;
  logger::detail::log_impl(logger::Level::Debug, fmt.get(), std::make_format_args(args...));
}

template <typename... Args>
void log_info(std::format_string<Args...> fmt, Args &&...args) {
  if (!logger::detail::should_log(logger::Level::Info)) return;
  logger::detail::log_impl(logger::Level::Info, fmt.get(), std::make_format_args(args...));
}

template <typename... Args>
void log_warning(std::format_string<Args...> fmt, Args &&...args) {
  if (!logger::detail::should_log(logger::Level::Warning)) return;
  logger::detail::log_impl(logger::Level::Warning, fmt.get(), std::make_format_args(args...));
}

template <typename... Args>
void log_error(std::format_string<Args...> fmt, Args &&...args) {
  if (!logger::detail::should_log(logger::Level::Error)) return;
  logger::detail::log_impl(logger::Level::Error, fmt.get(), std::make_format_args(args...));
}
