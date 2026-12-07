#include "pch.hpp"
#include "scene-random-test.hpp"

#include "game/core/messages.hpp"
#include "game/core/sprites.hpp"
#include "game/core/scenes.hpp"
#include "game/core/canvas.hpp"
#include "game/core/fonts.hpp"
#include "game/util/plotter.hpp"
#include "game/input/keys.hpp"
#include "engine/graphic/util/graphic-util.hpp"
#include "engine/graphic/util/util-templ.hpp"
#include "engine/graphic/util/resize.hpp"


static utf32 g_gen_name {};

class Rnd_test_base {
public:
  virtual ~Rnd_test_base() = default;
  virtual void update(Stl_rnd& rnd_gen, uint samples) = 0;
  virtual void draw(Image& dst) const = 0;
};

// вероятности как в покере
class Poker: public Rnd_test_base {
public:
  struct Card {
    int rang;
    int suit; // масть
  };
  
  struct Stats {
    size_t royal_flush {};
    size_t straight_flush {};
    size_t four_of_a_kind {}; // каре
    size_t full_house {};
    size_t flush {};
    size_t straight {};
    size_t three_of_a_kind {};
    size_t two_pair {};
    size_t one_pair {};
    size_t high_card {};
  };

  // вероятности выпадения разных комбинаций
  staticx double chance_royal_flush      = 0.00000153907716933;
  staticx double chance_straight_flush   = 0.00001385169452396;
  staticx double chance_four_of_a_kind   = 0.00024009603841537;
  staticx double chance_full_house       = 0.00144057623049220;
  staticx double chance_flush            = 0.00196540154523348;
  staticx double chance_straight         = 0.00392464678178964;
  staticx double chance_three_of_a_kind  = 0.02112845138055222;
  staticx double chance_two_pair         = 0.04753901560624250;
  staticx double chance_one_pair         = 0.42256902761104442;
  staticx double chance_high_card        = 0.50117739403453687;

public:
  Poker() {
    cfor (s, 4)
    cfor (r, 13) {
      Card card;
      card.rang = r;
      card.suit = s;
      _cards.emplace_back(card);
    }

    _err_graph = new_unique<Plotter>(
      U"Уровень ошибки", 
      [this]{ return calculate_error(); },
      450, 64, 1000, Vec(10, 270)
    );
  }

  void update(Stl_rnd& rnd_gen, uint samples) override {
    // чекаем на свич генератора
    auto gen_ptr = rnd_gen.gen.get();
    if (_prev_gen != gen_ptr) {
      _prev_gen = gen_ptr;
      _rounds = 0;
      _stats = {};
    }

    cfor (_, samples) {
      std::shuffle(_cards.begin(), _cards.end(), rnd_gen);
      ++_rounds;
      calculate_stats();
    }

    _err_graph->update();
  }

  void draw(Image& dst) const override {
    ret_if (_rounds == 0);
    ret_if (!_prev_gen);

    utf32 stats_text;
    const double rounds_real = _rounds;
    const uint P = 7;
    cauto total_error = calculate_error();
    stats_text = U"Статистика по комбинациям:\n"
      U"Royal flush ...... " + n2s<utf32>(_stats.royal_flush / rounds_real, P)     + U"/" + n2s<utf32>(chance_royal_flush, P) + U"\n"
      U"Straight flush ... " + n2s<utf32>(_stats.straight_flush / rounds_real, P)  + U"/" + n2s<utf32>(chance_straight_flush, P) + U"\n"
      U"Four of a kind ... " + n2s<utf32>(_stats.four_of_a_kind / rounds_real, P)  + U"/" + n2s<utf32>(chance_four_of_a_kind, P) + U"\n"
      U"Full house ....... " + n2s<utf32>(_stats.full_house / rounds_real, P)      + U"/" + n2s<utf32>(chance_full_house, P) + U"\n"
      U"Flush ............ " + n2s<utf32>(_stats.flush / rounds_real, P)           + U"/" + n2s<utf32>(chance_flush, P) + U"\n"
      U"Straight ......... " + n2s<utf32>(_stats.straight / rounds_real, P)        + U"/" + n2s<utf32>(chance_straight, P) + U"\n"
      U"Three of a kind .. " + n2s<utf32>(_stats.three_of_a_kind / rounds_real, P) + U"/" + n2s<utf32>(chance_three_of_a_kind, P) + U"\n"
      U"Two pair ......... " + n2s<utf32>(_stats.two_pair / rounds_real, P)        + U"/" + n2s<utf32>(chance_two_pair, P) + U"\n"
      U"One pair ......... " + n2s<utf32>(_stats.one_pair / rounds_real, P)        + U"/" + n2s<utf32>(chance_one_pair, P) + U"\n"
      U"High card ........ " + n2s<utf32>(_stats.high_card / rounds_real, P)       + U"/" + n2s<utf32>(chance_high_card, P) + U"\n"
      U"Раздач     : " + n2s<utf32>(_rounds) + U"\n"
      U"Отклонение : " + n2s<utf32>(total_error, P) + U"\n"
      U"Генератор  : " + g_gen_name + U"\n"
    ;
    graphic::system_mono->draw(dst, {10, 10}, stats_text);

    _err_graph->draw(dst);

    graphic::font->draw(dst, {17, dst.Y - 24}, U"[ Вероятность выпадения карт в Покере ]");
  };

private:
  Vector<Card> _cards;
  Stats _stats;
  size_t _rounds {};
  Rnd_gen_base* _prev_gen {}; // если поменяли генератор, сбрасываем статистику
  Unique<Plotter> _err_graph {};

