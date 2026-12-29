"""Strategy tests (entrypoint: repo-root ``strategy/main.py``)."""

import csv
import importlib.util
from datetime import date, timedelta
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]


def _load_strategy():
    path = REPO_ROOT / "strategy" / "main.py"
    spec = importlib.util.spec_from_file_location("horizon_strategy", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


strategy = _load_strategy()


def _write_prices(path, n_days):
    start = date(2026, 1, 1)
    with open(path, "w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle, lineterminator="\n")
        writer.writerow(["date", "ticker", "open", "high", "low", "close", "volume"])
        for i in range(n_days):
            day = (start + timedelta(days=i)).isoformat()
            for ticker, close in (("AAA", 100.0 + i), ("BBB", 100.0 + 2 * i)):
                writer.writerow([day, ticker, close, close, close, close, 1000])
    return start


def test_strategy_past_only_truncation_invariant(tmp_path):
    # Weights for a date use only closes dated <= that date, so truncating
    # later rows cannot change earlier weights.
    full = tmp_path / "prices_full.csv"
    truncated = tmp_path / "prices_truncated.csv"
    start = _write_prices(full, 30)
    _write_prices(truncated, 25)
    cutoff = (start + timedelta(days=24)).isoformat()

    out_full = tmp_path / "weights_full.csv"
    out_trunc = tmp_path / "weights_truncated.csv"
    assert strategy.main(["--data", str(full), "--out", str(out_full)]) == 0
    assert strategy.main(["--data", str(truncated), "--out", str(out_trunc)]) == 0

    def rows(path):
        with open(path, newline="", encoding="utf-8") as handle:
            return list(csv.DictReader(handle))

    full_rows = [r for r in rows(out_full) if r["date"] <= cutoff]
    trunc_rows = rows(out_trunc)
    assert trunc_rows  # non-vacuous: truncated run emits weights
    assert full_rows == trunc_rows
