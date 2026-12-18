#include "pch.hpp"
#include "mempool.hpp"

#ifndef ECOMEM
  inline std::atomic_size_t mem_pool_cur_bytes_used {0};
  inline std::atomic_size_t mem_pool_max_bytes_used {0};
#endif

Mem_pool::Mem_pool(std::size_t chunk_sz)
#ifndef ECOMEM
: source(chunk_sz)
#endif
{}

void Mem_pool::release() {
#ifndef ECOMEM
  auto local_deleters = std::move(deleters);
  deleters.clear();

  for (auto it = local_deleters.rbegin(); it != local_deleters.rend(); ++it)
    (*it)();

  source.release();
#endif

  m_allocated = 0;
}

Mem_pool::~Mem_pool() {
#ifndef ECOMEM
  release();
  print_used_bytes();
#endif
}

void Mem_pool::add_used_bytes(std::size_t sz) {
#ifndef ECOMEM
  const auto cur = mem_pool_cur_bytes_used.fetch_add(sz, std::memory_order_relaxed) + sz;
  auto max_val = mem_pool_max_bytes_used.load(std::memory_order_relaxed);
  while (cur > max_val && !mem_pool_max_bytes_used.compare_exchange_weak(
      max_val, cur, std::memory_order_relaxed)) {}
#endif
}

void Mem_pool::sub_used_bytes(std::size_t sz) {
#ifndef ECOMEM
  mem_pool_cur_bytes_used.fetch_sub(sz, std::memory_order_relaxed);
#endif
}

void Mem_pool::print_used_bytes() {
#ifndef ECOMEM
  const auto max_bytes = mem_pool_max_bytes_used.load(std::memory_order_relaxed);
  log_debug << "max mem usage in pool: " << max_bytes << " (" <<
    n2s(scast<real>(max_bytes) / (1024 * 1024), 3) << " mb)";
#endif
}
