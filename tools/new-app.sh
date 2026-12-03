#!/usr/bin/env bash
# Makes a new app from the template: app.json, app.c and assets/strings.txt.
#   tools/new-app.sh ID [DIR] [NAME]
# ID is a reverse domain name ("org.example.hello", not "os."); DIR defaults
# to the last part of the ID, NAME to it with a capital letter. Then:
#   tools/run-app.sh DIR       in the simulator
#   tools/pack-app.sh DIR      as a package for the store
set -euo pipefail

SDK=$(cd "$(dirname "$0")/.." && pwd)
id=${1:?usage: new-app.sh ID [DIR] [NAME]}
if ! printf '%s' "$id" | grep -Eq '^[a-z][a-z0-9_-]*(\.[a-z0-9_-]+)+$' || [ "${id#os.}" != "$id" ]; then
    echo "new-app.sh: \"$id\" is no app id (reverse domain name, lower case, not os.*)" >&2
    exit 1
fi
last=${id##*.}
dir=${2:-$last}
name=${3:-$(printf '%s' "${last:0:1}" | tr '[:lower:]' '[:upper:]')${last:1}}
if [ -e "$dir" ]; then
    echo "new-app.sh: $dir exists" >&2
    exit 1
fi
case "$name" in *[\"\\@]*) echo "new-app.sh: the name may not contain \" \\ or @" >&2; exit 1;; esac
mkdir -p "$dir/assets"
for f in app.json app.c assets/strings.txt; do
    sed -e "s|@ID@|$id|g" -e "s|@NAME@|$name|g" "$SDK/template/$f" > "$dir/$f"
done
cp "$SDK/template/gitignore" "$dir/.gitignore"
echo "$dir: app $id (\"$name\") made; try it with: $SDK/tools/run-app.sh $dir"
