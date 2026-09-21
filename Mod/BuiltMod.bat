@echo off
title Сборка и деплой мода
color 0A

:: 1. Конфигурация среды (Выносим все пути в константы для быстрого редактирования)
set "GAME_DIR=D:\Games\Crysis\Game"
set "PAK_NAME=ZPatch99.pak"
set "DEST_FILE=%GAME_DIR%\%PAK_NAME%"
set "ZIP_PATH=C:\Program Files\7-Zip\7z.exe"

:: 2. Проверка контура (Защита от дурака)
if not exist "%GAME_DIR%" (
    color 0C
    echo КРИТИЧЕСКАЯ ОШИБКА: Директория игры %GAME_DIR% не найдена.
    echo Сборка остановлена. Проверьте путь.
    pause
    exit /b 1
)

if not exist "%ZIP_PATH%" (
    color 0C
    echo КРИТИЧЕСКАЯ ОШИБКА: 7-Zip не найден по пути %ZIP_PATH%.
    pause
    exit /b 1
)

:: 3. Очистка целевой зоны
:: Удаляем старый архив прямо в папке игры, чтобы избежать конфликтов наслаивания
if exist "%DEST_FILE%" (
    echo Удаление предыдущего билда из директории игры...
    del "%DEST_FILE%"
)

echo Запуск компиляции...

:: 4. Прямая упаковка в Game
:: Собираем содержимое "Scripts" и "Config" сразу в D:\Games\Crysis\Game\ZPatch99.pak
"%ZIP_PATH%" a -tzip -mx0 "%DEST_FILE%" "Scripts" "Config" "Levels" "Libs" "Sounds"

:: 5. Валидация деплоя
if exist "%DEST_FILE%" (
    echo ==========================================
    echo УСПЕХ: Билд собран и установлен по пути:
    echo %DEST_FILE%
    echo ==========================================
) else (
    color 0C
    echo ОШИБКА ДЕПЛОЯ: Файл не был создан.
)

pause