#!/usr/bin/env python3
from __future__ import annotations

import argparse
import math
import re
import sys
from collections import defaultdict
from dataclasses import dataclass
from datetime import date


@dataclass
class MatchRecord:
    wins: int = 0
    draws: int = 0
    losses: int = 0

    @property
    def games(self) -> int:
        return self.wins + self.draws + self.losses

    @property
    def score(self) -> float:
        return self.wins + 0.5 * self.draws


def parse_opponent_elo(name: str) -> float:
    match = re.search(r"(\d+)$", name)
    if not match:
        raise ValueError(f"Cannot parse reference Elo from opponent name: {name!r}")
    return float(match.group(1))


def parse_pgn(path: str, hero: str) -> dict[str, MatchRecord]:
    records: dict[str, MatchRecord] = defaultdict(MatchRecord)
    white = black = result = None

    with open(path, encoding="utf-8", errors="replace") as fh:
        for raw_line in fh:
            line = raw_line.strip()
            if line.startswith("[White "):
                white = line.split('"', 2)[1]
            elif line.startswith("[Black "):
                black = line.split('"', 2)[1]
            elif line.startswith("[Result "):
                result = line.split('"', 2)[1]

            if white and black and result:
                if result in {"1-0", "0-1", "1/2-1/2"}:
                    if white == hero:
                        rec = records[black]
                        if result == "1-0":
                            rec.wins += 1
                        elif result == "0-1":
                            rec.losses += 1
                        else:
                            rec.draws += 1
                    elif black == hero:
                        rec = records[white]
                        if result == "0-1":
                            rec.wins += 1
                        elif result == "1-0":
                            rec.losses += 1
                        else:
                            rec.draws += 1
                white = black = result = None

    return dict(records)


def expected_score(rating: float, opp_rating: float) -> float:
    return 1.0 / (1.0 + 10.0 ** ((opp_rating - rating) / 400.0))


def estimate_elo(
    records: dict[str, MatchRecord],
) -> tuple[float | None, float | None, str]:
    total_games = sum(r.games for r in records.values())
    total_score = sum(r.score for r in records.values())

    if total_games == 0:
        return None, None, "No completed games found in PGN."

    opp_ratings = {opp: parse_opponent_elo(opp) for opp in records}

    if total_score <= 0.0:
        lowest = min(opp_ratings.values())
        return None, None, f"< {lowest - 400:.0f} Elo (0.0% score — tier too strong)"

    if total_score >= total_games:
        highest = max(opp_ratings.values())
        return None, None, f"> {highest + 400:.0f} Elo (100.0% score — move up a tier)"

    # Bisection for exact logistic MLE: sum(N_i * E(R, R_i)) == total_score
    lo, hi = -500.0, 4500.0
    for _ in range(80):
        mid = 0.5 * (lo + hi)
        exp_total = sum(
            r.games * expected_score(mid, opp_ratings[opp])
            for opp, r in records.items()
        )
        if exp_total < total_score:
            lo = mid
        else:
            hi = mid

    elo = 0.5 * (lo + hi)
    k = math.log(10.0) / 400.0
    fisher_info = (k * k) * sum(
        r.games
        * expected_score(elo, opp_ratings[opp])
        * (1.0 - expected_score(elo, opp_ratings[opp]))
        for opp, r in records.items()
    )
    ci95 = 1.96 / math.sqrt(fisher_info) if fisher_info > 0 else float("inf")
    return elo, ci95, f"**~{elo:.0f} ± {ci95:.0f} Elo** (95% CI)"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("pgn", help="Path to gauntlet PGN file")
    parser.add_argument("--hero", default="AstralMind")
    parser.add_argument("--ref", default="main")
    parser.add_argument("--tier", default="starter")
    parser.add_argument("--tc", default="10+0.1")
    parser.add_argument("--run-url", default="")
    args = parser.parse_args()

    records = parse_pgn(args.pgn, args.hero)
    elo, ci95, headline = estimate_elo(records)

    total_w = sum(r.wins for r in records.values())
    total_d = sum(r.draws for r in records.values())
    total_l = sum(r.losses for r in records.values())
    total_g = total_w + total_d + total_l
    total_pct = (100.0 * (total_w + 0.5 * total_d) / total_g) if total_g else 0.0

    lines = [
        f"### 🏆 Astral-Mind Elo Gauntlet (`{args.tier}` | `tc={args.tc}`)",
        "",
        f"**Ref:** `{args.ref}`",
        f"**Estimated Strength:** {headline}",
        f"**Total:** {total_g} games (`+{total_w} ={total_d} -{total_l}`, {total_pct:.1f}%)",
        "",
        "| Opponent | Ref Elo | Games | W / D / L | Score |",
        "| :--- | :---: | :---: | :---: | :---: |",
    ]

    for opp, rec in sorted(
        records.items(), key=lambda item: parse_opponent_elo(item[0])
    ):
        opp_elo = parse_opponent_elo(opp)
        pct = 100.0 * rec.score / rec.games if rec.games else 0.0
        lines.append(
            f"| `{opp}` | {opp_elo:.0f} | {rec.games} | {rec.wins} / {rec.draws} / {rec.losses} | {pct:.1f}% |"
        )

    elo_cell = (
        f"~{elo:.0f} ± {ci95:.0f}"
        if elo is not None and ci95 is not None
        else headline.replace("*", "")
    )
    run_link = f"[run]({args.run_url})" if args.run_url else "-"
    readme_row = (
        f"| `vX.Y` | {date.today().isoformat()} | `{args.ref[:7]}` | "
        f"*(describe changes)* | **{elo_cell}** | `{args.tier}` ({total_g}g @ `{args.tc}`) | {run_link} |"
    )

    lines.extend(
        [
            "",
            "*Reference opponents use Stockfish `UCI_Elo` (calibrated at 120+1 to CCRL 40/4); blitz results are an approximation.*",
            "",
            "<details><summary>Ready-to-paste row for README.md</summary>",
            "",
            "```markdown",
            readme_row,
            "```",
            "</details>",
        ]
    )

    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
