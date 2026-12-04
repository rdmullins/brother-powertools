#!/usr/bin/env python3
"""Add safe answer aliases to BSDGames Quiz subject decks.

Automatic aliases:
  --articles       Remove a leading A, An, or The.
  --parenthetical  Expand answers such as "(Piet) Mondrian" to also accept
                   "Mondrian" and "Piet Mondrian".
  --all            Enable both.

Possible surname-only aliases for ordinary multiword proper names are written
to a TSV review file, never applied automatically. A generic last-word rule
would incorrectly shorten titles, places, organizations, and other answers.

Dry-run is the default. Use --apply to modify files; timestamped backups are
created first. The script is idempotent and preserves the question text.
"""
from __future__ import annotations
import argparse, csv, re, shutil, sys
from collections import Counter
from datetime import datetime
from pathlib import Path

ARTICLE = re.compile(r"^(?:a|an|the)\s+(.+)$", re.I)
OPTIONAL = re.compile(r"^\(\s*([^()]+?)\s*\)\s*([^()]+?)\s*$")
EXCLUDED = {
    "city","state","country","island","islands","river","lake","mountain",
    "ocean","sea","university","college","company","corporation","committee",
    "association","department","kingdom","republic","empire","street","avenue",
    "road","bridge","airport","museum","theatre","theater","opera","symphony",
    "sonata","concerto","novel","book","film","movie","album","song","play",
    "poem","painting","composition","night","day","dream","story","house",
    "hotel","park","national","international"
}
START_EXCLUDED = {"a","an","the","united","new","old","north","south","east",
                  "west","great","little","mount","lake","river","saint","st","fort"}

def norm(s):
    return re.sub(r"\s+", " ", s).strip()

def safe_aliases(answer, articles, parenthetical):
    out = []
    if articles:
        m = ARTICLE.match(answer)
        if m:
            out.append(norm(m.group(1)))
    if parenthetical:
        m = OPTIONAL.match(answer)
        if m:
            first, surname = norm(m.group(1)), norm(m.group(2))
            out.extend([surname, first + " " + surname])
    return out

def surname_candidate(answer):
    s = norm(answer)
    if not s or s.startswith("(") or any(c in s for c in '"/,:;!?'):
        return None
    words = s.split()
    if not 2 <= len(words) <= 4:
        return None
    if any(w.casefold().strip(".,") in EXCLUDED for w in words):
        return None
    if words[0].casefold().strip(".") in START_EXCLUDED:
        return None
    if not all(w[0].isupper() for w in words):
        return None
    if any(w.isupper() and len(w) > 1 for w in words):
        return None
    return words[-1].strip(".,;:")

def transform(path, articles, parenthetical, review):
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    changed = aliases = reviewed = 0
    result = []
    for line_no, line in enumerate(lines, 1):
        if not line or ":" not in line:
            result.append(line)
            continue
        question, answer_text = line.split(":", 1)
        answers = [norm(x) for x in answer_text.split("|") if norm(x)]
        seen = {x.casefold() for x in answers}
        additions = []
        for answer in answers:
            for alias in safe_aliases(answer, articles, parenthetical):
                if alias and alias.casefold() not in seen:
                    additions.append(alias)
                    seen.add(alias.casefold())
            candidate = surname_candidate(answer)
            if candidate and candidate.casefold() not in seen:
                review.append([str(path), str(line_no), answer, candidate, question])
                reviewed += 1
        if additions:
            result.append(question + ":" + "|".join(answers + additions))
            changed += 1
            aliases += len(additions)
        else:
            result.append(line)
    return result, changed, aliases, reviewed

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("directory", nargs="?", type=Path, default=Path("data/quiz/subjects"))
    p.add_argument("--articles", action="store_true")
    p.add_argument("--parenthetical", action="store_true")
    p.add_argument("--all", action="store_true")
    p.add_argument("--apply", action="store_true", help="write changes (default is dry-run)")
    p.add_argument("--review-file", type=Path, default=Path("surname_alias_review.tsv"))
    a = p.parse_args()
    if not a.directory.is_dir():
        sys.exit(f"Directory not found: {a.directory}")
    files = sorted(a.directory.glob("*.txt"))
    if not files:
        sys.exit(f"No .txt decks found in {a.directory}")
    articles = a.articles or a.all or not (a.articles or a.parenthetical)
    parenthetical = a.parenthetical or a.all or not (a.articles or a.parenthetical)
    review = []
    totals = Counter()
    prepared = {}
    for f in files:
        lines, changed, aliases, reviewed = transform(f, articles, parenthetical, review)
        prepared[f] = lines
        totals.update(files=1, changed_lines=changed, aliases=aliases, review=reviewed)
    if a.apply:
        backup = a.directory / ("backup-" + datetime.now().strftime("%Y%m%d-%H%M%S"))
        backup.mkdir()
        for f in files:
            shutil.copy2(f, backup / f.name)
            f.write_text("\n".join(prepared[f]) + "\n", encoding="utf-8", newline="\n")
        print(f"Backups: {backup}")
    if review:
        with a.review_file.open("w", encoding="utf-8", newline="") as h:
            w = csv.writer(h, delimiter="\t", lineterminator="\n")
            w.writerow(["file","line","existing_answer","surname_candidate","question"])
            w.writerows(review)
        print(f"Surname review report: {a.review_file}")
    print(f"Deck files scanned:       {totals['files']:,}")
    print(f"Lines to change:          {totals['changed_lines']:,}")
    print(f"Aliases to add:           {totals['aliases']:,}")
    print(f"Possible surname reviews: {totals['review']:,}")
    print("Changes applied." if a.apply else "Dry run only; no deck files changed. Add --apply to write changes.")

if __name__ == "__main__":
    main()
