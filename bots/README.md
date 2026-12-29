# Bots — Part 6 (`bots/main.py`)

- **Owner:** Member 3 (`@gangesh3`)
- **Validator (independent):** Member 1 (`@Sudarshan-code-lab`)

## What it does

`bots/main.py` is a conservative, deterministic, Python 3.11+ **standard-library-only** market-making bot implementing the repository's Contract 2 v1 JSON-Lines target over TCP. It is built for Part 6 (automated simulator grading), where rule compliance determines pass/fail.

**Verification boundary:** the organiser's actual `docs/contract2_v1.md` and
`docs/schemas/` are not present in the inspected repository refs. The bot's
protocol description and fake-simulator results are implementation-owner
claims, not proof of exact organiser Contract 2 compliance or independent
validation.

Key behaviours:
- Computes a tick-aligned integer reference price from the latest `book_update`: `(best_bid + best_ask) / 2` if both sides exist, else `last_trade`, else the single available side; skips quoting on a completely empty book with `last_trade: null` (still sends `end_step`).
- Quotes at most **one resting bid and one resting ask** (limit orders only, small qty `QUOTE_QTY = 2`, base half-spread `HALF_SPREAD_TICKS = 3`).
- Applies symmetric integer **inventory skew** (`SKEW_MAX_TICKS = 6`): positive inventory shifts both quotes down; negative inventory shifts both quotes up.
- Enforces **risk and protocol caps dynamically from `session_start`** (nothing hard-coded):
  - Soft cap at 80% of `max_inventory` (80 for `max_inventory = 100`): stops adding risk and cancels resting risk-increasing quotes.
  - Hard worst-case guard: includes both live resting orders and unacked in-flight orders so worst-case fill never exceeds `±max_inventory`.
  - Per-step message counter enforcing `<= max_msgs_per_step` (5) `new_order`/`cancel` messages before `end_step`.
  - Anti-self-trade check ensuring new bid `<` resting/pending ask and new ask `>` resting/pending bid.
  - Monotonic, never-reused `client_id` (`b-1`, `b-2`, …), including after rejections.
- Tracks inventory/cash from **confirmed `fill` messages** and reconciles unconditionally to authoritative `step.inventory` / `step.cash`.
- Latches `frozen = True` on `{"type":"frozen", ...}` and sends zero orders/cancels thereafter (still answers every `step` with `end_step`).
- Exits immediately with code `0` on `session_end` without sending trailing bytes.
- Ignores malformed lines, non-UTF-8 bytes, unknown fields, and unknown message types (logs diagnostics to `stderr`).

## Inputs and outputs

- **CLI arguments (both required via `argparse`):** `--host <host> --port <port>`
- **Inbound (Contract 2 v1 JSON-Lines):** `session_start`, `ack`, `fill`, `cancelled`, `book_update`, `step`, `frozen`, `error`, `session_end`
- **Outbound (Contract 2 v1 JSON-Lines, ≤ 4,096 bytes/line, no extra fields):** `new_order` (limit orders), `cancel`, `end_step`
- **Logs:** concise diagnostic lines on `stderr` only.

## How to run it

```bash
python bots/main.py --host {host} --port {port}
```

Configured in `horizon.yaml` as:

```yaml
bot: python bots/main.py --host {host} --port {port}
```

## How to test it

1. Syntax check:
   ```bash
   python -m py_compile bots/main.py
   ```
2. CLI validation:
   ```bash
   python bots/main.py
   python bots/main.py --host 127.0.0.1 --port abc
   ```
   Both exit with code `2` and print argparse usage/error without a traceback.
3. Local fake-simulator validation (run with a separate local Contract 2 v1 TCP test harness — not included in this PR):
   - Verified across 54 steps (`tick=5, max_inventory=100, max_msgs_per_step=5`): `end_step.n == step.n` on every step, `max_msgs_seen=2/5`, `unique_cids=53`, `max_abs_worst_case=99/100`, `msgs_while_frozen=0`, `0` reconciliation mismatches across all 41 real fills (only the 2 intentional forced inventory jumps triggered reconciliation warnings), malformed/unknown/`error` lines ignored, `new_order` rejection (`off_tick`) and cancel race (`already_filled`) handled cleanly, empty book + `last_trade: null` sent `0` orders, exit code `0` on `session_end`, zero tracebacks.
   - Additional edge scenarios passed: `tick=1, max_inventory=3, max_msgs_per_step=1` (7 steps, `max_msgs_seen=1/1`) and `tick=10, max_inventory=5, max_msgs_per_step=2` (7 steps, `max_msgs_seen=2/2`).
4. Joint integration test (pending): run `bots/main.py` inside the submission Docker image (`python:3.11-slim`, offline) against Member 2's C++ engine / Contract 2 v1 simulator once ready.

## Design decisions

- **Pure integer arithmetic** for tick rounding, mid rounding, and skew — avoids floating-point drift and guarantees prices are integer paise multiples of `tick`.
- **Worst-case inventory tracking** (live resting + pending unacked orders) instead of current inventory alone — prevents double-fills from breaching `±max_inventory`.
- **Cancel-then-requote** (wait for cancel confirmation or terminal fill/rejection before replacing a side) — sacrifices 1 step of quote latency to guarantee at most one active quote per side and exact cap safety.
- **No `order_type: "market"`** — avoids unexpected immediate sweeps and `market_unfilled` churn.
- **Latched `frozen` flag** — Contract 2 v1 `docs/schemas/step.json` has `additionalProperties: false` and no `frozen`/unfrozen field, so staying frozen for the rest of the session (while still answering `end_step`) is the safest compliant behaviour.

## Known limitations

- Quoting parameters (`QUOTE_QTY`, `HALF_SPREAD_TICKS`, `SKEW_MAX_TICKS`, `CANCEL_STALE_TICKS`, `SOFT_CAP_PCT`) are fixed conservative constants at the top of `bots/main.py` and are not tuned for PnL.
- At high inventory skew, quotes may cross the opposite touch (marketable limit order) to shed inventory; self-trading against the bot's own resting quote is blocked.
- Wait-for-cancel-ack adds one step of requote latency after price moves.
- Not yet tested against Member 2's live C++ matching engine, the organisers' simulator, or inside the `python:3.11-slim` Docker container (local tests ran on Python 3.13.12).
- `cancelled` (`market_unfilled`), `unknown_order`/`not_owner` cancel rejections, and full 6,000-step endurance runs have not yet been executed against a real simulator.
