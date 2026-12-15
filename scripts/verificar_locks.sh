#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")/.."
root=$(pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
while read -r name commit hash; do
  case "$name" in vMAR|vMAR.Hybrid) ;; *) exit 1 ;; esac
  bundle="dependencies/locks/$name.bundle"
  actual=$(shasum -a 256 "$bundle" | cut -d' ' -f1)
  [ "$actual" = "$hash" ] || { echo "Hash incorrecto: $bundle" >&2; exit 1; }
  git clone -q --no-checkout "$root/$bundle" "$tmp/$name"
  [ "$(git -C "$tmp/$name" rev-parse HEAD)" = "$commit" ] || exit 1
  git -C "$tmp/$name" ls-tree -r --name-only "$commit" > "$tmp/files"
  while IFS= read -r path; do
    git -C "$tmp/$name" show "$commit:$path" > "$tmp/content"
    cmp "$tmp/content" "dependencies/$name/$path"
  done < "$tmp/files"
  echo "$name snapshot=$commit PASS"
done < dependencies/locks/snapshots.lock