  void calculate_stats() {
    // Берем первые 5 карт из перемешанной колоды
    std::array<Card, 5> hand;
    for (size_t i = 0; i < 5; ++i) {
      hand[i] = _cards[i];
    }

    // Сортируем карты по возрастанию ранга (от 0 до 12)
    std::sort(hand.begin(), hand.end(), [](const Card& a, const Card& b) {
      return a.rang < b.rang;
    });

    // 1. Проверка на Флеш (все карты одной масти)
    const bool is_flush = (hand[0].suit == hand[1].suit &&
                           hand[0].suit == hand[2].suit &&
                           hand[0].suit == hand[3].suit &&
                           hand[0].suit == hand[4].suit);

    // 2. Проверка на Стрит (последовательные ранги)
    // Обычный стрит: каждый следующий ранг строго на 1 больше предыдущего
    const bool is_regular_straight = (hand[1].rang == hand[0].rang + 1 &&
                                      hand[2].rang == hand[0].rang + 2 &&
                                      hand[3].rang == hand[0].rang + 3 &&
                                      hand[4].rang == hand[0].rang + 4);

    // Стрит от Туза (Колесо / Колесообразный стрит): ранги 0, 1, 2, 3 и 12 (Туз)
    const bool is_ace_low_straight = (hand[0].rang == 0 && 
                                      hand[1].rang == 1 && 
                                      hand[2].rang == 2 && 
                                      hand[3].rang == 3 && 
                                      hand[4].rang == 12);

    const bool is_straight = is_regular_straight || is_ace_low_straight;

    // 3. Подсчет одинаковых рангов (для пар, троек, каре и фулл-хаусов)
    // Так как рука отсортирована, одинаковые ранги идут строго друг за другом
    int pairs_count = 0;
    int trips_count = 0;
    int quads_count = 0;

    // Считаем вхождения каждого номинала прямо по сортированной руке
    for (size_t i = 0; i < 5; ) {
      size_t j = i + 1;
      while (j < 5 && hand[j].rang == hand[i].rang) {
        ++j;
      }
      size_t count = j - i;
      if (count == 4) quads_count++;
      elif (count == 3) trips_count++;
      elif (count == 2) pairs_count++;
      i = j;
    }

    // 4. Определение комбинации по иерархии (от старшей к младшей)
    if (is_flush && is_straight) {
      // Роял-флеш — это обычный стрит-флеш, который заканчивается Тузом (ранг 12).
      // Важно: стрит-флеш А-2-3-4-5 заканчивается на Туза, но Роял-флешем не является.
      if (hand[4].rang == 12 && !is_ace_low_straight) {
        _stats.royal_flush++;
      } else {
        _stats.straight_flush++;
      }
    } 
    elif (quads_count == 1) {
      _stats.four_of_a_kind++;
    } 
    elif (trips_count == 1 && pairs_count == 1) {
      _stats.full_house++;
    } 
    elif (is_flush) {
      _stats.flush++;
    } 
    elif (is_straight) {
      _stats.straight++;
    } 
    elif (trips_count == 1) {
      _stats.three_of_a_kind++;
    } 
    elif (pairs_count == 2) {
      _stats.two_pair++;
    } 
    elif (pairs_count == 1) {
      _stats.one_pair++;
    } 
    else {
      _stats.high_card++;
    }
  }

