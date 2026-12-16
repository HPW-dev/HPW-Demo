#pragma once
#include <source_location>
#include <sstream>
#include <mutex>
#include <fstream>
#include <atomic>

#include "util/macro.hpp"
#include "util/str.hpp"


namespace hpw {

enum class Logger_stream {
  standard = 0,
  info = standard,
  warning,
  debug,
  error,
  null,
};
  
struct Logger_config {
  bool print_source {true};
  bool print_stream_name {true};
  bool use_endl {true};
  bool use_terminal {true};
  bool use_stream_info {true};
  bool use_stream_warning {true};
  bool use_stream_error {true};
  bool use_stream_debug {false};
  std::ofstream file {};
};
  
template <typename T>
concept Loggable_type =
  std::is_arithmetic_v<std::remove_cvref_t<T>> ||
  std::is_enum_v<std::remove_cvref_t<T>> ||
  std::is_pointer_v<std::remove_cvref_t<T>> ||
  std::convertible_to<std::remove_cvref_t<T>, std::string_view>;

class Logger final {
  nocopy(Logger);
  inline static std::recursive_mutex mu;

  void _print(Logger_stream stream, std::stringstream& ss) const;
  static void set_color(Logger_stream stream);
  
public:
  inline static Logger_config config;

  class Logger_proxy final {
  public:
    Logger_proxy(Logger& master, Logger_stream stream);
    Logger_proxy(cr<Logger_proxy> other);
    Logger_proxy(Logger_proxy&& other) noexcept;
    ~Logger_proxy();

    template <Loggable_type T>
    Logger_proxy& operator<<(const T& val) {
      if (_stream != Logger_stream::null)
        _ss << val;
      return *this;
    }

  private:
    Logger& _master;
    Logger_stream _stream;
    std::stringstream _ss {};
  };

  Logger() = default;
  ~Logger();

  inline Logger_proxy operator << (crauto val) {
    Logger_proxy proxy(*this, Logger_stream::standard);
    proxy << val;
    return proxy;
  }

  static Str get_source_location(cr<std::source_location> sl = std::source_location::current());
  
  friend void close_log_file();
  friend void reopen_log_file(cr<Str> fname);
};

inline Logger logger {};
inline std::atomic_bool forced_debug_log {false};

void close_log_file();
void reopen_log_file(cr<Str> fname);

} // hpw ns

hpw::Logger::Logger_proxy make_log(hpw::Logger_stream stream, Cstr prefix, cr<std::source_location> sl);

#define log_info    make_log(hpw::Logger_stream::info,    "Info    | ", std::source_location::current())
#define log_warning make_log(hpw::Logger_stream::warning, "Warning | ", std::source_location::current())
#define log_debug   make_log(hpw::Logger_stream::debug,   "Debug   | ", std::source_location::current())
#define log_error   make_log(hpw::Logger_stream::error,   "Error   | ", std::source_location::current())
#define log_none    hpw::Logger::Logger_proxy(hpw::logger, hpw::Logger_stream::null)
