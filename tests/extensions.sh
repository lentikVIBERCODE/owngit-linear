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

"$app" verify | grep 'Проверено снимков: 2'
printf 'local' > added
"$app" restore 1 note
test "$(cat added)" = local
cmp note .owngit/1/data/note
reject restore 2 note
reject restore 1 ../note
reject restore 1 .owngit
reject restore 1 missing
ln -s note link
reject restore 1 link
rm note
"$app" restore 2 note
cmp note .owngit/2/data/note
"$app" restore 1 old
test -f old
"$app" commit third
"$app" show 3 | grep 'родитель 2'
"$app" verify | grep 'Проверено снимков: 3'

# Имитируем старый снимок без контрольных сумм.
rm .owngit/checksums/1
reject verify
reject restore 1 note
"$app" verify --init | grep 'Создано отчётов: 1'
"$app" verify
printf '1' >> .owngit/1/data/note
reject verify
reject verify --init
reject restore 1 note
reject checkout 1
cmp note .owngit/3/data/note
printf 'one\ntwo\n' > .owngit/1/data/note
"$app" verify
mv .owngit/2 .owngit/backup
reject verify
reject commit gap
mv .owngit/backup .owngit/2
printf '1' >> .owngit/2/info
reject verify

# Отдельная история для проверки больших файлов и меню восстановления.
mkdir more
cd more
"$app" init
seq 1 2500 > "long name"
"$app" commit before
seq 2 2501 > "long name"
"$app" commit after
"$app" diff 1 2 | grep 'полная замена'
printf '1\n7\n1\nlong name\n0\n0\n' | "$app" | grep 'Восстановлен файл'
cmp "long name" ".owngit/1/data/long name"
printf '2\n8\n2000-01-01\n1\n0\n0\n' | "$app" | grep 'after'
"$app" commit restored
"$app" verify | grep 'Проверено снимков: 3'

# Архив переносится в папку без репозитория.
mkdir source
cd source
"$app" init
touch empty
printf 'текст без перевода строки' > "имя файла"
head -c 65536 /dev/zero > zeros
printf '\000\377\200\001' > binary
"$app" commit sample
"$app" compress 1 ../test.ogh
test "$(stat -c %s ../test.ogh)" -lt 65536
reject compress 1 ../test.ogh
reject compress 1 .owngit/1/data/bad
reject compress 2 ../bad.ogh
mkdir ../outside
cd ../outside
"$app" decompress ../test.ogh extracted
diff -r ../source/.owngit/1/data extracted
reject decompress ../test.ogh extracted
head -c -1 ../test.ogh > broken
reject decompress broken incomplete
test ! -e incomplete
cp ../test.ogh damaged
printf x >> damaged
reject decompress damaged incomplete
cd ../source
rm empty "имя файла" zeros binary
"$app" commit empty
printf '1\n8\n2\n../empty.ogh\n9\n../empty.ogh\n../empty-dir\n0\n0\n' | "$app" >/dev/null
diff -r .owngit/2/data ../empty-dir
"$app" verify | grep 'Проверено снимков: 2'
