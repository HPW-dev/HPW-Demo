#pragma once
#include <format>
#include <string_view>


namespace logger {
  enum class Level { Debug, Info, Warning, Error };

  namespace detail {
    void log_impl(Level lvl, std::string_view fmt, std::format_args args);
  }

  bool set_log_file(const char *filename);
  void set_show_metadata(bool show);
}

template <typename... Args>
void log_debug(std::format_string<Args...> fmt, Args &&...args) {
  logger::detail::log_impl(logger::Level::Debug, fmt.get(), std::make_format_args(args...));
}

template <typename... Args>
void log_info(std::format_string<Args...> fmt, Args &&...args) {
  logger::detail::log_impl(logger::Level::Info, fmt.get(), std::make_format_args(args...));
}

template <typename... Args>
void log_warning(std::format_string<Args...> fmt, Args &&...args) {
  logger::detail::log_impl(logger::Level::Warning, fmt.get(), std::make_format_args(args...));
}

template <typename... Args>
void log_error(std::format_string<Args...> fmt, Args &&...args) {
  logger::detail::log_impl(logger::Level::Error, fmt.get(), std::make_format_args(args...));
}
