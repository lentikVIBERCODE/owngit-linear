set -eu
app="$PWD/build/owngit"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
cd "$dir"
printf '1\n1\n0\n0\n' | "$app" >/dev/null
printf 'a\0b' > data
"$app" commit first
"$app" --level info --file-log status | grep Чисто
grep status .owngit/events.log
"$app" search first | grep first
for fmt in txt bin; do
    "$app" export "$fmt" ".owngit/$fmt"
    "$app" --load "$fmt" ".owngit/$fmt" | grep first
done
if "$app" checkout invalid >/dev/null; then exit 1; fi
