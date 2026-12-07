#!/usr/bin/env bash
# Opens every URL of a list (one per line, '#' comments allowed) as a new tab in the running Zen
# browser, so the responses land in Zen's HTTP cache.
# Usage: open_in_zen.sh <urls-file> [delay seconds, default 0.1]
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
  echo "usage: $0 <urls-file> [delay-seconds]" >&2
  exit 1
fi

urls_file=$1
delay=${2:-0.1}

if flatpak info app.zen_browser.zen > /dev/null 2>&1; then
  zen=(flatpak run app.zen_browser.zen)
elif command -v zen-browser > /dev/null; then
  zen=(zen-browser)
elif command -v zen > /dev/null; then
  zen=(zen)
else
  echo "Zen browser not found (flatpak app.zen_browser.zen, zen-browser or zen)" >&2
  exit 1
fi

count=0
while IFS= read -r url || [[ -n $url ]]; do
  [[ -z $url || $url == \#* ]] && continue
  "${zen[@]}" --new-tab "$url" > /dev/null 2>&1
  count=$((count + 1))
  sleep "$delay"
done < "$urls_file"
echo "opened $count tabs"
