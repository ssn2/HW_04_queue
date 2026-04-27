#!/usr/bin/env bash
# Простой сценарий: insmod, alloc/stats/free через sysfs, rmmod.
# Требуются root и собранный build/kernel_alloc.ko.

set -euo pipefail

MOD="kernel_alloc"
KO="${KO:-$(dirname "$0")/../build/${MOD}.ko}"
SYS="/sys/module/${MOD}/parameters"

if [[ ! -f "$KO" ]]; then
	echo "Сначала соберите модуль: make kbuild (ожидается $KO)" >&2
	exit 1
fi

if [[ $(id -u) -ne 0 ]]; then
	echo "Запустите от root: sudo $0" >&2
	exit 1
fi

cleanup() {
	rmmod "$MOD" 2>/dev/null || true
}
trap cleanup EXIT

insmod "$KO"
echo "stats (начало): $(cat "$SYS/stats")"

echo 8192 >"$SYS/alloc"
echo 16384 >"$SYS/alloc"
echo "stats (после двух alloc): $(cat "$SYS/stats")"
echo "bitmap_info (фрагмент): $(head -c 120 "$SYS/bitmap_info")..."

# Берём последний выделенный адрес из dmesg (хрупко, но для smoke-теста)
ADDR=$(dmesg | grep "${MOD}:" | grep "allocated" | tail -1 | sed -n 's/.* at \(0x[0-9a-fA-F]*\).*/\1/p')
if [[ -z "$ADDR" ]]; then
	echo "Не удалось распарсить адрес из dmesg" >&2
	exit 1
fi

echo "free $ADDR"
echo "$ADDR" >"$SYS/free"
echo "stats (после free): $(cat "$SYS/stats")"

echo "alloc слишком много (ожидаем ошибку записи):"
set +e
echo $((11 * 1024 * 1024)) >"$SYS/alloc"
EC=$?
set -e
if [[ $EC -eq 0 ]]; then
	echo "Ожидалась ошибка при alloc > пула" >&2
	exit 1
fi

echo "echo 0 в alloc (неверный размер):"
set +e
echo 0 >"$SYS/alloc"
EC=$?
set -e
if [[ $EC -eq 0 ]]; then
	echo "Ожидалась ошибка для 0 байт" >&2
	exit 1
fi

echo "OK: smoke-тест прошёл"
