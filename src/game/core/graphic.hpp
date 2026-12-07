#pragma once
#include <string_view>
#include "engine/graphic/effect/light.hpp"


// режимы растягивания вывода
enum class Resize_mode {
  one_to_one = 0, // масштаб 1:1
  by_width,       // Y aspected, X resizeble
  by_height,      // Y resizeble, X aspected
  full,           // пролное растягивание по X и Y

  max_num
};
enum class Heat_distort_mode {autoopt, disabled, enabled};
enum class Motion_blur_mode {autoopt, disabled, enabled};
enum class Blur_mode {autoopt, low, high};

namespace graphic {

struct Config {
//---- Общее -------------------------------------------------------------------
bool draw_border        {true}; // показывать рамку на весь экране
bool show_mouse_cursour {};     // показывать курсор мыши в окне игры
bool start_focused      {};     // запускает окно сразу поверх других
bool fullscreen         {};     // на весь экран
bool double_buffering   {true}; // двойная буфферизация
double gamma            {1};    // уровень гаммы
Resize_mode resize_mode {Resize_mode::one_to_one};
Resize_mode default_resize_mode {Resize_mode::one_to_one};

//---- размытие ----------------------------------------------------------------
real insert_blured_traveled_limit   {10};   // если объект проходит меньшее растояние, то не включать блюр
real max_motion_blur_quality_reduct {16};   // как сильно снижать качество блюра при автооптимизации
real motion_blur_quality_mul        {1};    // качество размытия (меньше - красивее, больше - быстрее)
Motion_blur_mode motion_blur_mode   {};     // качество размытия движения
Blur_mode blur_mode                 {};     // качество размытия изображения
bool enable_motion_interp           {true}; // плавное движение

//---- effects -----------------------------------------------------------------
bool blink_particles                {true}; // включает мигание спрайтов при render_lag
Light_quality light_quality         {Light_quality::medium};      // качество вcпышки
Heat_distort_mode heat_distort_mode {Heat_distort_mode::autoopt}; // качество искажения воздуха

};
inline Config config {};


inline Delta_time render_alpha {}; // для интерполяции движение при рендерере
inline bool render_lag    {false}; // станет True, если обнаружено что рендер лагает
inline bool enable_render  {true}; // включение отображения графики (общее)
inline Delta_time effect_state {}; // используется в графических алгоритмах (как time переменнная)

//---- палитра -----------------------------------------------------------------
constexpr static const std::string_view DEFAULT_PALETTE_FILES_DIR {"graphic/images/palettes/"};
constexpr static const std::string_view DEFAULT_PALETTE_FILE      {"graphic/images/palettes/default.png"};
inline Str current_palette_file {DEFAULT_PALETTE_FILE}; // текущий файл палитры, если пустой, то дефолтная генерация

//---- путь до папки тестовых пикч ---------------------------------------------
constexpr static const std::string_view TEST_IMAGES_DIR    {"graphic/images/misc/test images/"};
constexpr static const std::string_view DEFAULT_TEST_IMAGE {"graphic/images/misc/test images/cube.png"};
inline Str cur_test_image_path {DEFAULT_TEST_IMAGE}; // путь до выбранной тестовой пикчи

} // graphic ns
