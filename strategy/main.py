#!/usr/bin/env python3
"""Past-only momentum strategy.

Reads Contract 1 prices (date,ticker,open,high,low,close,volume) and writes
date,ticker,weight rows. The weight for date d uses only closes dated <= d,
so truncating later rows cannot change earlier weights. Top-5 tickers by
trailing momentum receive 0.20 each (sum <= 1.0).
"""

import argparse
import csv
import math
import sys
from collections import defaultdict
from datetime import datetime
from pathlib import Path

WINDOW = 20
TOP_N = 5
MAX_WEIGHT = 0.20

DATE_FORMATS = (
    "%Y-%m-%d",
    "%Y/%m/%d",
    "%d-%m-%Y",
    "%d/%m/%Y",
    "%Y-%m-%d %H:%M:%S",
    "%Y-%m-%dT%H:%M:%S",
)


def normalize_date(raw):
    s = (raw or "").strip()
    for fmt in DATE_FORMATS:
        try:
            return datetime.strptime(s, fmt).date().isoformat()
        except ValueError:
            pass
    try:
        return datetime.fromisoformat(s.replace("Z", "+00:00")).date().isoformat()
    except ValueError:
        return s


def to_finite_float(raw):
    try:
        value = float(str(raw).strip())
    except (TypeError, ValueError):
        return None
    return value if math.isfinite(value) else None


def clean_row(row):
    cleaned = {}
    for key, value in row.items():
        if key is None:
            continue
        cleaned[key.strip().lstrip("\ufeff").lower()] = (
            value.strip() if isinstance(value, str) else value
        )
    return cleaned


def read_prices(path):
    by_date = defaultdict(dict)
    with open(path, newline="", encoding="utf-8-sig") as handle:
        reader = csv.DictReader(handle)
        if reader.fieldnames is None:
            return by_date
        fields = {name.strip().lstrip("\ufeff").lower() for name in reader.fieldnames if name}
        missing = {"date", "ticker", "close"} - fields
        if missing:
            raise ValueError(f"prices file missing columns: {sorted(missing)}")
        for raw_row in reader:
            row = clean_row(raw_row)
            date = normalize_date(row.get("date"))
            ticker = (row.get("ticker") or "").strip()
            close = to_finite_float(row.get("close"))
            if not date or not ticker or close is None:
                continue
            by_date[date][ticker] = close
    return by_date


def main(argv=None):
    parser = argparse.ArgumentParser(description="Past-only momentum strategy")
    parser.add_argument("--data", required=True, help="Contract 1 prices.csv")
    parser.add_argument("--out", required=True, help="output weights.csv")
    args = parser.parse_args(argv)

    try:
        by_date = read_prices(args.data)
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1

    history = defaultdict(list)
    weight_text = f"{MAX_WEIGHT:g}"
    out_parent = Path(args.out).parent
    if str(out_parent):
        out_parent.mkdir(parents=True, exist_ok=True)

    with open(args.out, "w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle, lineterminator="\n")
        writer.writerow(["date", "ticker", "weight"])
        for date in sorted(by_date):
            todays = by_date[date]
            for ticker, close in todays.items():
                history[ticker].append(close)

            scored = []
            for ticker, close in todays.items():
                hist = history[ticker]
                if len(hist) < 2:
                    continue
                ref_index = len(hist) - 1 - WINDOW if len(hist) > WINDOW else 0
                reference = hist[ref_index]
                if reference <= 0:
                    continue
                scored.append((ticker, close / reference - 1.0))

            scored.sort(key=lambda item: (-item[1], item[0]))
            for ticker in sorted(ticker for ticker, _ in scored[:TOP_N]):
                writer.writerow([date, ticker, weight_text])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
