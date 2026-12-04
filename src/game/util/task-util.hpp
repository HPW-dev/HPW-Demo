#pragma once
#include "task.hpp"
#include "util/action.hpp"

// выполняет задачу по прошествии указанного времени
class Task_timed final: public Task {
  struct Impl;
  Unique<Impl> _impl {};

public:
  explicit Task_timed(const Delta_time delay, cr<Action> action);
  ~Task_timed();
  void update(const Delta_time dt) override;
};

// Задача, которая выполнится и завершится
class Task_1_frame final: public Task {
  Action _action {};
public:
  Task_1_frame(cr<Action> action);
  ~Task_1_frame();
  void update(const Delta_time _) override;
};

// Создаёт задачу на выполнение за 1 фрейм
void add_1_task(cr<Action> action);
