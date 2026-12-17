#include "pch.hpp"
#include "user.hpp"

utf32 strip_nickname(cr<utf32> in, size_t chars) {
  if (in.size() > chars)
    return utf32(in.begin(), in.begin() + chars) + U"...";
  return in;
}