  double calculate_error() const {
    const double rounds_real = _rounds;
    cauto stat_royal_flush = _stats.royal_flush / rounds_real;
    cauto stat_straight_flush = _stats.straight_flush / rounds_real;
    cauto stat_four_of_a_kind = _stats.four_of_a_kind / rounds_real;
    cauto stat_full_house = _stats.full_house / rounds_real;
    cauto stat_flush = _stats.flush / rounds_real;
    cauto stat_straight = _stats.straight / rounds_real;
    cauto stat_three_of_a_kind = _stats.three_of_a_kind / rounds_real;
    cauto stat_two_pair = _stats.two_pair / rounds_real;
    cauto stat_one_pair = _stats.one_pair / rounds_real;
    cauto stat_high_card = _stats.high_card / rounds_real;
    return
      std::abs(chance_royal_flush - stat_royal_flush) +
      std::abs(chance_straight_flush - stat_straight_flush) +
      std::abs(chance_four_of_a_kind - stat_four_of_a_kind) +
      std::abs(chance_full_house - stat_full_house) +
      std::abs(chance_flush - stat_flush) +
      std::abs(chance_straight - stat_straight) +
      std::abs(chance_three_of_a_kind - stat_three_of_a_kind) +
      std::abs(chance_two_pair - stat_two_pair) +
      std::abs(chance_one_pair - stat_one_pair) +
      std::abs(chance_high_card - stat_high_card);
  }
}; // Poker

// просто квадраты с шумом
class Noise_squares final: public Rnd_test_base {
  Image _map1, _map2, _map3, _map4;
  std::bernoulli_distribution _dist{0.5};
  std::uniform_int_distribution<u32_t> _dist2{0, 255};
  std::uniform_real_distribution<real> _distf{0, 1};

public:
  sconst uint SZ = 96;
  sconst uint offx = 17;
  sconst uint offy = offx;
  sconst uint spacex = 30;

  inline explicit Noise_squares()
  : _map1(SZ, SZ)
  , _map2(SZ, SZ)
  , _map3(SZ, SZ)
  , _map4(SZ, SZ)
  {}

  inline void update(Stl_rnd& rnd_gen, uint _) override {
    for (rauto c: _map1)
      c = _dist(rnd_gen) ? Pal8::white : Pal8::black;
    for (rauto c: _map2)
      c = _dist2(rnd_gen);
    for (rauto c: _map3)
      c = Pal8::from_real(_distf(rnd_gen));
    for (rauto c: _map4)
      c = Pal8::from_real(_distf(rnd_gen), true);
  }

  inline void draw(Image& dst) const override {
    insert(dst, _map1, {offx, offy});
    insert(dst, _map2, {offx + SZ + spacex, offy});
    insert(dst, _map3, {offx + (SZ + spacex) * 2, offy});
    insert(dst, _map4, {offx + (SZ + spacex) * 3, offy});

    graphic::font->draw(dst, {17, dst.Y - 24},
      U"[ Квадраты со случайными цветами ]");
  }
};

// Вычисление числа Пи методом Монте-Карло
class Motne_pi final: public Rnd_test_base {
public:
  staticx uint offx = 15;
  staticx uint offy = offx;
  staticx uint areax = 256;
  staticx uint areay = areax;
  staticx uint radius = areax;

  explicit Motne_pi()
  : _area(areax, areay)
  {
    reset_area();

    _err_graph = new_unique<Plotter>(
      U"Отклонение от эталона", 
      [this]->Plotter::Value { return calc_error(); },
      160, 64, 1000, Vec(280, 80)
    );
  }

  void update(Stl_rnd& rnd_gen, uint samples) override {
    // чекаем на свич генератора
    auto gen_ptr = rnd_gen.gen.get();
    if (_prev_gen != gen_ptr) {
      _prev_gen = gen_ptr;
      reset_area();
    }

    _area.fill(Pal8::black);
    draw_circle(_area, {0,0}, radius, Pal8::red);

    cfor (_, samples) {
      cauto x = _dist(rnd_gen);
      cauto y = _dist(rnd_gen);
      set_point(x, y);
    }

    _err_graph->update();
  }

