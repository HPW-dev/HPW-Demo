// start of file (<-- for test)
// Как компилить: g++ -std=c++26 main.cpp -o prog.exe -lstdc++exp
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <filesystem>

namespace fs = std::filesystem;
using Str = std::string;
using Strv = std::string_view;

// тест оператора [x, y]
struct Optest {
  [[nodiscard]] Str operator[](Strv a, Strv b) const {
    Str res;
    res.reserve(a.size() + 1 + b.size());
    res += a;
    res += ' ';
    res += b;
    return res;
  }
};

// тест expected
[[nodiscard]] std::expected<Str, Str> expected_test(int x) {
  if (x > 0)
    return "A";

  return std::unexpected<Str>("B");
}

int main([[maybe_unused]] int argc, char* argv[]) {
  // модный принт
  std::println("> println test");

  // новый форматер
  Str formated = std::format("format {}", "test");
  std::println("> {}", formated);

  // встраивание данных + string_view
  constexpr auto main_cpp = std::to_array<uint8_t>({
    #embed "main.cpp"
  });
  Strv preview(
    reinterpret_cast<const char*>(main_cpp.data()), 
    std::min<size_t>(17, main_cpp.size())
  );
  std::println("> {} chars from main.cpp: {}", preview.size(), preview);

  // склейка через ranges
  constexpr std::array<Strv, 4> words = {
    "concated", "strings", "by", "ranges"};
  auto joined = words 
    | std::views::join_with(' ') 
    | std::ranges::to<Str>();
  std::println("> {}", joined);

  // [x, y]
  Optest optest;
  std::println("> {}", optest["concated", "by [x, y] op"]);

  // expected
  auto res = expected_test(1);
  std::println("> expected test  1: {}", res ? *res : res.error());
  res = expected_test(-1);
  std::println("> expected test -1: {}", res ? *res : res.error());

  // показ всех файлов в папке проги
  fs::path exe_dir = fs::weakly_canonical(fs::path(argv[0])).parent_path();
  std::print("> files in {}: ", exe_dir.string());
  for (const auto& entry : fs::directory_iterator(exe_dir)) {
    if (entry.is_regular_file())
      std::print("'{}', ", entry.path().filename().string());
  }
  std::println();

  // зелёный текст
  std::println("\033[32m> {}\033[0m", "all tests passed!");
}
