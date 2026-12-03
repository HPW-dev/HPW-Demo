#pragma once
#include <string_view>
#include "engine/graphic/effect/light.hpp"

enum class Heat_distort_mode {autoopt = 0, disabled, enabled};
enum class Motion_blur_mode {autoopt = 0, disabled, enabled};
enum class Blur_mode {autoopt = 0, low, high};

namespace graphic {

// common:
inline bool draw_border        {true}; // показывать рамку на весь экране
inline bool show_mouse_cursour {};     // показывать курсор мыши в окне игры
inline bool start_focused      {};     // запускает окно сразу поверх других
inline bool cpu_safe           {};     // при VSync снижает нагрузку на CPU, но -кадры
inline bool fullscreen         {};     // на весь экран
inline bool double_buffering   {true}; // двойная буфферизация
inline bool enable_render      {true}; // включение отображения графики (общее)
inline double gamma            {1};    // уровень гаммы
inline Delta_time effect_state {};     // используется в графических алгоритмах (как time переменнная)

// interpolation:
inline Delta_time render_alpha     {};   // для интерполяции движение при рендерере
inline bool enable_motion_interp {true}; // плавное движение

// размытие:
inline real insert_blured_traveled_limit   {10}; // если объект проходит меньшее растояние, то не включать блюр
inline real max_motion_blur_quality_reduct {16}; // как сильно снижать качество блюра при автооптимизации
inline real motion_blur_quality_mul        {1};  // качество размытия (меньше - красивее, больше - быстрее)
inline Motion_blur_mode motion_blur_mode   {};   // качество размытия движения
inline Blur_mode blur_mode                 {};   // качество размытия изображения

// effects:
inline bool blink_particles                {true}; // включает мигание спрайтов при render_lag
inline Light_quality light_quality         {Light_quality::medium};      // качество вcпышки
inline Heat_distort_mode heat_distort_mode {Heat_distort_mode::autoopt}; // качество искажения воздуха

// автооптимизация:
inline bool render_lag {false}; // станет True, если обнаружено что рендер лагает

// прочее:
inline std::string_view TEST_IMAGES_DIR    {"graphic/images/misc/test images/"}; // путь до папки тестовых пикч
inline std::string_view DEFAULT_TEST_IMAGE {"graphic/images/misc/test images/cube.png"};
inline Str cur_test_image_path             {DEFAULT_TEST_IMAGE}; // путь до выбранной тестовой пикчи

} // graphic ns
