#!/bin/sh

# Проверка количества аргументов
if [ "$#" -ne 1 ]; then
    echo "Нужен один аргумент, олух!!!"
    exit 1
fi

# Получение абсолютного пути
case "$1" in
    /*) src="$1" ;;
    *) src="$PWD/$1" ;;
esac

# Проверка существования файла
if [ ! -f "$src" ]; then
    echo "Не надо врать, такого файла нету!!!"
    exit 2
fi

# Сохранение директории исходного файла
src_dir=$(dirname "$src")

# Поиск комментария и извлечение имени файла
output=$(sed -n \
    -e 's@^[[:space:]]*//[[:space:]]*Output:[[:space:]]*@@p' \
    -e 's@^[[:space:]]*%[[:space:]]*Output:[[:space:]]*@@p' \
    "$src" | sed 's/[[:space:]]*$//')

# Проверка имени выходного файла
case "$output" in
    ""|.|..|*/*|*'
'*)
        echo "Некорректный комментарий Output!!!"
        exit 3
        ;;
esac

if [ "$output" = "$(basename "$src")" ]; then
    echo "Нельзя перезаписывать исходный файл!!!"
    exit 3
fi

# Создание временной директории
tmp_dir=$(mktemp -d /tmp/build.XXXXXXXX)

if [ "$?" -ne 0 ]; then
    echo "Не удалось создать временную директорию!!!"
    exit 4
fi

# Автоматическое удаление временной директории
trap 'rm -rf "$tmp_dir"' EXIT

# Обработка сигналов
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 131' QUIT
trap 'exit 143' TERM

# Переход во временную директорию
cd "$tmp_dir" || exit 4

TMPDIR="$tmp_dir"
export TMPDIR

result="result"

# Выбор компилятора
case "$src" in
    *.c)
        gcc "$src" -o "$result"
        ;;

    *.cpp|*.cc|*.cxx)
        g++ "$src" -o "$result"
        ;;

    *.tex)
        result="result.pdf"
        TEXINPUTS="$src_dir:${TEXINPUTS-}:" \
            pdflatex -interaction=nonstopmode \
            -halt-on-error -jobname=result "$src"
        ;;

    *)
        echo "Неизвестный формат файла!!!"
        exit 5
        ;;
esac

# Проверка успешности компиляции
if [ "$?" -ne 0 ] || [ ! -f "$result" ]; then
    echo "Ошибка компиляции!!!"
    exit 6
fi

# Перемещение готового файла
if [ -d "$src_dir/$output" ] ||
   ! mv -f "$result" "$src_dir/$output"; then
    echo "Не удалось переместить файл!!!"
    exit 7
fi

echo "Компиляция прошла успешно!!!"
echo "Создан файл: $src_dir/$output"

exit 0
