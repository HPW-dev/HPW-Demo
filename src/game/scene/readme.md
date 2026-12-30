# Игровые сцены
Это отдельные экраны с геймплеем, настройками и тестами. Рулятся они через Sceme_mgr.

## Как сделать цену-тест
* добавить название сцены в список кнопок меню resources/scripts/ui/menu/tests.json
* в src/game/scene/tests/scene-tests.cpp заинклудить хедер сцены и привязать её создание к названию в Actions
* в добавить название кнопки для сцены "resources/locales/RUS (Mramor).json"
* Создать в src/game/scene/tests/ файлы класса сцены (cpp/hpp)
