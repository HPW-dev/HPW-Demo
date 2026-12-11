:: --by-code показывает сколько кода в файлах

:: запускать из root
cloc --exclude-list-file=script\misc\.clocignore ^
--exclude-lang="JSON,DOS Batch,Windows Resource File,Bourne Shell" ^
--windows .
