#include "pch.hpp"
#include "port/port.hpp"
#include "game/core/graphic.hpp"
#include "game/core/core.hpp"
#include "game/game.hpp"


int main(int argc, char** argv) {
  Str err_msg;
  try {
//------------------------------{ H.P.W Main }----------------------------------
    Port::init(argc, argv);
    Game::init();

    while (Port::is_ran()) {
      // обработка всего что связано с Dt и таймерами
      Port::process_dt();
      /* Здесь обрабатываются нажатия на кнопки, собитя системы и
      выполняются колбеки порта. */
      Port::update();

      // для стабильного тикрейта:
      while (Port::frame_time_accum >= hpw::target_tick_time) {
        Game::update(hpw::target_tick_time);
        Port::update(); // второй раз вызываю, чтоб чаще опрашивать кнопки
        Port::frame_time_accum -= hpw::target_tick_time;
      }

      // alpha для интрполяции движения объектов:
      graphic::render_alpha = Port::frame_time_accum / hpw::target_tick_time;

      Game::render_canvas(); // рисуем в graphic::canvas
      Port::render_canvas(); // graphic::canvas переносим на экран
      Port::sync();          // задержка V-Sync
    }

    Game::finalize();
    Port::finalize();
    return EXIT_SUCCESS;
//------------------------------------------------------------------------------
  } catch(cr<hpw::Error> err) { // ошибка игры
    err_msg = err.what();
  } catch(cr<std::bad_alloc> ba) { // кончилась оперативка
    err_msg = "Need more RAM";
  } catch(cr<std::exception> err) { // std-ошибка
    err_msg = Str{"STD-error: "} + err.what();
  } catch(...) { // нонейм
    err_msg = "Unknown error";
  }

  Port::process_error(err_msg);
  return EXIT_FAILURE;
}
