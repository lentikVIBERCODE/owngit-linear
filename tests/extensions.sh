set -eu
app="$PWD/build/owngit"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
cd "$dir"
reject() {
    if "$app" "$@" >/dev/null 2>&1; then
        echo "Ожидалась ошибка: $*" >&2
        exit 1
    fi
}
"$app" init
"$app" stats | grep 'Коммитов: 0'
printf 'one\ntwo\n' > note
touch old
printf 'a\0' > data
"$app" commit first
rm old
touch added
printf 'one\nthree\n' > note
printf 'b\0' > data
"$app" status | grep '^A added'
"$app" status | grep '^D old'
"$app" status | grep '^M note'
"$app" commit second
"$app" diff 1 2 | grep '^- two'
"$app" diff 1 2 | grep '^+ three'
"$app" diff 1 2 | grep 'Бинарный'
"$app" diff 2 2 | grep 'Различий нет'
"$app" show 2 | grep 'родитель 1'
"$app" stats | grep 'Объём снимков: 22 байт'
test "$("$app" log --limit 1 --since 2000-01-01 | wc -l)" = 1
test -z "$("$app" log --since 2099-01-01)"
reject log --since 2025-02-29
reject log --limit 0
reject log --limit 1 --limit 2
reject show 3
reject diff 1 x
printf '2\n7\n1\n2\n0\n0\n' | "$app" | grep '^+ three'
