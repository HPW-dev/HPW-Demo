#pragma once
#include <sstream>
#include <stdexcept>
#include "macro.hpp"
#include "str.hpp"

namespace hpw {

class Error final: public std::exception {
  const Str location {};
  const Str msg {};
  mutable Str last_err {};

public:
  Error() = default;
  ~Error() = default;

  explicit Error (cr<Str> _msg, cr<Str> _location={});
  Cstr what() const noexcept override;
  cr<decltype(msg)> get_msg() const;
  cr<decltype(location)> get_location() const;
}; // Error

} // hpw ns

#define raise(msg) do { \
  std::stringstream location; \
  std::stringstream msg_stream; \
  location << __FILE__ << ':' << __LINE__; \
  msg_stream << msg; \
  throw hpw::Error(msg_stream.str(), location.str()); \
} while (0)

#define raise_if(cond, msg) do { \
  if (cond) { \
    raise(msg); \
  } \
} while (0)

#define check_p(ptr) raise_if( !ptr, #ptr " is null")
#define hpw_assert(e) raise_if( !(e), #e)
