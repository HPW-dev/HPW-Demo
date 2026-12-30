#include "pch.hpp"
#include "scene-nickname.hpp"

#include "engine/graphic/font/font-util.hpp"
#include "engine/graphic/image/image.hpp"
#include "game/scene/scene-mgr.hpp"
#include "game/util/vec-helper.hpp"
#include "game/util/locale.hpp"
#include "game/util/sync.hpp"
#include "game/input/keys.hpp"
#include "game/core/common.hpp"
#include "game/core/fonts.hpp"
#include "game/core/user.hpp"


struct Scene_nickname::Impl {
  cautox TEXT_DELETE_TIMEOUT = 120u;
  uint m_text_delete_timer {};

  inline Impl() {
    hpw::text_input = hpw::nickname;
    hpw::text_input_pos = hpw::text_input.size();
    hpw::text_input_mode = true;
  }

  inline ~Impl() {
    hpw::text_input_mode = false;
  }

  inline void update(const Delta_time dt) {
    if (is_pressed_once(hpw::keycode::escape))
      exit();

    // стирание текста
    if (is_pressed_once(hpw::keycode::text_delete)) {
      if (!hpw::text_input.empty()) {
        hpw::text_input_pos = std::clamp<int>(hpw::text_input_pos - 1,
          0, hpw::text_input.size());
        hpw::text_input.erase(hpw::text_input_pos, 1);
      }
    }

    // если зажали кнопку удаления текста
    if (is_pressed(hpw::keycode::text_delete)) {
      ++m_text_delete_timer;
      if (m_text_delete_timer >= TEXT_DELETE_TIMEOUT) {
        if (!hpw::text_input.empty() && ((m_text_delete_timer % 6u) == 0u)) {
          hpw::text_input_pos = std::clamp<int>(hpw::text_input_pos - 1,
            0, hpw::text_input.size());
          hpw::text_input.erase(hpw::text_input_pos, 1);
        }
      }
    } else {
      m_text_delete_timer = 0;
    }

    // перемещение текстового курсора ввода влево
    if (is_pressed_once(hpw::keycode::left)) {
      hpw::text_input_pos = std::clamp<int>(hpw::text_input_pos - 1,
        0, hpw::text_input.size());
    }

    // перемещение текстового курсора ввода вправо
    if (is_pressed_once(hpw::keycode::right)) {
      hpw::text_input_pos = std::clamp<int>(hpw::text_input_pos + 1,
        0, hpw::text_input.size());
    }

    // подтвердить и выйти
    if (is_pressed_once(hpw::keycode::enable)) {
      hpw::nickname = hpw::text_input;
      corrupt(hpw::nickname);
      exit();
    }
  }

  inline void draw(Image& dst) const {
    assert(graphic::font);
    dst.fill({});

    utf32 txt = get_locale_str("nickname.enter_name") + U": ";
    txt += hpw::text_input;
    if ((graphic::frame_count % 40) > 20)
      txt += U"<";
    txt += U"\n";
    txt += get_locale_str("nickname.press_key") + U" <";
    txt += get_key_name(hpw::keycode::enable) + U"> ";
    txt += get_locale_str("nickname.for_exit");
    txt += U"\n" + get_locale_str("nickname.copy_paste");
    auto txt_rect = get_screen_rect();
    txt_rect.size.x -= 25;
    text_bordered(dst, txt, graphic::font.get(), txt_rect, Vec(25, dst.Y/3 - 6));
  }

  inline static void exit() {
    hpw::text_input_mode = false;
    scene_mgr::back();
  }

  static inline utf32 to_lower_u32(utf32 str) {
    for (auto& ch : str) {
      if (ch >= U'A' && ch <= U'Z') {
        ch += (U'a' - U'A');
      } elif (ch >= U'А' && ch <= U'Я') {
        ch += (U'а' - U'А');
      } elif (ch == U'Ё') {
        ch = U'ё';
      }
    }
    return str;
  }

