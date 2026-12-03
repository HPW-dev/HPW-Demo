#pragma once
#include <type_traits>
#include <utility>

#ifdef DEBUG
  #include <source_location>
  #include "log.hpp"
#endif

template <typename F, typename... Args>
inline auto safe_call_impl(const std::source_location& loc, F&& func, Args&&... args) 
-> std::invoke_result_t<F, Args...> 
{
  using RET = std::invoke_result_t<F, Args...>;

  if constexpr (std::is_constructible_v<bool, F>) {
    if (!func) {
      #ifdef DEBUG
        log_error << "safe_call - func is null at " 
                  << loc.file_name() << ":" << loc.line() 
                  << " (" << loc.function_name() << ")";
      #endif
            
      if constexpr (std::is_void_v<RET>) {
        return; 
      } else {
        return RET{};
      }
    }
  }

  return std::forward<F>(func)(std::forward<Args>(args)...);
}

#define safe_call(...) safe_call_impl(std::source_location::current(), __VA_ARGS__)
