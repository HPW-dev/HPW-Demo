#include "pch.hpp"
#include "random.hpp"
#include "rand-table-256.hpp"
#include "xorshift.hpp"


// нужен для next_splitmix64
static u64_t splitmix64_seed {97997};

// Помогает заполнять стейты рандомам
static u64_t next_splitmix64() {
  u64_t z = (splitmix64_seed += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

namespace { byte table_idx {0}; }
static inline cr<byte> table_rndb() {
  return rand_table_256[table_idx++];
}

static inline uint RPNG(u32_t& state) {
  state = 8'253'729u * state + 2'396'403u;
  state %= 32'767u;
  return state;
}

static inline u32_t lcg_parkmiller(u32_t& state) {
  // Precomputed parameters for Schrage's method
  constexpr u32_t M = 0x7fffffff;
  constexpr u32_t A = 48271;
  constexpr u32_t Q = M / A;    // 44488
  constexpr u32_t R = M % A;    //  3399
  u32_t div = state / Q;	// max: M / Q = A = 48,271
  u32_t rem = state % Q;	// max: Q - 1     = 44,487
  i32_t s = rem * A;	// max: 44,487 * 48,271 = 2,147,431,977 = 0x7fff3629
  i32_t t = div * R;	// max: 48,271 *  3,399 =   164,073,129
  i32_t result = s - t;
  if (result < 0)
    result += M;
  return state = result;
}

// ------------------[ STL-френдли рандомы ]------------------------------------

class Rnd_gen_table final: public Rnd_gen_base {
  uint8_t _idx;
public:
  explicit Rnd_gen_table(cr<Seed> seed) { _idx = seed.old_seed % 256; }
  result_type operator()() override {
    cauto a = rand_table_256[_idx++];
    cauto b = rand_table_256[_idx++];
    cauto c = rand_table_256[_idx++];
    cauto d = rand_table_256[_idx++];
    return (a << 24) | (b << 16) | (c << 8) | d;
  }
};

class Rnd_gen_rpng final: public Rnd_gen_base {
  u32_t _state;
public:
  explicit Rnd_gen_rpng(cr<Seed> seed) {
    _state = seed.old_seed;
    if (_state == 0)
      _state = 97997;
  }
  result_type operator()() override { 
    cauto a = RPNG(_state);
    cauto b = RPNG(_state);
    cauto c = RPNG(_state);
    return (a << 17) | (b << 2) | (c & 3);
  }
};

class Rnd_gen_mt19937 final: public Rnd_gen_base {
  std::mt19937 _gen;
public:
  explicit Rnd_gen_mt19937(cr<Seed> seed) { _gen.seed(seed.old_seed); }
  result_type operator()() override {
    static_assert (_gen.max() == Rnd_gen_base::max(), "mt19937.max() != Rnd_gen_base::max()");
    return _gen();
  }
};

class Rnd_gen_minstd final: public Rnd_gen_base {
  std::independent_bits_engine<std::minstd_rand, 32, Rnd_gen_base::result_type> _gen;
public:
  explicit Rnd_gen_minstd(cr<Seed> seed) { _gen.seed(seed.old_seed); }
  result_type operator()() override { return _gen(); }
};

class Rnd_gen_parkmiller final: public Rnd_gen_base {
  u32_t _state;
public:
  explicit Rnd_gen_parkmiller(cr<Seed> seed) { _state = seed.old_seed; }
  result_type operator()() override {
    cauto a = lcg_parkmiller(_state);
    cauto b = lcg_parkmiller(_state);
    return (a << 1) | (b & 1);
  }
};

class Rnd_gen_well19937 final: public Rnd_gen_base {
  // Константы алгоритма WELL19937
  staticx size_t W = 32;
  staticx size_t R = 624;
  staticx size_t M1 = 70;
  staticx size_t M2 = 179;
  staticx size_t M3 = 449;

  std::array<uint32_t, R> state_;
  size_t index_ = 0;

public:
  explicit Rnd_gen_well19937(cr<Seed> seed = {}) {
    splitmix64_seed = seed.old_seed;
    for (size_t i = 0; i < R; i += 2) {
      cauto x = next_splitmix64();
      state_[i]     = scast<u32_t>(x);      
      state_[i + 1] = scast<u32_t>(x >> 32);
    }
  }

  result_type operator()() override {
    // Оптимальный расчет индексов со сдвигами по модулю R (624)
    size_t index_m1 = (index_ + M1 >= R) ? (index_ + M1 - R) : (index_ + M1);
    size_t index_m2 = (index_ + M2 >= R) ? (index_ + M2 - R) : (index_ + M2);
    size_t index_m3 = (index_ + M3 >= R) ? (index_ + M3 - R) : (index_ + M3);

    size_t index_prev = (index_ == 0) ? (R - 1) : (index_ - 1);

    const u32_t z0 = state_[index_prev];
    const u32_t z1 = state_[index_] ^ (state_[index_m1] ^ (state_[index_m1] >> 8));
    const u32_t z2 = (state_[index_m2] ^ (state_[index_m2] << 19)) ^ (state_[index_m3] ^ (state_[index_m3] << 14));
      
    const u32_t z3 = z1 ^ z2;
    const u32_t z4 = (z0 ^ (z0 << 11)) ^ (z1 ^ (z1 << 7)) ^ (z2 ^ (z2 << 13));
    state_[index_] = z3;
    state_[index_prev] = z4;
    // Смещение индекса по кольцевому буферу
    index_ = index_prev;
    return state_[index_];
  }
}; // Rnd_gen_well19937

class Rnd_gen_xorshift128 final: public Rnd_gen_base {
  xorshift128_state _state {};
public:
  explicit Rnd_gen_xorshift128(cr<Seed> seed) {
    splitmix64_seed = seed.old_seed;
    _state.a ^= next_splitmix64();
    _state.b ^= next_splitmix64();
    _state.c ^= next_splitmix64();
    _state.d ^= next_splitmix64();
  }
  result_type operator()() override { return xorshift128(_state); }
};

class Rnd_gen_xoshiro256plus final: public Rnd_gen_base {
  staticx size_t STATE_SZ = 4;
  u64_t s_xoshiro256[STATE_SZ];

  static inline u64_t rotl(const u64_t x, int k) {
    return (x << k) | (x >> (64 - k));
  }

public:
  explicit Rnd_gen_xoshiro256plus(cr<Seed> seed) {
    splitmix64_seed = seed.old_seed;
    cfor(i, STATE_SZ)
      s_xoshiro256[i] = next_splitmix64();
  }

  result_type operator()() override {
    // Выходное преобразование "+" для 64-битной версии
    const u64_t result_u64 = s_xoshiro256[0] + s_xoshiro256[3];

    // Продвижение состояния xoshiro256
    const u64_t t = s_xoshiro256[1] << 17;

    s_xoshiro256[2] ^= s_xoshiro256[0];
    s_xoshiro256[3] ^= s_xoshiro256[1];
    s_xoshiro256[1] ^= s_xoshiro256[2];
    s_xoshiro256[0] ^= s_xoshiro256[3];

    s_xoshiro256[2] ^= t;
    s_xoshiro256[3] = rotl(s_xoshiro256[3], 45);

    // Возвращаем u32_t (сдвигаем, так как младшие биты у версии "+" имеют линейные зависимости)
    return scast<u32_t>(result_u64 >> 32);
  }
};

// CG-XSL-RR 128
class Rnd_gen_pcg64 final: public Rnd_gen_base {
  using u128_t = __uint128_t;
  // 128-битное состояние и приращение (stream / sequence)
  u128_t state;
  u128_t inc;

  // Официальный 128-битный множитель PCG64
  constx u128_t MULT = (scast<u128_t>(2549297995355413924ULL) << 64) | 4865540595714422341ULL;

  static inline u64_t rotr(const u64_t x, int k) {
    return (x >> k) | (x << ((-k) & 63));
  }

public:
  explicit Rnd_gen_pcg64(cr<Seed> seed) {
    splitmix64_seed = seed.old_seed;

    // Генерируем 128 бит начального состояния и 128 бит для потока (stream)
    const u128_t init_state =
        (scast<u128_t>(next_splitmix64()) << 64) | next_splitmix64();
    const u128_t init_seq =
        (scast<u128_t>(next_splitmix64()) << 64) | next_splitmix64();

    // Инициализация по официальной спецификации PCG:
    // inc обязан быть нечетным числом
    state = 0U;
    inc = (init_seq << 1U) | 1U;
    (*this)();
    state += init_state;
    (*this)();
  }

  result_type operator()() override {
    const u128_t oldstate = state;

    // Продвижение 128-битного LCG состояния
    state = oldstate * MULT + inc;

    // Выходная перестановка XSL-RR (128 бит -> 64 бит)
    const u64_t xorshifted = scast<u64_t>((oldstate >> 64U) ^ oldstate);
    const int rot = scast<int>(oldstate >> 122U);
    const u64_t result_u64 = rotr(xorshifted, rot);

    // В отличие от xoshiro256+, у PCG64 все 64 бита равноценны,
    // но раз result_type — это u32_t, берем старшие 32 бита (или можно младшие)
    return scast<u32_t>(result_u64 >> 32);
  }
};

// рандом из эмулятора A26
class Rnd_gen_a26 final : public Rnd_gen_base {
  uint16_t _state;

  inline uint8_t step_tia() {
    uint16_t bit = ((_state >> 4) ^ (_state >> 8)) & 1;
    _state = (_state << 1) | bit;
    return static_cast<uint8_t>(_state & 0xFF);
  }

public:
  inline explicit Rnd_gen_a26(cr<Seed> seed) { 
    _state = (seed.old_seed == 0)
      ? 0x1FF
      : (seed.old_seed & 0x1FF); 
  }
  result_type operator()() override {
    cauto a = step_tia();
    cauto b = step_tia();
    cauto c = step_tia();
    cauto d = step_tia();
    return (a << 24) | (b << 16) | (c << 8) | d;
  }
};

// Рандом на основе хэшера FNV-1a
class Rnd_gen_fnv1a final : public Rnd_gen_base {
  u32_t _counter;
  // Классические константы для 32-битного FNV-1a
  static constexpr u32_t FNV_prime = 16777619u;
  static constexpr u32_t FNV_offset_basis = 2166136261u;

  inline u32_t hash_u32(u32_t value) {
    u32_t hash = FNV_offset_basis;

    hash ^= (value & 0xFF);
    hash *= FNV_prime;

    hash ^= ((value >> 8) & 0xFF);
    hash *= FNV_prime;

    hash ^= ((value >> 16) & 0xFF);
    hash *= FNV_prime;

    hash ^= ((value >> 24) & 0xFF);
    hash *= FNV_prime;

    return hash;
  }

public:
  explicit Rnd_gen_fnv1a(cr<Seed> seed) { _counter = seed.old_seed; }
  result_type operator()() override { return hash_u32(_counter++); }
};

class Rnd_gen_well512 final : public Rnd_gen_base {
  staticx size_t WELL512_STATE_SIZE = 16;
  u32_t state[WELL512_STATE_SIZE];
  u32_t index {};
public:
  explicit Rnd_gen_well512(cr<Seed> seed) {
    splitmix64_seed = seed.old_seed;
    cfor (i, WELL512_STATE_SIZE)
      state[i] = next_splitmix64();
  }
  result_type operator()() override {
    u32_t idx = this->index;
    
    u32_t a = this->state[idx];
    u32_t c = this->state[(idx + 13) & 15];
    u32_t b = a ^ (a << 16) ^ c ^ (c << 15);
    
    c = this->state[(idx + 9) & 15];
    c ^= (c >> 11);
    
    a = this->state[idx] = b ^ c;
    u32_t d = a ^ ((a << 5) & 0xDA442E16U);
    
    idx = (idx + 15) & 15;
    a = this->state[idx];
    
    this->state[idx] = a ^ b ^ d ^ (a << 2) ^ (b << 18) ^ (c << 28);
    this->index = idx;
    
    return this->state[idx];
  }
};

// Small Fast Counting
class Rnd_gen_sfc64 final: public Rnd_gen_base {
  u64_t a;
  u64_t b;
  u64_t c;
  u64_t counter;

  static inline u64_t rotl(const u64_t x, int k) {
    return (x << k) | (x >> (64 - k));
  }

public:
  Rnd_gen_sfc64() : Rnd_gen_sfc64(Seed{}) {}

  explicit Rnd_gen_sfc64(cr<Seed> seed) {
    splitmix64_seed = seed.old_seed;
    
    // Инициализируем три 64-битных слова состояния через splitmix64
    a = next_splitmix64();
    b = next_splitmix64();
    c = next_splitmix64();
    counter = 1;

    // Обязательный "прогрев" (12–18 шагов) по спецификации SFC64,
    // чтобы перемешать начальное состояние
    cfor(i, 12)
      (*this)();
  }

  result_type operator()() override {
    // Вычисляем результат и инкрементируем счетчик (гарантирует минимальный период >= 2^64)
    const u64_t tmp = a + b + counter++;

    // Перемешивание состояния (константы 11, 3, 24 — официальные для 64-битной версии)
    a = b ^ (b >> 11);
    b = c + (c << 3);
    c = rotl(c, 24) + tmp;

    // Возвращаем старшие 32 бита (хотя у SFC64 все 64 бита качественные)
    return scast<u32_t>(tmp >> 32);
  }
};


namespace {
  Seed main_seed {};
  u32_t seed {1};
  u32_t rndr_fast_rpng {1};
  u32_t rnd_fast_lcg_state {1};
  u32_t rndu_fast_lcg_state {1};
  u32_t rndb_lcg_state {1};
  std::minstd_rand rndr_graphic_gen {97997};

#ifdef DEBUG
  using Main_generator = std::minstd_rand;
#else
  using Main_generator = Rnd_gen_pcg64;
#endif
  Main_generator main_generator {};
}


// прогрев генераторов
static inline void init_generators() {
  cfor (_, 10u) {
    do_not_optimize(rndb());
    do_not_optimize(rnd());
    do_not_optimize(rndu());
    do_not_optimize(rndr());
    do_not_optimize(rndb_fast());
    do_not_optimize(rnd_fast());
    do_not_optimize(rndu_fast());
    do_not_optimize(rndr_fast());
  }
}

void set_rnd_seed(Seed s) {
  #pragma omp critical(rnd_seed_section)
  {
    seed = s.old_seed;
    if (seed == 0) {
      log_warning << "Seed 0 is bad, using seed 97997...";
      main_seed.old_seed = seed = 97'997u;
    }
    main_seed = s;
    srand(seed);
    rndr_fast_rpng = seed;
    rnd_fast_lcg_state = seed;
    rndu_fast_lcg_state = seed;
    rndb_lcg_state = seed;
    #ifdef DEBUG
      main_generator = decltype(main_generator)(seed);
    #else
      main_generator = decltype(main_generator)(main_seed);
    #endif
    rndr_graphic_gen.seed(seed);
    table_idx = seed % 256;
    splitmix64_seed = seed ^ (seed * 123);
  } // omp critical

  init_generators();
}

byte rndb() {
  byte ret;
  #pragma omp critical(rndb_section)
  {
  #ifdef DEBUG
    ret = lcg_parkmiller(rndb_lcg_state);
  #else
    std::uniform_int_distribution<uint> dist(0, 255);
    ret = dist(main_generator);
  #endif
  }
  return ret;
}

i32_t rnd(i32_t rmin, i32_t rmax) {
  ret_if (rmin >= rmax, rmin);
  i32_t ret;
  #pragma omp critical(rnd_section)
  {
    std::uniform_int_distribution<i32_t> dist(rmin, rmax);
    ret = dist(main_generator);
  }
  return ret;
}

u32_t rndu(u32_t rmax) {
  return_if (rmax == 0, 0);
  u32_t ret;
  #pragma omp critical(rndu_section)
  { 
    std::uniform_int_distribution<u32_t> dist(0, rmax);
    ret = dist(main_generator);
  }
  return ret;
}

real rndr(real rmin, real rmax) {
  return_if (rmin >= rmax, rmin);
  real ret;
  #pragma omp critical(rndr_section)
  {
    std::uniform_real_distribution<real> dist(rmin, rmax);
    ret = dist(main_generator);
  }
  return ret;
}

u32_t get_rnd_seed() {
  u32_t ret;
  #pragma omp critical(rnd_seed_section)
  {
    ret = seed;
  }
  return ret;
}

byte rndb_fast() { return table_rndb(); }
i32_t rnd_fast() { return lcg_parkmiller(rnd_fast_lcg_state); }
u32_t rndu_fast() { return lcg_parkmiller(rndu_fast_lcg_state); }

i32_t rnd_fast(i32_t rmin, i32_t rmax) {
  cauto div = rmax - rmin + 1;
  assert(div);
  return rmin + (rnd_fast() % div);
}

u32_t rndu_fast(u32_t rmax) {
  ++rmax;
  assert(rmax);
  return rndu_fast() % rmax;
}

real rndr_fast(real rmin, real rmax) {
  cauto rd = RPNG(rndr_fast_rpng) * real(1.0 / 32767.0);
  return rmin + rd * (rmax - rmin);
}

real rndr_graphic(real rmin, real rmax) {
  return_if (rmin >= rmax, rmin);
  std::uniform_real_distribution<real> dist(rmin, rmax);
  return dist(rndr_graphic_gen);
}

using Rnd_gen_maker = std::function<Unique<Rnd_gen_base> ()>;
sconst std::unordered_map<Str, Rnd_gen_maker> _table {
  {"xoshiro256+", []{ return new_unique<Rnd_gen_xoshiro256plus>(main_seed); }},
  {"xorshift128", []{ return new_unique<Rnd_gen_xorshift128>(main_seed); }},
  {"Parkmiller", []{ return new_unique<Rnd_gen_parkmiller>(main_seed); }},
  {"WELL19937", []{ return new_unique<Rnd_gen_well19937>(main_seed); }},
  {"mt19937", []{ return new_unique<Rnd_gen_mt19937>(main_seed); }},
  {"WELL512", []{ return new_unique<Rnd_gen_well512>(main_seed); }},
  {"minstd", []{ return new_unique<Rnd_gen_minstd>(main_seed); }},
  {"FNV1-a", []{ return new_unique<Rnd_gen_fnv1a>(main_seed); }},
  {"SFC64", []{ return new_unique<Rnd_gen_sfc64>(main_seed); }},
  {"PCG64", []{ return new_unique<Rnd_gen_pcg64>(main_seed); }},
  {"table", []{ return new_unique<Rnd_gen_table>(main_seed); }},
  {"RPNG", []{ return new_unique<Rnd_gen_rpng>(main_seed); }},
  {"a26", []{ return new_unique<Rnd_gen_a26>(main_seed); }},
};

Strs rnd_gens() {
  Strs ret;
  for (crauto [name, _]: _table)
    ret.push_back(name);
  return ret;
}

Stl_rnd make_rnd_gen(cr<Str> name) {
  try {
    return Stl_rnd{.gen = std::move(_table.at(name)())};
  } catch (...) {
    error("error while making random generator (" << name << ")");
  }

  return {}; // заглушка для анализатора
}
