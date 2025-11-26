#!/bin/bash

# Скрипт для запуска процессов в отдельных терминалах

if [ $# -lt 2 ]; then
    echo "Использование: $0 <M> <N> [observers_count]"
    echo "  M - вместимость горшка"
    echo "  N - количество дикарей"
    echo "  observers_count - количество наблюдателей (по умолчанию 1)"
    exit 1
fi

M=$1
N=$2
OBSERVERS=${3:-1}

if command -v xterm &> /dev/null; then
    TERMINAL="xterm -e"
elif command -v gnome-terminal &> /dev/null; then
    TERMINAL="gnome-terminal --"
else
    echo "Ошибка: не найден xterm или gnome-terminal"
    echo "Запустите процессы вручную:"
    echo "  ./cook $M $N"
    echo "  ./observer 0"
    echo "  ./observer 1"
    echo "  ./savage 0"
    echo "  ./savage 1"
    echo "  ..."
    exit 1
fi

make clean-all > /dev/null 2>&1

echo "Компиляция..."
make clean > /dev/null 2>&1
make || exit 1

echo "Запуск повара в отдельном терминале..."
$TERMINAL "./cook $M $N" &
sleep 2

echo "Запуск наблюдателей в отдельных терминалах..."
for ((i=0; i<$OBSERVERS; i++)); do
    $TERMINAL "./observer $i" &
    sleep 0.5
done

echo "Запуск дикарей в отдельных терминалах..."
for ((i=0; i<$N; i++)); do
    $TERMINAL "./savage $i" &
    sleep 0.3
done

echo ""
echo "Все процессы запущены в отдельных терминалах!"
echo "Для завершения нажмите Ctrl+C в любом терминале или закройте терминалы."

