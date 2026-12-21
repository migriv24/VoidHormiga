"""lint_shipped_licences.py — every vendored licence goes out with the release.

THE BUG THIS EXISTS FOR: 0.8.0 vendored the BIP39 word list, named its MIT
licence in THIRD-PARTY-NOTICES.md, and left it off void.json's
`ships_beside_binary`. The installer would have carried the word list compiled
in and its notice nowhere. Caught by reading the staged installer by hand
(2026-12-20); nothing checked that the two lists agree.

So, three facts, each a failure if broken:
  1. every folder under vendor/ has a row in THIRD-PARTY-NOTICES.md's table;
  2. the licence file each row names exists in that folder;
  3. that file is shipped: named in `ships_beside_binary`, or inside a folder
     that is.

    python tools/lint_shipped_licences.py    # non-zero if any fails
"""
import fnmatch
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..'))


def notices_rows():
    """(where, [licence file patterns]) for each table row naming vendor/."""
    rows = []
    with open(os.path.join(ROOT, 'THIRD-PARTY-NOTICES.md'), encoding='utf-8') as f:
        for line in f:
            cells = [c.strip() for c in line.strip().strip('|').split('|')]
            if len(cells) < 3:
                continue
            where = re.findall(r'`(vendor/[^`]+)`', cells[1])
            if not where:
                continue
            files = re.findall(r'`([^`]+)`', cells[2])
            rows.append((where[0].rstrip('/') + '/', files))
    return rows


def shipped():
    with open(os.path.join(ROOT, 'void.json'), encoding='utf-8') as f:
        doc = json.load(f)
    for part in doc.values():
        if isinstance(part, dict) and 'ships_beside_binary' in part:
            return part['ships_beside_binary']
    return []


def is_shipped(path, ships):
    for s in ships:
        if s == path or (s.endswith('/') and path.startswith(s)):
            return True
    return False


def main():
    problems = []
    rows = notices_rows()
    ships = shipped()
    named = {where for where, _ in rows}

    vendor = os.path.join(ROOT, 'vendor')
    for d in sorted(os.listdir(vendor)):
        if os.path.isdir(os.path.join(vendor, d)) and f'vendor/{d}/' not in named:
            problems.append(f'vendor/{d}/ has no row in THIRD-PARTY-NOTICES.md')

    for where, files in rows:
        if not files:
            problems.append(f'{where}: the notices row names no licence file')
        here = os.path.join(ROOT, where)
        present = os.listdir(here) if os.path.isdir(here) else []
        for pat in files:
            found = fnmatch.filter(present, pat)
            if not found:
                problems.append(f'{where}{pat}: named in the notices, not on disk')
            for name in found:
                if not is_shipped(where + name, ships):
                    problems.append(f'{where}{name}: not in void.json ships_beside_binary,'
                                    ' so no installer carries it')

    for p in problems:
        print(p)
    print(f'lint_shipped_licences: {len(rows)} rows, {len(problems)} problem(s)')
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
