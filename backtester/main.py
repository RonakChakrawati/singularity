#!/usr/bin/env python3
"""Backtester per Starter Pack spec v1 clarified rules.

Weights dated d execute at the next trading open (first price date > d).
Trades happen only for tickers with a valid open on the execution date;
held tickers missing that day keep their shares and are excluded from the
rebalance value V. Cost = cost * |shares traded * open| is taken from cash
on buys and sells. Equity is marked at each trading date's close (R10: a
holding with a missing/invalid close today is marked at its last known
valid close). When several weights rows map to the same execution open,
only the latest weights date executes.
"""

import argparse
import csv
import math
import sys
from bisect import bisect_right
from collections import defaultdict
from datetime import datetime
from pathlib import Path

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


def require_columns(fieldnames, required, label):
    if fieldnames is None:
        raise ValueError(f"{label} file has no header")
    fields = {name.strip().lstrip("\ufeff").lower() for name in fieldnames if name}
    missing = set(required) - fields
    if missing:
        raise ValueError(f"{label} file missing columns: {sorted(missing)}")


def read_prices(path):
    by_date = defaultdict(dict)
    with open(path, newline="", encoding="utf-8-sig") as handle:
        reader = csv.DictReader(handle)
        require_columns(reader.fieldnames, {"date", "ticker", "open", "close"}, "prices")
        for raw_row in reader:
            row = clean_row(raw_row)
            date = normalize_date(row.get("date"))
            ticker = (row.get("ticker") or "").strip().upper()
            if not date or not ticker:
                continue
            by_date[date][ticker] = (
                to_finite_float(row.get("open")),
                to_finite_float(row.get("close")),
            )
    return by_date


def read_weights(path):
    by_date = defaultdict(dict)
    with open(path, newline="", encoding="utf-8-sig") as handle:
        reader = csv.DictReader(handle)
        if reader.fieldnames is None:
            return by_date
        require_columns(reader.fieldnames, {"date", "ticker", "weight"}, "weights")
        for raw_row in reader:
            row = clean_row(raw_row)
            date = normalize_date(row.get("date"))
            ticker = (row.get("ticker") or "").strip().upper()
            weight = to_finite_float(row.get("weight"))
            if not date or not ticker or weight is None:
                continue
            by_date[date][ticker] = weight
    return by_date


def build_executions(weights_by_date, trading_dates):
    # Spec: when several weights rows map to the same execution open,
    # only the latest weights date executes.
    executions = {}
    for date, weights in weights_by_date.items():
        index = bisect_right(trading_dates, date)
        if index >= len(trading_dates):
            continue
        current = executions.get(index)
        if current is None or date > current[0]:
            executions[index] = (date, weights)
    return {index: weights for index, (_, weights) in executions.items()}


def run(prices_by_date, weights_by_date, cash, cost_rate):
    trading_dates = sorted(prices_by_date)
    executions = build_executions(weights_by_date, trading_dates)
    holdings = {}
    last_valid_close = {}
    equity_rows = []

    for index, date in enumerate(trading_dates):
        todays = prices_by_date.get(date, {})
        if index in executions:
            weights = executions[index]

            def valid_open(ticker):
                entry = todays.get(ticker)
                if entry is None:
                    return None
                open_price = entry[0]
                return open_price if open_price is not None and open_price > 0 else None

            value = cash
            for ticker, shares in holdings.items():
                open_price = valid_open(ticker)
                if open_price is not None:
                    value += shares * open_price

            targets = {}
            for ticker, weight in weights.items():
                open_price = valid_open(ticker)
                if open_price is not None:
                    targets[ticker] = weight * value / open_price
            for ticker in holdings:
                if ticker not in targets and valid_open(ticker) is not None:
                    targets.setdefault(ticker, 0.0)

            deltas = {}
            spent = 0.0
            traded_value = 0.0
            for ticker, target_shares in targets.items():
                delta = target_shares - holdings.get(ticker, 0.0)
                deltas[ticker] = delta
                notional = delta * valid_open(ticker)
                spent += notional
                traded_value += abs(notional)

            cash -= spent + cost_rate * traded_value
            for ticker, delta in deltas.items():
                new_shares = holdings.get(ticker, 0.0) + delta
                if new_shares == 0.0:
                    holdings.pop(ticker, None)
                else:
                    holdings[ticker] = new_shares

        # R10: update last known valid close per ticker (all tickers, not
        # only held ones); missing/invalid closes today fall back to it.
        for ticker, entry in todays.items():
            close_price = entry[1]
            if close_price is not None and math.isfinite(close_price) and close_price > 0:
                last_valid_close[ticker] = close_price

        equity = cash
        for ticker, shares in holdings.items():
            equity += shares * last_valid_close.get(ticker, 0.0)
        equity_rows.append((date, equity))
    return equity_rows


def main(argv=None):
    parser = argparse.ArgumentParser(description="Contract 1 weights backtester")
    parser.add_argument("--prices", required=True, help="Contract 1 prices.csv")
    parser.add_argument("--weights", required=True, help="date,ticker,weight csv")
    parser.add_argument("--cash", required=True, type=float, help="starting cash")
    parser.add_argument("--cost", required=True, type=float, help="cost rate per unit traded notional")
    parser.add_argument("--out", required=True, help="output equity.csv")
    args = parser.parse_args(argv)

    if not math.isfinite(args.cash) or not math.isfinite(args.cost):
        print("error: --cash and --cost must be finite numbers", file=sys.stderr)
        return 1

    try:
        prices_by_date = read_prices(args.prices)
        weights_by_date = read_weights(args.weights)
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1

    equity_rows = run(prices_by_date, weights_by_date, args.cash, args.cost)

    out_parent = Path(args.out).parent
    if str(out_parent):
        out_parent.mkdir(parents=True, exist_ok=True)
    with open(args.out, "w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle, lineterminator="\n")
        writer.writerow(["date", "equity"])
        for date, equity in equity_rows:
            writer.writerow([date, repr(equity)])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
