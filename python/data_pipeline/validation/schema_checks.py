"""Schema checks for Contract 1 price rows (Member 1).

Day 3: stub only. Logic is added on Day 6.

Function to add:
    check_schema(rows) -> list[dict]
        Return one issue for each failed rule:
        missing column, wrong type, bad ISO date, wrong column order.

Contract 1: docs/data_contract.md
Columns: date, ticker, open, high, low, close, volume
"""

CONTRACT_COLUMNS = ["date", "ticker", "open", "high", "low", "close", "volume"]


def check_schema(rows):
    """Check rows against Contract 1. Not implemented yet (Day 6)."""
    raise NotImplementedError("schema checks are planned for Day 6")