  void draw(Image& dst) const override {
    return_if (_in_circle == 0);

    draw_area(dst, {offx, offy});

    cauto pi = calc_pi();
    graphic::font->draw(dst, {280, 17},
      U"Пи = " + n2s<utf32>(pi, 7) + U"\n" +
      U"В круге/Всего: " + n2s<utf32>(_in_circle) + U"/" + n2s<utf32>(_total) + U"\n"
      U"Отклонение: " + n2s<utf32>(calc_error(), 7) + U"\n"
    );
    graphic::font->draw(dst, {17, 290}, U"Генератор: " + g_gen_name);

    _err_graph->draw(dst);

    graphic::font->draw(dst, {17, dst.Y - 24},
      U"[ Вычисление π методом Монте-Карло ]");
  }

private:
  std::uniform_real_distribution<double> _dist{0.0, scast<double>(radius)};
  Rnd_gen_base* _prev_gen {};
  mutable Image _area;
  size_t _in_circle {}; // столько точек попало в круг
  size_t _total {}; // всего точек поставлено
  Unique<Plotter> _err_graph {};

  void draw_area(Image& dst, const Veci offset) const {
    insert(dst, _area, offset);
    draw_rect(dst, Recti(offset.x, offset.y, areax, areay), Pal8::white);
  }

  void reset_area() {
    _in_circle = 0;
    _total = 0;
  }

  void set_point(double x, double y) {
    cauto is_in = ((x*x + y*y) <= (radius*radius));
    cauto ux = std::min(scast<uint>(x), areax - 1);
    cauto uy = std::min(scast<uint>(y), areay - 1);
    _area[ux, uy] = is_in ? Pal8::red : Pal8::white;
    _in_circle += is_in ? 1 : 0;
    ++_total;
  }

  double calc_pi() const { return 4 * (scast<double>(_in_circle) / _total); }
  double calc_error() const { return std::abs(std::numbers::pi_v<double> - calc_pi()); }
}; // Motne_pi

// Рисует график распределения самых частых цифр
class Distribution final: public Rnd_test_base {
  sconst int offx = 17;
  sconst int offy = offx;
  sconst uint WIDTH = 512 - offx * 2;
  sconst uint HEIGHT = 150;
  Vector<uint> _dist_map;
  std::uniform_int_distribution<uint> _dist{0, WIDTH-1};
  uint _maximum; // поможет подгонать по высоте

public:
  explicit Distribution(): _dist_map(WIDTH) {}

  void update(Stl_rnd& rnd_gen, uint samples) override {
    assert(!_dist_map.empty());

    std::fill(_dist_map.begin(), _dist_map.end(), 0);
    _maximum = 0;

    cfor (_, samples) {
      cauto idx = _dist(rnd_gen);
      auto& count = _dist_map.at(idx);
      ++count;
      _maximum = std::max(count, _maximum);
    }
  }

  void draw(Image& dst) const override {
    const Recti rect(offx, offy, WIDTH, HEIGHT);
    draw_rect(dst, rect, Pal8::white);

    ret_if(_maximum == 0);
    cauto HMUL = 1.0 / scast<double>(_maximum);

    cfor (x, _dist_map.size()) {
      cauto height = _dist_map[x] * HMUL * HEIGHT;
      cfor(y, height)
        dst.set(offx + x, offy + HEIGHT - 1 - y, Pal8::white, {});
    }

    graphic::font->draw(dst, {17, dst.Y - 24},
      U"[ Распределение чисел ]");
  }
};

class Walkers final: public Rnd_test_base {
public:
  explicit Walkers()
  : _path(graphic::width, graphic::height)
  , _walkers(3)
  {
    reset();
  }

  void update(Stl_rnd& rnd_gen, uint samples) override {
    // чекаем на свич генератора
    auto gen_ptr = rnd_gen.gen.get();
    if (_prev_gen != gen_ptr) {
      _prev_gen = gen_ptr;
      reset();
    }

    cfor (_, samples) {
      ++_steps;
      walk(rnd_gen);
    
      for (crauto w: _walkers)
        _path.set<&blend_diff>(w.x, w.y, Pal8::white, {});
    }
  }

  void draw(Image& dst) const override {
    insert_fast(dst, _path);
    draw_text(dst);

    graphic::font->draw(dst, {17, dst.Y + 40},
      U"[ Случайно ползущие червячки ]");
  }

private:
  staticx real SPEED = 0.1;
  std::uniform_real_distribution<real> _dist{-SPEED, SPEED};
  Rnd_gen_base* _prev_gen {};
  Image _path;
  Vector<Vec> _walkers;
  size_t _steps;