  // автозаменаа определённых ников
  inline void corrupt(utf32& nick) {
    sconst Vector<Vector<utf32>> table {
      {
        U"A76", U"A77", U"A78", U"A79", U"A80", U"A81", U"A82", U"A83", U"A84",
        U"A85", U"RaRa I", U"SMN76", U"SMN77", U"SMN78", U"SMN79", U"SMN80",
        U"SMN81", U"SMN82", U"SMN83", U"SMN84", U"SMN85", U"Мрамор", U"Marble",
        U"Atari", U"Вяленый", U"аутист", U"шизофреник", U"даун конченный",
        U"Zver",
      },
      {
        U"Finomi", U"Minomi", U"Finomo", U"Minomo", U"Evil RaRa", U"RaRa II",
        U"Финоми", U"Миномо", U"рыбка Фуми", U"Котён в кедах"
      },
      {
        U"Alles", U"Ales", U"Аллес", U"Allezur", U"Алес", U"Сокоёф", U"Sokolov", 
        U"ARES", U"Аес", U"Аех"
      },
      {U"Ammoday", U"Amoday", U"AMD", U"наглая чмоня"},
      {U"Rory", U"Loli", U"Loli in early 20's", U"Rory in early 20's"},
      {
        U"Pussy", U"Константин", U"Костян", U"Kostyan", U"Pussy jade", U"Semen",
        U"Динозавр", U"Трицератопс", U"Тапир", U"Tapir"
      },
      {
        U"KAORU", U"KAWORU", U"Коля", U"Колян", U"Белый", U"Beliy", U"Каору",
        U"Нагиса Каору"
      },
      {U"Anitavia", U"Anitva", U"Ёж", U"Ёжик"},
      {U"Utrix", U"uuu3x", U"u3x", U"Утрикс"},
      {
        U"404", U"Daniil404", U"Danil404", U"Daniil", U"Даниил", U"Денчик",
        U"Тыкворог", U"Чоч"
      },
      {U"Dansai", U"Дансай", U"Dansai the maid", U"Румяна", U"Брябус"},
      {U"Kalimba", U"Калимба", U"Карамба", U"Ложка спермы в бочке спермы", U"Гриб"},
      {
        U"Moetannn", U"NEKOPHILIAC", U"Satellite Fontessa", U"KK", U"Mommy",
        U"97997", U"97997ALMONDS"
      },
      {U"UNK", U"Unknown", U"Un'owen"},
      {U"KIRIME", U"K.I.R.I.M.E", U"KAGE", U"NSK09", U"Nagi Kirima"},
      {U"Xa8i8i", U"Habibi", U"Habib", U"Яцык", U"Yacik", U"}{agigi"},
      {U"NRL", U"Nereal", U"Neireal", U"Nerealka"},
      {U"Gaddar", U"Gaddafy", U"..", U"o.o"},
      {U"Мармых", U"Marmyh", U"Marmykh", U"Мармок", U"Marmok", U"ЛЮЧЕНИЯ ДЖОДЖО"},
      {U"OMKOL", U"Омкол", U"Омколыч", U"OMK"},
      {U"SIMON", U"S.I.M.O.N", U"Симон", U"Саймон", U"SIM", U"$i|\\/|0n", U"Баклажан"},
    };

    cauto low_nick = to_lower_u32(nick);

    // если нашли в таблице похожее имя, то ставим любое из них
    for (crauto group : table) {
      for (crauto candidate : group) {
        if (to_lower_u32(candidate) == low_nick) {
          // Выбираем случайный индекс из этой группы (подставьте свою функцию рандома)
          const size_t idx = rndu(group.size() - 1);
          nick = group[idx];
          return;
        }
      }
    }
  } // corrupt
}; // impl

Scene_nickname::Scene_nickname(): impl {new_unique<Impl>()} {}
Scene_nickname::~Scene_nickname() {}
void Scene_nickname::update(const Delta_time dt) { impl->update(dt); }
void Scene_nickname::draw(Image& dst) const { impl->draw(dst); }
