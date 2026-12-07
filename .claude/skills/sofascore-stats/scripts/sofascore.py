"""Sofascore helpers: build API URL lists and read API responses out of Zen browser's HTTP cache.

Sofascore's API refuses curl, headless Chromium and fetch agents (Cloudflare), but answers a real
browser. So URLs are opened in Zen (see open_in_zen.sh) and the JSON is read back from its cache.

Run with `python3 -I sofascore.py <command> ...`:

  round-urls  <tournament id> <season id> <rounds>       print the round-events URL of rounds 1..N
  stats-urls  <rounds dir>                               print the statistics URL of every finished
                                                         match in <rounds dir>/<n>.json (group-stage
                                                         events, "..., Group X", are left out)
  cache-get   <url>                                      print the cached JSON response of one URL
  cache-rounds <tournament id> <season id> <out dir>     save every cached round of a season as
                                                         <out dir>/<round>.json
  cache-stats <urls file> <out dir>                      save the cached statistics of every URL in
                                                         <urls file> as <out dir>/<event id>.json
                                                         and list the ids missing or invalid

Every cache-* command accepts --cache <cache2/entries dir>; by default the most recently used
Zen profile is picked.
"""
import argparse
import gzip
import json
import pathlib
import re
import struct
import subprocess
import sys
import zlib
from email.utils import parsedate_to_datetime

API = 'https://www.sofascore.com/api/v1'
ZEN_CACHE_ROOTS = (
    pathlib.Path.home() / '.var/app/app.zen_browser.zen/cache/zen',  # Flatpak
    pathlib.Path.home() / '.cache/zen',  # native package
)


# ---- Zen / Firefox cache2 -------------------------------------------------------------------------


def default_cache_dir() -> pathlib.Path:
    candidates = [p for root in ZEN_CACHE_ROOTS if root.is_dir()
                  for p in root.glob('*/cache2/entries') if p.is_dir()]
    if not candidates:
        sys.exit('no Zen cache found; pass --cache <profile>/cache2/entries')
    return max(candidates, key=lambda p: p.stat().st_mtime)


def decode_body(body: bytes, encoding: str) -> bytes:
    if encoding in ('', 'identity'):
        return body
    if encoding == 'gzip':
        return gzip.decompress(body)
    if encoding == 'deflate':
        return zlib.decompress(body)
    if encoding in ('br', 'zstd'):
        tool = 'brotli' if encoding == 'br' else 'zstd'
        return subprocess.run([tool, '-dc'], input=body, capture_output=True, check=True).stdout
    raise ValueError(f'unknown content-encoding {encoding}')


def read_entry(data: bytes, key_re: re.Pattern):
    """Parses one cache2 entry: body, then metadata whose offset is the file's last 4 bytes.

    Returns (key match, response date, status line, payload) or None if the key doesn't match.
    """
    body_len = struct.unpack('>I', data[-4:])[0]
    meta = data[body_len:]
    key = key_re.search(meta)
    if not key:
        return None
    head = re.search(rb'response-head\x00(.*?)\x00', meta, re.S)
    headers = head.group(1).decode('latin-1') if head else ''
    status = headers.splitlines()[0].strip() if headers else ''
    encoding = re.search(r'(?im)^content-encoding:\s*(\S+)', headers)
    date = re.search(r'(?im)^date:\s*(.+?)\s*$', headers)
    when = parsedate_to_datetime(date.group(1)) if date else None
    try:
        payload = json.loads(decode_body(data[:body_len], encoding.group(1).lower() if encoding else ''))
    except Exception as exc:  # error pages (403, CAPTCHA) are HTML, keep the reason
        payload = {'_error': f'{status}: {exc}'}
    return key, when, status, payload


def scan(cache: pathlib.Path, url_regex: str, needle: bytes):
    """Yields read_entry() results for every cache entry whose key matches url_regex.

    The key is stored as '<flags>:<url>\\0'. Entries are listed with iterdir(): the folder holds
    too many files for a shell glob.
    """
    key_re = re.compile(rb':' + url_regex.encode() + rb'\x00')
    for path in cache.iterdir():
        data = path.read_bytes()
        if needle not in data:
            continue
        try:
            parsed = read_entry(data, key_re)
        except Exception as exc:  # a partial entry must not stop the scan
            print(f'skip {path.name}: {exc}', file=sys.stderr)
            continue
        if parsed:
            yield parsed


