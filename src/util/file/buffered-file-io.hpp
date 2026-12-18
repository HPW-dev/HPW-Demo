#pragma once
#include <filesystem>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <format>
#include <array>
#include <ios>

#include "util/file/std-stream.hpp"
#include "util/num-types.hpp"
#include "util/error.hpp"
#include "util/str.hpp"


static_assert(std::endian::native == std::endian::little,
  "Big-endian platforms are not supported");

class Buffered_file {
public:
  static constexpr std::size_t buffer_size = 64 * 1024;

  Buffered_file(cr<Str> path, std::ios::openmode mode)
  : mode_(mode) {
    file_ = open_fstream(path, mode | std::ios::binary);
    raise_if (!file_.is_open(), std::format("failed to open file '{}'", path));
  }

  ~Buffered_file() {
    if (file_.is_open() && is_write_mode()) {
      try {
        flush();
      } catch (...) {
        // игнор вылета
      }
    }
  }

  Buffered_file(const Buffered_file&) = delete;
  Buffered_file& operator=(const Buffered_file&) = delete;
  Buffered_file(Buffered_file&&) noexcept = default;
  Buffered_file& operator=(Buffered_file&&) noexcept = default;

  void write(cp<char> data, std::streamsize size) {
    if (size <= 0) return;

    const auto* src = rcast<const std::uint8_t*>(data);
    auto remaining = scast<std::size_t>(size);

    while (remaining > 0) {
      const std::size_t space = buffer_size - write_pos_;
      const std::size_t chunk = std::min(remaining, space);

      std::memcpy(buffer_.data() + write_pos_, src, chunk);
      write_pos_ += chunk;
      src += chunk;
      remaining -= chunk;

      if (write_pos_ == buffer_size) {
        flush();
      }
    }
  }

  std::streamsize read(char* data, std::streamsize size) {
    if (size <= 0) return 0;

    auto* dst = rcast<std::uint8_t*>(data);
    auto remaining = scast<std::size_t>(size);
    std::streamsize total_read = 0;

    while (remaining > 0) {
      if (read_pos_ == read_end_) {
        if (!refill()) break;
      }

      const std::size_t available = read_end_ - read_pos_;
      const std::size_t chunk = std::min(remaining, available);

      std::memcpy(dst, buffer_.data() + read_pos_, chunk);
      read_pos_ += chunk;
      dst += chunk;
      remaining -= chunk;
      total_read += scast<std::streamsize>(chunk);
    }

    return total_read;
  }

  void flush() {
    if (write_pos_ > 0) {
      file_.write(rcast<cp<char>>(buffer_.data()), scast<std::streamsize>(write_pos_));
      if (!file_)
        raise("failed to write to file");
      file_.flush();
      write_pos_ = 0;
    }
  }

  [[nodiscard]] bool eof() const noexcept {
    return read_pos_ == read_end_ && file_.eof();
  }

  void seek_write_begin() {
    raise_if(!is_write_mode(), "seek_write_begin called on non-writable file");
    flush();
    file_.clear();
    file_.seekp(0, std::ios::beg);
    raise_if(!file_, "failed to seek to the beginning of file");
  }

private:
  bool refill() {
    file_.read(rcast<char*>(buffer_.data()), scast<std::streamsize>(buffer_size));
    read_end_ = scast<std::size_t>(file_.gcount());
    read_pos_ = 0;
    return read_end_ > 0;
  }

  [[nodiscard]] bool is_write_mode() const noexcept {
    return (mode_ & (std::ios::out | std::ios::app)) != 0;
  }

  std::fstream file_;
  std::ios::openmode mode_;
  std::array<std::uint8_t, buffer_size> buffer_{};
  std::size_t write_pos_ = 0;
  std::size_t read_pos_ = 0;
  std::size_t read_end_ = 0;
};
