#pragma once
#include "util/macro.hpp"
#include "util/num-types.hpp"

namespace graphic {

constx int FAST_FWD_UPD_SPDUP = 10; // во сколько раз ускорить апдейт при скипе
constx int FAST_FWD_FRAMESKIP = 3;  // сколько кадров пропускать при скипе
  
inline bool step_mode {false};      // режим пошагового выполнения
inline bool skip_cur_frame {false}; // пропустить отрисовку текущего кадра
inline uint frame_count {};         // столько кадров прошло с начала игры
inline Delta_time cur_fps {};       // текущий FPS

void toggle_vsync(bool val);
void set_disable_frame_limit(bool val);
void set_fast_forward(bool val);
void set_target_fps(int val); // меняет лимит кадров
void set_target_vsync_fps(int val);
void set_target_frame_time(const Delta_time val);
void set_target_vsync_frame_time(const Delta_time val);
void set_bad_fps(const Delta_time val);
void set_draw_time_autoopt_limit(const Delta_time val);

bool get_vsync();
bool get_disable_frame_limit();
bool get_fast_forward();
int get_target_fps();
int get_target_vsync_fps();
Delta_time get_target_frame_time();
Delta_time get_target_vsync_frame_time();
Delta_time get_bad_fps();
Delta_time get_draw_time_autoopt_limit();

} // graphic ns
