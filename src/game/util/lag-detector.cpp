#include "pch.hpp"
#include "lag-detector.hpp"


static Delta_time g_smoothed_dt {0};
static Delta_time g_recovery_timer {0};
static bool g_detected_lag {false};


bool lag_detect(Delta_time dt, int target_fps, bool has_fps_limit) {
  ret_if (dt <= 0.00001, false);
  Delta_time clamped_dt = std::min(dt, 0.5); 

  Delta_time effective_target_fps = has_fps_limit ? target_fps : 60.0;
  Delta_time target_dt = 1.0 / effective_target_fps;

// 1. Быстрое сглаживание (EMA)
  const Delta_time responsiveness = 15.0; 
  Delta_time alpha = 1.0 - std::exp(-responsiveness * clamped_dt);
  
  if (g_smoothed_dt <= 0)
    g_smoothed_dt = target_dt;
  g_smoothed_dt += alpha * (clamped_dt - g_smoothed_dt);

// 2. Пороги с гистерезисом
  // Вход: падение FPS ниже 80% (время кадра > 125%)
  Delta_time lag_enter_threshold = target_dt * 1.25; 
  // Выход: FPS восстановился выше ~87% (время кадра < 115%)
  Delta_time lag_exit_threshold  = target_dt * 1.15; 
  // Сколько секунд FPS должен держаться в норме перед снятием флага лага:
  const Delta_time recovery_delay = 2.0; // TODO с кнофига это брать

  if (!g_detected_lag) {
    if (g_smoothed_dt > lag_enter_threshold) {
      g_detected_lag = true;
      g_recovery_timer = 0.0;
    }
  } else {
    if (g_smoothed_dt < lag_exit_threshold) {
      g_recovery_timer += clamped_dt;
      if (g_recovery_timer >= recovery_delay) {
        g_detected_lag = false;
        g_recovery_timer = 0.0;
      }
    } else {
      // Если во время восстановления снова случился лаг — сбрасываем таймер
      g_recovery_timer = 0.0;
    }
  }

  return g_detected_lag;
}

void reset_lag_detector() {
  g_smoothed_dt = 0;
  g_recovery_timer = 0;
  g_detected_lag = false;
}