#pragma once
#include <source_location>
#include <string_view>
#include <format>


namespace logger {
  // Значения идут по возрастанию важности
  enum class Level { Debug, Info, Warning, Error, None };

  // Обёртка, которая перехватывает место вызова при неявном преобразовании строки
  template <typename... Args>
  struct FormatWithLocation {
    std::format_string<Args...> fmt;
    std::source_location loc;

    template <typename T>
    consteval FormatWithLocation(
        const T& s, 
        std::source_location l = std::source_location::current())
        : fmt(s), loc(l) {}
  };

  namespace detail {
    void log_impl(Level lvl, std::source_location loc,
      std::string_view fmt, std::format_args args);
    bool should_log(Level lvl);
  }

  bool set_log_file(const char *filename);
  void set_show_metadata(bool show);
  void set_level(Level min_level);
}

template <typename... Args>
void log_debug(logger::FormatWithLocation<std::type_identity_t<Args>...> fmt, Args &&...args) {
  if (!logger::detail::should_log(logger::Level::Debug)) return;
  logger::detail::log_impl(logger::Level::Debug, fmt.loc, fmt.fmt.get(), std::make_format_args(args...));
}

template <typename... Args>
void log_info(logger::FormatWithLocation<std::type_identity_t<Args>...> fmt, Args &&...args) {
  if (!logger::detail::should_log(logger::Level::Info)) return;
  logger::detail::log_impl(logger::Level::Info, fmt.loc, fmt.fmt.get(), std::make_format_args(args...));
}

template <typename... Args>
void log_warning(logger::FormatWithLocation<std::type_identity_t<Args>...> fmt, Args &&...args) {
  if (!logger::detail::should_log(logger::Level::Warning)) return;
  logger::detail::log_impl(logger::Level::Warning, fmt.loc, fmt.fmt.get(), std::make_format_args(args...));
}

template <typename... Args>
void log_error(logger::FormatWithLocation<std::type_identity_t<Args>...> fmt, Args &&...args) {
  if (!logger::detail::should_log(logger::Level::Error)) return;
  logger::detail::log_impl(logger::Level::Error, fmt.loc, fmt.fmt.get(), std::make_format_args(args...));
}
