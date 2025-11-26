#!/bin/bash

# Скрипт для запуска задачи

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

echo "Запуск задачи о каннибалах:"
echo "  Вместимость горшка: $M"
echo "  Количество дикарей: $N"
echo "  Количество наблюдателей: $OBSERVERS"
echo ""

make clean-all > /dev/null 2>&1

echo "Компиляция..."
make clean > /dev/null 2>&1
make || exit 1
echo "Компиляция завершена."
echo ""

echo "Запуск повара..."
./cook $M $N &
COOK_PID=$!
sleep 1

echo "Запуск наблюдателей..."
for ((i=0; i<$OBSERVERS; i++)); do
    ./observer $i &
    sleep 0.5
done

echo "Запуск дикарей..."
for ((i=0; i<$N; i++)); do
    ./savage $i &
    sleep 0.2
done

echo ""
echo "Все процессы запущены!"
echo "Нажмите Ctrl+C для завершения..."
echo ""

trap "echo ''; echo 'Завершение всех процессов...'; kill $COOK_PID 2>/dev/null; pkill -f './savage' 2>/dev/null; pkill -f './observer' 2>/dev/null; sleep 1; make clean-all > /dev/null 2>&1; exit 0" INT TERM

wait