  void reset() {
    _path.fill(Pal8::black);

    for (auto& w: _walkers) {
      w.x = _path.X / 2.0;
      w.y = _path.Y / 2.0;
    }

    _steps = 0;
  }

  void walk(Stl_rnd& rnd_gen) {
    for (auto& w: _walkers) {
      w.x += _dist(rnd_gen);
      w.y += _dist(rnd_gen);
    }
  }

  void draw_text(Image& dst) const {
    cauto gen_name =
      U"Генератор: " + g_gen_name + U"\n"
      U"Итераций: " + n2s<utf32>(_steps) + U"\n"
    ;
    cauto gen_name_sz = graphic::font->text_size(gen_name);
    cauto gen_name_pos = center_point(Veci(dst.X, dst.Y + 50), gen_name_sz);
    cauto pad = 3;
    Recti gen_rect(gen_name_pos.x-pad, gen_name_pos.y-pad,
      gen_name_sz.x+2*pad, gen_name_sz.y+2*pad);
    draw_rect_filled<&blend_readable>(dst, gen_rect, Pal8::black);
    graphic::font->draw(dst, gen_name_pos, gen_name);
  }
};

// просто квадраты с шумом
class Ones_and_zeros final: public Rnd_test_base {
  Rnd_gen_base* _prev_gen {};
  std::bernoulli_distribution _dist{0.5};
  size_t ones {};
  size_t bits {}; // total bits

public:
  void reset() {
    ones = bits = 0;
  }

  void update(Stl_rnd& rnd_gen, uint steps) override {
    // чекаем на свич генератора
    auto gen_ptr = rnd_gen.gen.get();
    if (_prev_gen != gen_ptr) {
      _prev_gen = gen_ptr;
      reset();
    }

    cfor (_, steps) {
      cauto bit = _dist(rnd_gen);
      ++bits;
      ones += bit ? 1 : 0;
    }
  }

  void draw(Image& dst) const override {
    cauto SCALE = 150;
    cauto WIDTH = 300;
    cauto HEIGHT = 40;
    const int center_x = dst.X / 2;
    const Recti BORDER(
      center_x - (WIDTH / 2),
      (dst.Y / 2) - (HEIGHT / 2),
      WIDTH, HEIGHT );
    const i64_t shift = i64_t(bits / 2) - i64_t(ones); // Отклонение в битах
    const int px_offset = scast<int>(shift / SCALE);
    const int half_w = WIDTH / 2;
    const int clamped_offset = std::clamp(px_offset, -half_w, half_w);
    const int rect_x = (clamped_offset < 0) ? (center_x + clamped_offset) : center_x;
    const int rect_w = std::abs(clamped_offset);
    const Recti shift_rect(rect_x, BORDER.pos.y, rect_w, HEIGHT);

    // граница хорошего рандома:
    const double three_sigma_bits = 1.5 * std::sqrt(scast<double>(bits));
    const int bound_px = std::min(half_w, scast<int>(three_sigma_bits / SCALE));
    const auto bar_color = (std::abs(px_offset) > bound_px) ? Pal8::red : Pal8::white;

    if (bound_px > 0) {
      const int y_top = BORDER.pos.y - 5;
      const int y_bot = BORDER.pos.y + BORDER.size.y + 5;
      // Левая граница (-3σ)
      draw_line(dst,
        Vec(center_x - bound_px, y_top),
        Vec(center_x - bound_px, y_bot), Pal8::gray);
      // Правая граница (+3σ)
      draw_line(dst,
        Vec(center_x + bound_px, y_top),
        Vec(center_x + bound_px, y_bot), Pal8::gray);
    }
    draw_rect_filled(dst, shift_rect, bar_color);
    draw_rect(dst, BORDER, Pal8::white);
    draw_line( dst,
      Vec(dst.X / 2, BORDER.pos.y - 10),
      Vec(dst.X / 2, BORDER.pos.y + BORDER.size.y + 10),
      Pal8::white );

    graphic::font->draw(dst, {center_x - 100, (dst.Y / 2 + 40)}, U"Единиц "
      + n2s<utf32>(ones) + U'/' + n2s<utf32>(bits)
      + U" (" + n2s<utf32>(bits / 2.0 - ones, 1) + U')');
    graphic::font->draw(dst, {center_x - 100, (dst.Y / 2 + 55)}, U"Генератор " + g_gen_name);

    graphic::font->draw(dst, {17, dst.Y - 24}, U"[ Отклонение нулей и единиц ]");
  }
};

