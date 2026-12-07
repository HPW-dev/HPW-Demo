@echo off
:: качаем gcovr: pip install gcovr
:: запускать из root
:: собирай с --coverage

if not exist ".tmp" mkdir ".tmp"
del /Q ".tmp\*" 2> NUL

gcovr -r . --html --html-details -o ".tmp\gcovr.html"

if exist ".tmp\gcovr.html" start "" ".tmp\gcovr.html"
