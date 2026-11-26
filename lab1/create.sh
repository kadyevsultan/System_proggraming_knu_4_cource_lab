#!/bin/sh
# Лабораторная 1. Создание той же структуры командами оболочки.
# Запуск: chmod u+x create.sh && ./create.sh
set -e  # остановиться на первой же ошибке

# Шпаргалка:
#   каталог            mkdir -p путь
#   файл со строкой    echo текст > файл
#   пустой файл        touch файл
#   N случайных байт   head -c N /dev/urandom > файл
#   N нулевых байт     truncate -s N файл   (или head -c N /dev/zero > файл)
#   симв. ссылка       ln -s цель ссылка   (цель относительно каталога ссылки!)
#   жёсткая ссылка     ln существующий новый

mkdir a
cd a
mkdir b c e
ln -s c d
cd b
echo catts > cat.txt
cd ../c
touch dog.txt
cd ../e
ln ../b/cat.txt f.txt
cd ..
head -c 500 /dev/urandom > g.bin
truncate -s 35 h.bin
cd ..

ls -lR a
