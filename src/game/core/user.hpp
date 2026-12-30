#pragma once
#include "util/num-types.hpp"
#include "util/unicode.hpp"

namespace hpw {

// лимит на размер никнейма игрока
inline constexpr std::uint32_t MAX_NICKNAME_SZ = 1024 * 1024 * 300;
inline utf32 nickname {};       // текущее имя игрока
inline utf32 oldnick {};        // при просмотре реплея, здесь будет оригинальный ник для бэкапа
inline bool text_input_mode {}; // когда true, записывать текст с клавы в text_input
inline utf32 text_input {};     // строка введённая через клавиатуру
inline int text_input_pos {};   // какой сейчас символ текста редачится
inline utf32 user_warnings {};  // все строки отсюда будут показаны в специальном окне предупреждения
inline Str default_tile {};     // название окна игры. Если не задано, то будет случайным

}

// слишком длинные ники не выводить, в конце писать ...
[[nodiscard]] utf32 strip_nickname(cr<utf32> in, size_t chars);