struct Scene_random_test::Impl {
  Vector<Unique<Rnd_test_base>> _tests {};
  Rnd_test_base* _cur_test {};
  size_t _test_idx {0};

  Stl_rnd _rnd_gen {};
  size_t _rnd_gen_idx {0};

  uint _samples;
  size_t _samples_idx {2};

  inline Impl() {
    _tests.emplace_back(new_unique<Walkers>());
    _tests.emplace_back(new_unique<Motne_pi>());
    _tests.emplace_back(new_unique<Ones_and_zeros>());
    _tests.emplace_back(new_unique<Noise_squares>());
    _tests.emplace_back(new_unique<Distribution>());
    _tests.emplace_back(new_unique<Poker>());
    set_samples(0);
    set_test(0);
    set_gen(0);

    print_inputs();
  }

  inline void print_inputs() {
    hpw::message_mgr->move(Message{
      .text=U"Управление:\n  "
        + get_key_name(hpw::keycode::up) + U"/"
        + get_key_name(hpw::keycode::down) + U" - Сменить генератор рандома.\n  "
        + get_key_name(hpw::keycode::left) + U"/"
        + get_key_name(hpw::keycode::right) + U" - Следующий тест.\n  "
        + get_key_name(hpw::keycode::focus) + U" + "
        + get_key_name(hpw::keycode::up) + U"/"
        + get_key_name(hpw::keycode::down) + U" - Изменить размер выборки.\n  ",
      .bf = &blend_diff
    });
  }

  inline void update(const Delta_time dt) {
    if (is_pressed_once(hpw::keycode::escape)) hpw::scene_mgr.back();
    if (is_pressed_once(hpw::keycode::left))  set_test(-1);
    if (is_pressed_once(hpw::keycode::right)) set_test(+1);

    if (is_pressed(hpw::keycode::focus)) {
      if (is_pressed_once(hpw::keycode::up))   set_samples(+1);
      if (is_pressed_once(hpw::keycode::down)) set_samples(-1);
    } else {
      if (is_pressed_once(hpw::keycode::up))   set_gen(-1);
      if (is_pressed_once(hpw::keycode::down)) set_gen(+1); 
    }

    assert(_cur_test);
    _cur_test->update(_rnd_gen, _samples);
  }

  inline void draw(Image& dst) const {
    dst.fill({});
    
    assert(_cur_test);
    _cur_test->draw(dst);
  }

  inline void set_gen(int idx_offset) {
    cauto gens = rnd_gens();
    assert(!gens.empty());
    int idx = _rnd_gen_idx + idx_offset;
    if (idx < 0)
      idx += gens.size();
    _rnd_gen_idx = idx % gens.size();
    cauto name = gens.at(_rnd_gen_idx);
    g_gen_name = utf8_to_32(name);
    _rnd_gen = std::move(make_rnd_gen(name));

    hpw::message_mgr->move(Message{
      .text=U"Генератор: " + g_gen_name, .bf=&blend_diff });
  }

  inline void set_test(int idx_offset) {
    assert(!_tests.empty());
    int idx = _test_idx + idx_offset;
    if (idx < 0)
      idx += _tests.size();
    _test_idx = idx % _tests.size();
    _cur_test = _tests.at(_test_idx).get();

    hpw::message_mgr->move(Message{
      .text=U"Тест №: " + n2s<utf32>(_test_idx+1), .bf=&blend_diff });
  }

  inline void set_samples(int idx_offset) {
    sconst Vector<uint> table {
      100,
      1000,
      4096,
      10'000,
      50'000,
      200'000,
      1'000'000,
    };
    int idx = _samples_idx + idx_offset;
    if (idx < 0)
      idx += table.size();
    _samples_idx = idx % table.size();
    _samples = table.at(_samples_idx);

    hpw::message_mgr->move(Message{
      .text=U"Выборка: " + n2s<utf32>(_samples), .bf=&blend_diff });
  }
}; // Impl

MAKE_SCENE_CLASS_IMPL(Scene_random_test)
