"""Backtester tests.

Entrypoints live at repo-root ``backtester/main.py`` (see horizon.yaml);
load it by path because both entrypoints are named ``main.py``.
"""

import csv
import importlib.util
from pathlib import Path

import pytest

REPO_ROOT = Path(__file__).resolve().parents[2]


def _load_backtester():
    path = REPO_ROOT / "backtester" / "main.py"
    spec = importlib.util.spec_from_file_location("horizon_backtester", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


backtester = _load_backtester()


def test_header_only_weights_equity_stays_at_starting_cash(tmp_path):
    prices = tmp_path / "prices.csv"
    prices.write_text(
        "date,ticker,open,close\n"
        "2026-01-01,AAA,100,100\n"
        "2026-01-02,AAA,100,101\n",
        encoding="utf-8",
    )
    weights = tmp_path / "weights.csv"
    weights.write_text("date,ticker,weight\n", encoding="utf-8")
    out = tmp_path / "equity.csv"

    assert (
        backtester.main(
            [
                "--prices", str(prices),
                "--weights", str(weights),
                "--cash", "10000",
                "--cost", "0.01",
                "--out", str(out),
            ]
        )
        == 0
    )

    with open(out, newline="", encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))
    assert [(r["date"], float(r["equity"])) for r in rows] == [
        ("2026-01-01", 10000.0),
        ("2026-01-02", 10000.0),
    ]


def test_next_open_execution_and_cost_hand_calculation():
    # Hand calculation: weight 1.0 on Jan 1 executes at Jan 2 open (110),
    # not Jan 1. Buy 10000/110 shares; cost 0.01 * 10000 = 100 taken from
    # cash, so cash = -100. Jan 2 close 121 -> equity -100 + (10000/110)*121
    # = -100 + 11000 = 10900.
    prices = {
        "2026-01-01": {"AAA": (100.0, 100.0)},
        "2026-01-02": {"AAA": (110.0, 121.0)},
    }
    weights = {"2026-01-01": {"AAA": 1.0}}

    rows = backtester.run(prices, weights, cash=10000.0, cost_rate=0.01)

    assert rows[0] == ("2026-01-01", 10000.0)
    assert rows[1][0] == "2026-01-02"
    assert rows[1][1] == pytest.approx(10900.0)


@pytest.mark.parametrize(
    "day3_aaa",
    [
        None,              # AAA row absent entirely on Jan 3
        (100.0, None),     # row present, close missing/invalid (parsed None)
        (100.0, 0.0),      # row present, close not positive
    ],
)
def test_r10_missing_close_marked_at_last_known_close(day3_aaa):
    # Buy 100 shares @100 on Jan 2 (close 105). On Jan 3 there is no valid
    # AAA close, so equity must stay marked at the last known close (105):
    # 100 * 105 = 10500, not 0.
    prices = {
        "2026-01-01": {"AAA": (100.0, 100.0)},
        "2026-01-02": {"AAA": (100.0, 105.0)},
    }
    day3 = {"BBB": (10.0, 10.0)}  # keeps Jan 3 a trading date
    if day3_aaa is not None:
        day3["AAA"] = day3_aaa
    prices["2026-01-03"] = day3
    weights = {"2026-01-01": {"AAA": 1.0}}

    rows = backtester.run(prices, weights, cash=10000.0, cost_rate=0.0)

    assert rows == [
        ("2026-01-01", 10000.0),
        ("2026-01-02", 10500.0),
        ("2026-01-03", 10500.0),
    ]


def test_latest_weights_before_same_open_wins():
    # Trading dates Jan 1 and Jan 10; weights on Jan 1 and Jan 5 both map
    # to the Jan 10 open. Only the latest weights date (Jan 5) executes.
    weights = {
        "2026-01-01": {"AAA": 1.0},
        "2026-01-05": {"AAA": 0.5},
    }
    executions = backtester.build_executions(
        weights, ["2026-01-01", "2026-01-10"]
    )
    assert executions == {1: {"AAA": 0.5}}

    # End-to-end: 0.5 weight buys 50 shares @100 on Jan 10, cash 5000 left;
    # close 110 -> equity 5000 + 50*110 = 10500 (1.0 would give 11000).
    prices = {
        "2026-01-01": {"AAA": (100.0, 100.0)},
        "2026-01-10": {"AAA": (100.0, 110.0)},
    }
    rows = backtester.run(prices, weights, cash=10000.0, cost_rate=0.0)
    assert rows == [("2026-01-01", 10000.0), ("2026-01-10", 10500.0)]


def test_horizon_yaml_paths_match_entrypoints():
    text = (REPO_ROOT / "horizon.yaml").read_text(encoding="utf-8")
    assert "strategy/main.py" in text
    assert "backtester/main.py" in text
    assert (REPO_ROOT / "strategy" / "main.py").is_file()
    assert (REPO_ROOT / "backtester" / "main.py").is_file()
