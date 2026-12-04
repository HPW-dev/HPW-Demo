#include "pch.hpp"
#include "port.hpp"
#include "port-timer.hpp"

#include "port/glfw3/port-glfw.hpp"
#include "game/core/graphic.hpp"
#include "game/core/common.hpp"
#include "game/core/core.hpp"
#include "game/util/lag-detector.hpp"
#include "game/util/sync.hpp"

#ifdef WINDOWS
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
  #include <timeapi.h>

  #include <iostream>
  #include <clocale>
  #include <cstdlib>
  #include <string>
#else // Linux
  #include <sys/file.h>
  #include <unistd.h>
  #include <fcntl.h>
  
  #include <cerrno>
  #include <iostream>
#endif


uint g_ups {}; // сколько апдейтов в секунду (доступен по extern)


namespace Port {

#ifdef WINDOWS
  static void* g_app_mutex {};
#else // Linux
  static int g_app_lock_fd {-1};
#endif

static Seconds g_prev_tp {}; // Для хранения времени кадра и вычисления Dt
static Seconds g_fps_timer {}; // при наборе одной секунды, будет обнолвлять фпс
static uint g_fps {}; // сколько кадров в секунду


// выводит окно с ошибкой
static void draw_error_window(cr<Str> msg) {
#ifdef WINDOWS
  std::setlocale(LC_ALL, "en_US.utf8");
  std::wstring msg_wstr;
  msg_wstr.resize(msg.size());
  std::mbstowcs(msg_wstr.data(), msg.data(), msg.size());
  ::MessageBoxW(NULL, msg_wstr.c_str(), L"Error", MB_ICONERROR | MB_OK);
#else // Linux
  const Str title = "Error";
// буду перебирать все конструкторы окон пока не найду рабочий:
  // zenity:
  Str cmd = "zenity --error --title=\"" + title + "\" --text=\"" + msg + "\" 2>/dev/null";
  int result = std::system(cmd.c_str());
  // kdialog (KDE):
  if (result != 0) {
    cmd = "kdialog --error \"" + msg + "\" --title \"" + title + "\" 2>/dev/null";
    result = std::system(cmd.c_str());
  }
  // xmessage (X11):
  if (result != 0) {
    cmd = "xmessage -center \"" + title + ": " + msg + "\" 2>/dev/null";
    std::system(cmd.c_str());
  }
#endif
}

static void init_platform() {
  log_info << "platform initialization...";
  std::setlocale(LC_ALL, "C"); // чтобы нормально парсить дробные числа

#ifdef WINDOWS
  // переключить консоль винды в UTF8
  ::SetConsoleOutputCP(CP_UTF8);
  ::SetConsoleCP(CP_UTF8);

  auto hOut = ::GetStdHandle(STD_OUTPUT_HANDLE);
  if (hOut != INVALID_HANDLE_VALUE) {
    DWORD mode = 0;
    if (::GetConsoleMode(hOut, &mode))
      ::SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
  }

  ::timeBeginPeriod(1); // Повысит точность таймера Windows до 1 мс

  // не предлагать краш-дампы и зависшее окно "Не отвечает"
  ::SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
}

static void finalize_platform() {
#ifdef WINDOWS
  ::timeEndPeriod(1);
#endif
}

// для предупреждения о двух окнах игры
static void init_app_mutex() {
  #ifdef WINDOWS
    g_app_mutex = ::CreateMutex(NULL, TRUE, "HPW: Double window mutex");
    if (::GetLastError() == ERROR_ALREADY_EXISTS) {
      hpw::multiple_apps = true;
      ::CloseHandle(g_app_mutex);
      g_app_mutex = nullptr;
      log_warning << "Запущено больше двух экземпляров игры";
    }
  #else // Linux
    // Создаём или открываем lock-файл в /tmp (O_CLOEXEC чтобы не передавать дочерним процессам)
    g_app_lock_fd = ::open("/tmp/hpw_double_window.lock", O_CREAT | O_RDWR | O_CLOEXEC, 0666);
    if (g_app_lock_fd == -1) {
      log_warning << "Не удалось открыть lock-файл для проверки копий игры";
      return;
    }

    // Пытаемся захватить эксклюзивную неблокирующую блокировку
    if (::flock(g_app_lock_fd, LOCK_EX | LOCK_NB) == -1) {
      if (errno == EWOULDBLOCK) {
        hpw::multiple_apps = true;
        log_warning << "Запущено больше двух экземпляров игры";
      }
      ::close(g_app_lock_fd);
      g_app_lock_fd = -1;
    }
  #endif
}

static void free_app_mutex() {
  #ifdef WINDOWS
    if (g_app_mutex) {
      ::ReleaseMutex(g_app_mutex);
      ::CloseHandle(g_app_mutex);
    }
  #else // Linux
    if (g_app_lock_fd != -1) {
      ::flock(g_app_lock_fd, LOCK_UN);
      ::close(g_app_lock_fd);
      g_app_lock_fd = -1;
    }
  #endif
}

static void fps_process() {
  g_fps_timer += hpw::real_dt;
  if (g_fps_timer > 1) {
    graphic::cur_fps = safe_div(g_fps, g_fps_timer);
    hpw::cur_ups = safe_div(g_ups, g_fps_timer);
    g_fps = g_ups = 0;
    g_fps_timer -= 1;
  }
}

//------------------------------------------------------------------------------

void init(int argc, char** argv) {
  init_platform();
  init_app_mutex();
  glfw3_init(argc, argv);
  reset_lag_detector();
}

bool is_ran() { return glfw3_is_ran(); }

void process_dt() {
  cauto tp = safe_call(Port::get_time);
  Port::frame_tick_start = tp;
  auto frame_time = tp - g_prev_tp; // время прошедшее между кадрами
  frame_time = std::max<Seconds>(0, frame_time); // назад идти не должно
  g_prev_tp = tp;

  Port::frame_time_accum += frame_time;
  // лимит спасающий от лагов и зависшего окна при перетаскивании:
  const Seconds FRAME_TIME_LIMIT = 0.5;
  Port::frame_time_accum = std::min(Port::frame_time_accum, FRAME_TIME_LIMIT);

  // сохранение dt для игры:
  hpw::real_dt = frame_time;
  hpw::safe_dt = std::clamp(frame_time, 0.000001, FRAME_TIME_LIMIT);
  graphic::effect_state = std::fmod(graphic::effect_state + hpw::real_dt, 1.0);

  // определить лагает ли игра
  graphic::render_lag = lag_detect(hpw::real_dt,
    graphic::get_target_fps(), !graphic::get_disable_frame_limit());

  fps_process();
}

void update() {
  glfw3_update(); 
}

void render_canvas() {
  glfw3_render_canvas();
  ++g_fps; 
}

void sync() { glfw3_sync(); }

void finalize() {
  finalize_platform();
  glfw3_finalize();
  free_app_mutex();
  log_info << "Корректное завершение";
}

void process_error(cr<Str> error) {
  std::cerr << error << std::endl;

  bool print_source_bak = hpw::logger.config.print_source;
  hpw::logger.config.print_source = false;
  log_error << error;
  hpw::logger.config.print_source = print_source_bak;

  draw_error_window(error);
}

} // Port ns