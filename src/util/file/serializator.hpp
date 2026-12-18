#pragma once
#include <type_traits>
#include "buffered-file-io.hpp"
#include "util/unicode.hpp"


class Serializator;

// Концепт для типов, у которых есть свой метод serialize(Serializator&)
template <typename T>
concept serializable = requires(T a, Serializator& ar) {
  a.serialize(ar);
};

// концепт для простых типов
template <typename T>
concept pod_compatible = std::is_trivially_copyable_v<T> && !std::is_pointer_v<T>;

// читает и пишет бинарные файлы через оператор &
class Serializator {
public:
  /** @param write если true, то & будет писать в файл
   * @param truncate если false, то при записи в начало файла не стирать предыдущие данные */
  explicit Serializator(cr<Str> path, bool write, bool truncate=true)
  : _write_mode {write}
  , _io { std::make_unique<Buffered_file>(path,
    write 
      ? (truncate
        ? (std::ios::out | std::ios::trunc)
        : (std::ios::out | std::ios::in))
      : std::ios::in)}
  {}

  // универсальный оператор чтения/записи
  template <pod_compatible T>
  Serializator& operator & (T& pod) {
    if (_write_mode)
      _io->write(rcast<cp<char>>(&pod), sizeof(T));
    else
      safe_read(rcast<char*>(&pod), sizeof(T));
    return *this;
  }

  // для строк: [размер + буквы]
  Serializator& operator & (Str& str) {
    /* при записи - размер строки просто запишется.
    При чтении - размер прочитается и выделится место под символы: */
    u32_t sz = scast<u32_t>(str.size());
    *this & sz;
    check_sz(sz);

    if (sz > 0) {
      if (_write_mode) {
        _io->write(str.data(), sz);
      } else {
        str.resize(sz);
        safe_read(str.data(), sz);
      }
    } else if (!_write_mode) {
      str.clear();
    }
    return *this;
  }

  // для utf32 строк: [размер + буквы]
  Serializator& operator & (utf32& str) {
    /* при записи - размер строки просто запишется.
    При чтении - размер прочитается и выделится место под символы: */
    u32_t sz = scast<u32_t>(str.size());
    *this & sz;
    check_sz(sz);

    if (sz > 0) {
      if (_write_mode) {
        _io->write(rcast<cp<char>>(str.data()), sz * sizeof(utf32::value_type));
      } else {
        str.resize(sz);
        safe_read(rcast<char*>(str.data()), sz * sizeof(utf32::value_type));
      }
    } else if (!_write_mode) {
      str.clear();
    }
    return *this;
  }

  /* вектор обрабатывается так же, как Str.
  pod_compatible запрещает векторы сложных типов */
  template <pod_compatible T>
  Serializator& operator & (std::vector<T>& arr) {
    u32_t sz = scast<u32_t>(arr.size());
    *this & sz;
    check_sz(sz);

    if ( !_write_mode )
      arr.resize(sz);

    if (sz > 0) {
      const size_t bytes = sz * sizeof(T);
      if (_write_mode)
        _io->write(rcast<cp<char>>(arr.data()), bytes);
      else
        safe_read(rcast<char*>(arr.data()), bytes);
    }
    return *this;
  }

  // эта версия может пригодиться для векторов строк
  template <typename T>
  requires (!pod_compatible<T>)
  Serializator& operator&(std::vector<T>& arr) {
    u32_t sz = scast<u32_t>(arr.size());
    *this & sz;
    check_sz(sz);

    if (!_write_mode)
      arr.resize(sz);

    for (auto& el : arr)
      *this & el;
    return *this;
  }

  // вызвать метод сериализации, если он есть
  template <serializable T>
  Serializator& operator & (T& obj) {
    obj.serialize(*this);
    return *this;
  }

  // для записи/проверки сигнатуры
  void magic(std::string_view signature) {
    for (char signature_ch : signature) {
      char ch = signature_ch;
      *this & ch;
      if (!_write_mode && ch != signature_ch)
        raise("Invalid signature");
    }
  }

  void seek_write_begin() {
    raise_if (!_write_mode, "seek_write_begin called in read mode");
    _io->seek_write_begin();
  }

  bool is_writing() const noexcept { return _write_mode; }
  [[nodiscard]] bool eof() const noexcept { return _io->eof(); }

private:
  bool _write_mode;
  std::unique_ptr<Buffered_file> _io;

  // мне не нужны строки в 400 Мб...
  static void check_sz(size_t sz) {
    if (sz >= 200 * 1024 * 1024)
      raise("bad size (> 200 Mb!)");
  }

  void safe_read(char* data, std::size_t size) {
    const auto expected = scast<std::streamsize>(size);
    const std::streamsize actual = _io->read(data, expected);
    if (actual != expected)
      raise("unexpected end of file");
  }
};