def newest_valid(results, is_valid):
    """Keeps, per first key group, the most recent payload that passes is_valid."""
    best, bad = {}, {}
    for key, when, status, payload in results:
        ident = int(key.group(1))
        if not is_valid(payload):
            bad[ident] = payload.get('_error') or f'{status}: {str(payload)[:120]}'
            continue
        if ident not in best or (when and best[ident][0] and when > best[ident][0]):
            best[ident] = (when, payload)
    return {k: v[1] for k, v in best.items()}, bad


def write_json(path: pathlib.Path, payload) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False), encoding='utf-8')


# ---- commands -------------------------------------------------------------------------------------


def cmd_round_urls(args) -> None:
    for n in range(1, args.rounds + 1):
        print(f'{API}/unique-tournament/{args.tournament}/season/{args.season}/events/round/{n}')


def cmd_stats_urls(args) -> None:
    seen = {}
    for path in sorted(pathlib.Path(args.rounds_dir).glob('*.json'), key=lambda p: int(p.stem)):
        for event in json.loads(path.read_text(encoding='utf-8'))['events']:
            # Série C files its later group stage ("..., Group B") under the same round numbers;
            # postponed matches reappear as finished under a new id.
            if event['status']['type'] != 'finished' or ', Group ' in event['tournament']['name']:
                continue
            seen.setdefault(event['id'], (int(path.stem), event['startTimestamp']))
    for event_id, _ in sorted(seen.items(), key=lambda kv: kv[1]):
        print(f'{API}/event/{event_id}/statistics')
    print(f'{len(seen)} finished matches', file=sys.stderr)


def cmd_cache_get(args) -> None:
    results = list(scan(args.cache, '(' + re.escape(args.url) + ')', args.url.encode()))
    if not results:
        sys.exit(f'not in cache: {args.url}')
    _, _, status, payload = max(results, key=lambda r: r[1].timestamp() if r[1] else 0)
    print(status, file=sys.stderr)
    print(json.dumps(payload, ensure_ascii=False, indent=1))


def cmd_cache_rounds(args) -> None:
    url = re.escape(f'{API}/unique-tournament/{args.tournament}/season/{args.season}/events/round/')
    results = scan(args.cache, url + r'(\d+)', b'/events/round/')
    rounds, bad = newest_valid(results, lambda p: 'events' in p)
    out = pathlib.Path(args.out_dir)
    out.mkdir(parents=True, exist_ok=True)
    for n, payload in sorted(rounds.items()):
        write_json(out / f'{n}.json', payload)
        print(f'round {n}: {len(payload["events"])} events')
    for n, reason in sorted(bad.items()):
        if n not in rounds:
            print(f'round {n} invalid: {reason}')
    if rounds:
        missing = sorted(set(range(1, max(rounds) + 1)) - rounds.keys())
        print('missing rounds:', missing or 'none')


def cmd_cache_stats(args) -> None:
    text = pathlib.Path(args.urls_file).read_text()
    wanted = {int(m) for m in re.findall(r'/event/(\d+)/statistics', text)}
    results = scan(args.cache, re.escape(f'{API}/event/') + r'(\d+)/statistics', b'/statistics')
    stats, bad = newest_valid(results, lambda p: bool(p.get('statistics')))
    out = pathlib.Path(args.out_dir)
    out.mkdir(parents=True, exist_ok=True)
    found = 0
    for event_id in wanted & stats.keys():
        write_json(out / f'{event_id}.json', stats[event_id])
        found += 1
    print(f'valid: {found} / {len(wanted)}')
    for event_id in sorted(wanted - stats.keys()):
        print(f'missing {event_id}: {bad.get(event_id, "not in cache")}')


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest='command', required=True)

    p = sub.add_parser('round-urls')
    p.add_argument('tournament', type=int)
    p.add_argument('season', type=int)
    p.add_argument('rounds', type=int)
    p.set_defaults(run=cmd_round_urls)

    p = sub.add_parser('stats-urls')
    p.add_argument('rounds_dir')
    p.set_defaults(run=cmd_stats_urls)

    for name, run, positional in (
        ('cache-get', cmd_cache_get, (('url', str),)),
        ('cache-rounds', cmd_cache_rounds, (('tournament', int), ('season', int), ('out_dir', str))),
        ('cache-stats', cmd_cache_stats, (('urls_file', str), ('out_dir', str))),
    ):
        p = sub.add_parser(name)
        for arg, kind in positional:
            p.add_argument(arg, type=kind)
        p.add_argument('--cache', type=pathlib.Path, default=None)
        p.set_defaults(run=run)

    args = parser.parse_args()
    if args.command.startswith('cache-') and args.cache is None:
        args.cache = default_cache_dir()
    args.run(args)


if __name__ == '__main__':
    main()
