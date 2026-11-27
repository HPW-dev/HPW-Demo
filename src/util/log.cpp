#include "pch.hpp"
#include "log.hpp"
#include "util/file/std-stream.hpp"


#ifdef WINDOWS
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  
  #include <windows.h>
#endif


namespace hpw {

Logger::~Logger() {
  std::lock_guard lock(Logger::mu);
  set_color(Logger_stream::standard);
  close_log_file();
}

void Logger::set_color(Logger_stream stream) {
#ifdef WINDOWS
  WORD color_console;
  switch (stream) {
    default:
    case Logger_stream::info:    color_console = FOREGROUND_BLUE | FOREGROUND_RED | FOREGROUND_GREEN; break;
    case Logger_stream::warning: color_console = FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN; break;
    case Logger_stream::debug:   color_console = FOREGROUND_INTENSITY | FOREGROUND_BLUE; break;
    case Logger_stream::error:   color_console = FOREGROUND_INTENSITY | FOREGROUND_RED; break;
  }

  ::HANDLE stdout_console = ::GetStdHandle(STD_OUTPUT_HANDLE);
  ::HANDLE stderr_console = ::GetStdHandle(STD_ERROR_HANDLE);
  if (stdout_console != INVALID_HANDLE_VALUE)
    ::SetConsoleTextAttribute(stdout_console, color_console);
  if (stderr_console != INVALID_HANDLE_VALUE)
    ::SetConsoleTextAttribute(stderr_console, color_console);
#else
  #pragma message("TODO need Linux CLI colors")
#endif
}

void Logger::_print(Logger_stream stream, std::stringstream& ss) const {
  return_if (stream == Logger_stream::null);
  return_if (stream == Logger_stream::info && !Logger::config.use_stream_info);
  return_if (stream == Logger_stream::warning && !Logger::config.use_stream_warning);
  return_if (stream == Logger_stream::debug && !(Logger::config.use_stream_debug || forced_debug_log));
  return_if (stream == Logger_stream::error && !Logger::config.use_stream_error);

  std::lock_guard lock(Logger::mu);

  if (Logger::config.use_terminal) {
    set_color(stream);
    if (stream == Logger_stream::error) {
      std::cerr << ss.str();
      std::cerr.flush();
    } else {
      std::cout << ss.str();
      std::cout.flush();
    }
    set_color(Logger_stream::standard);
  }
  
  if (Logger::config.file) {
    Logger::config.file << ss.str();
    Logger::config.file.flush();
  }
}

Str Logger::get_source_location(cr<std::source_location> sl) {
  if (Logger::config.print_source)
    return std::format("{}:{}: ", sl.file_name(), sl.line());
  return {};
}

void reopen_log_file(cr<Str> fname) {
  iferror(fname.empty(), "log file name is empty");
  std::lock_guard lock(Logger::mu); // Защита файла от параллельной записи при переоткрытии
  
  Logger::config.file.close();
  Str path;

  try {
    path = fname;
    conv_sep(path);
    path = std::filesystem::weakly_canonical(path).string();
    Logger::config.file = open_ofstream(path, std::ios_base::app);
  } catch (...) {
    std::cerr << "[Error] log file not created at \"" << fname << "\"\n";
    return;
  }
  
  return_if(Logger::config.file.bad());
  Logger::config.file << std::format("\n::::::::: start logging at {0:%H:%M %d.%m.%Y} :::::::::\n",
    std::chrono::system_clock::now());
  log_info << "log file opened at \"" << path << "\"";
}

void close_log_file() {
  std::lock_guard lock(Logger::mu);
  ret_if (!Logger::config.file);
  Logger::config.file << std::format("stop logging at {0:%H:%M %d.%m.%Y}\n",
    std::chrono::system_clock::now());
  Logger::config.file.close();
}

Logger::Logger_proxy::Logger_proxy(Logger& master, Logger_stream stream)
  : _master {master}, _stream {stream} {}

Logger::Logger_proxy::Logger_proxy(cr<Logger::Logger_proxy> other)
  : _master {other._master}, _stream {other._stream} { _ss << other._ss.str(); }

Logger::Logger_proxy::Logger_proxy(Logger::Logger_proxy&& other) noexcept
  : _master {other._master}, _stream {other._stream}, _ss {std::move(other._ss)} {
  other._stream = Logger_stream::null; // Важно: чтобы перемещенный объект не печатал пустую строку в деструкторе!
}

Logger::Logger_proxy::~Logger_proxy() {
  ret_if (_stream == Logger_stream::null);

  if (Logger::config.use_endl)
    _ss << '\n'; // '\n' вместо std::endl, так как flush уже есть в _print

  _master._print(_stream, _ss);
}

} // namespace hpw

hpw::Logger::Logger_proxy make_log(hpw::Logger_stream stream, Cstr prefix,
cr<std::source_location> sl) {
  hpw::Logger::Logger_proxy proxy(hpw::logger, stream);
  if (hpw::Logger::config.print_stream_name)
    proxy << prefix;
  proxy << hpw::Logger::get_source_location(sl);
  return proxy;
}
