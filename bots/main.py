"""Conservative Contract 2 v1 market-making bot (Member 3 - Singularity).

Usage:
    python bots/main.py --host <host> --port <port>

Standard library only (Python 3.11+). Speaks Contract 2 v1 JSON-Lines over TCP:
- Reads session_start, ack, fill, cancelled, book_update, step, frozen, error,
  and session_end messages.
- Sends at most max_msgs_per_step new_order/cancel messages per step, followed
  by end_step with the exact same step number n.
- Enforces strict worst-case inventory limits against session_start.max_inventory
  (including both resting and in-flight orders), stops adding risk at the soft cap,
  sends no orders while frozen, and exits cleanly with code 0 on session_end.
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
import json
import socket
import sys
from typing import Any

# Configurable strategy constants (no hard-coded host, port, ticker, price, or tick).
QUOTE_QTY = 2                # Default per-order quantity in units (small: 1-5).
HALF_SPREAD_TICKS = 3        # Base half-spread in ticks (2-5 ticks).
SKEW_MAX_TICKS = 6           # Max quote shift in ticks at +/- max_inventory.
CANCEL_STALE_TICKS = 1       # Cancel resting quote if desired price moved >= this many ticks.
SOFT_CAP_PCT = 80            # Stop adding risk when |inventory| >= SOFT_CAP_PCT% of max_inventory.
MAX_LINE_BYTES = 4096        # Contract 2 v1 max JSON line length including trailing '\n'.


def _is_int(value: Any) -> bool:
    """Return True only for real ints (excluding booleans)."""
    return isinstance(value, int) and not isinstance(value, bool)


def _log(msg: str) -> None:
    """Write concise diagnostic logs to stderr."""
    print(f"[bot] {msg}", file=sys.stderr, flush=True)


def _round_to_tick(price: int, tick: int) -> int:
    """Round an integer price (paise) to the nearest valid tick multiple (>= tick)."""
    rounded = ((price + (tick // 2)) // tick) * tick
    return tick if rounded < tick else rounded


def _round_mid_to_tick(best_bid: int, best_ask: int, tick: int) -> int:
    """Round (best_bid + best_ask) / 2 to the nearest tick multiple using integer math."""
    mid2 = best_bid + best_ask
    rounded = ((mid2 + tick) // (2 * tick)) * tick
    return tick if rounded < tick else rounded


def _parse_levels(raw: Any) -> list[tuple[int, int]]:
    """Defensively parse top-N [price, total_qty] levels from a book_update."""
    if not isinstance(raw, list):
        return []
    levels: list[tuple[int, int]] = []
    for entry in raw:
        if (
            isinstance(entry, list)
            and len(entry) == 2
            and _is_int(entry[0])
            and _is_int(entry[1])
            and entry[0] >= 1
            and entry[1] >= 1
        ):
            levels.append((entry[0], entry[1]))
    return levels


@dataclass
class PendingOrder:
    client_id: str
    side: str
    price: int
    qty: int


@dataclass
class LiveOrder:
    order_id: int
    client_id: str
    side: str
    price: int
    remaining: int
    cancel_pending: bool = False


@dataclass
class BookSnapshot:
    seq: int
    bids: list[tuple[int, int]]
    asks: list[tuple[int, int]]
    last_trade: int | None


class MarketMakingBot:
    """Stateful, deterministic Contract 2 v1 market-making bot."""

    def __init__(self, sock: socket.socket) -> None:
        self.sock = sock

        # Session configuration populated strictly from session_start.
        self.session_started = False
        self.session_id = ""
        self.tick = 0
        self.max_inventory = 0
        self.max_msgs_per_step = 0
        self.soft_cap = 0

        # Authoritative vs fill-derived state.
        self.inventory = 0
        self.cash = 0
        self.has_seen_step = False
        self.total_fills = 0
        self.reconcile_mismatches = 0
        self.frozen = False

        # Order tracking (at most 1 resting/pending quote per side).
        self._client_seq = 0
        self.pending_new: dict[str, PendingOrder] = {}
        self.live_orders: dict[int, LiveOrder] = {}

        # Latest book snapshot received.
        self.latest_book: BookSnapshot | None = None

        # Step counters/stats.
        self.steps_answered = 0

    def _next_client_id(self) -> str:
        """Generate a unique, never-reused client_id (1-32 chars)."""
        self._client_seq += 1
        cid = f"b-{self._client_seq}"
        if len(cid) > 32:
            raise ValueError("client_id exceeded 32 characters")
        return cid

    def _send(self, payload: dict[str, Any]) -> None:
        """Encode one strict JSON-Line message and transmit it."""
        raw = (
            json.dumps(payload, separators=(",", ":"), ensure_ascii=True).encode("utf-8")
            + b"\n"
        )
        if len(raw) > MAX_LINE_BYTES:
            raise ValueError(f"outbound line exceeds {MAX_LINE_BYTES} bytes: {len(raw)}")
        self.sock.sendall(raw)

    def _compute_reference_price(self) -> int | None:
        """Compute tick-aligned reference price from latest book_update.

        Priority:
          1. mid = (best_bid + best_ask) / 2 if both sides exist
          2. last_trade if set
          3. the single available side (best bid or best ask)
          4. None if book is completely empty and last_trade is null
        """
        if self.latest_book is None or self.tick <= 0:
            return None
        bids = self.latest_book.bids
        asks = self.latest_book.asks
        last_trade = self.latest_book.last_trade

        if bids and asks:
            return _round_mid_to_tick(bids[0][0], asks[0][0], self.tick)
        if last_trade is not None:
            return _round_to_tick(last_trade, self.tick)
        if bids:
            return _round_to_tick(bids[0][0], self.tick)
        if asks:
            return _round_to_tick(asks[0][0], self.tick)
        return None

    def _compute_skew_ticks(self) -> int:
        """Compute integer quote shift in ticks against current inventory.

        Positive inventory -> positive skew -> shifts BOTH bid and ask DOWN.
        Negative inventory -> negative skew -> shifts BOTH bid and ask UP.
        """
        if self.max_inventory <= 0 or self.inventory == 0:
            return 0
        clamped = max(-self.max_inventory, min(self.max_inventory, self.inventory))
        mag = abs(clamped)
        skew_mag = (mag * SKEW_MAX_TICKS + (self.max_inventory // 2)) // self.max_inventory
        return skew_mag if clamped > 0 else -skew_mag

    def _committed_qty(self, side: str) -> int:
        """Total remaining qty of all live + unacked orders on one side."""
        live_qty = sum(o.remaining for o in self.live_orders.values() if o.side == side)
        pending_qty = sum(o.qty for o in self.pending_new.values() if o.side == side)
        return live_qty + pending_qty

    def _has_pending_new(self, side: str) -> bool:
        return any(o.side == side for o in self.pending_new.values())

    def _live_by_side(self, side: str) -> list[LiveOrder]:
        return [o for o in self.live_orders.values() if o.side == side]

    def _desired_quotes(self, ref: int) -> tuple[tuple[int, int] | None, tuple[int, int] | None]:
        """Return ((bid_price, bid_qty) | None, (ask_price, ask_qty) | None)."""
        skew = self._compute_skew_ticks()
        raw_bid = ref - (HALF_SPREAD_TICKS + skew) * self.tick
        raw_ask = ref + (HALF_SPREAD_TICKS - skew) * self.tick

        bid_price = max(self.tick, _round_to_tick(raw_bid, self.tick))
        ask_price = max(self.tick, _round_to_tick(raw_ask, self.tick))
        if ask_price <= bid_price:
            ask_price = bid_price + self.tick

        committed_buy = self._committed_qty("buy")
        committed_sell = self._committed_qty("sell")
        buy_room = self.max_inventory - (self.inventory + committed_buy)
        sell_room = self.max_inventory + (self.inventory - committed_sell)

        desired_bid: tuple[int, int] | None = None
        if self.inventory < self.soft_cap and buy_room >= 1:
            bid_qty = min(QUOTE_QTY, buy_room)
            if self.inventory + committed_buy + bid_qty <= self.max_inventory:
                desired_bid = (bid_price, bid_qty)

        desired_ask: tuple[int, int] | None = None
        if self.inventory > -self.soft_cap and sell_room >= 1:
            ask_qty = min(QUOTE_QTY, sell_room)
            if self.inventory - committed_sell - ask_qty >= -self.max_inventory:
                desired_ask = (ask_price, ask_qty)

        return desired_bid, desired_ask

    def _handle_session_start(self, msg: dict[str, Any]) -> None:
        tick = msg.get("tick")
        max_inv = msg.get("max_inventory")
        max_msgs = msg.get("max_msgs_per_step")
        session = msg.get("session", "")

        if not (_is_int(tick) and tick >= 1):
            _log(f"invalid session_start tick={tick!r}; ignoring session_start")
            return
        if not (_is_int(max_inv) and max_inv >= 1):
            _log(f"invalid session_start max_inventory={max_inv!r}; ignoring session_start")
            return
        if not (_is_int(max_msgs) and max_msgs >= 1):
            _log(f"invalid session_start max_msgs_per_step={max_msgs!r}; ignoring session_start")
            return
        if tick not in (1, 5, 10):
            _log(f"warning: unexpected tick={tick} (expected 1, 5, or 10)")

        self.session_id = session if isinstance(session, str) else ""
        self.tick = tick
        self.max_inventory = max_inv
        self.max_msgs_per_step = max_msgs
        self.soft_cap = (max_inv * SOFT_CAP_PCT) // 100 if max_inv >= 2 else max_inv
        self.session_started = True
        self.frozen = False
        self.inventory = 0
        self.cash = 0
        self.has_seen_step = False
        self.total_fills = 0
        self.reconcile_mismatches = 0
        self.pending_new.clear()
        self.live_orders.clear()
        self.latest_book = None
        _log(
            f"session_start id={self.session_id!r} tick={self.tick} "
            f"max_inventory={self.max_inventory} soft_cap={self.soft_cap} "
            f"max_msgs_per_step={self.max_msgs_per_step}"
        )

    def _handle_ack(self, msg: dict[str, Any]) -> None:
        ack_for = msg.get("for")
        status = msg.get("status")

        if ack_for == "new_order":
            cid = msg.get("client_id")
            if not isinstance(cid, str):
                _log(f"malformed new_order ack missing client_id: {msg!r}")
                return
            pending = self.pending_new.pop(cid, None)
            if status == "accepted":
                order_id = msg.get("order_id")
                if not _is_int(order_id):
                    _log(f"malformed accepted ack missing int order_id: {msg!r}")
                    return
                if pending is None:
                    _log(f"warning: accepted ack for unknown client_id={cid!r} order_id={order_id}")
                    return
                self.live_orders[order_id] = LiveOrder(
                    order_id=order_id,
                    client_id=cid,
                    side=pending.side,
                    price=pending.price,
                    remaining=pending.qty,
                    cancel_pending=False,
                )
            elif status == "rejected":
                reason = msg.get("reason", "unknown")
                _log(f"new_order rejected client_id={cid!r} reason={reason!r}")
            else:
                _log(f"unexpected new_order ack status={status!r}: {msg!r}")
        elif ack_for == "cancel":
            order_id = msg.get("order_id")
            if not _is_int(order_id):
                _log(f"malformed cancel ack missing int order_id: {msg!r}")
                return
            if status == "cancelled":
                self.live_orders.pop(order_id, None)
            elif status == "rejected":
                reason = msg.get("reason", "unknown")
                _log(f"cancel rejected order_id={order_id} reason={reason!r}")
                # Order is no longer resting/owned by us; drop from live tracking.
                if reason in ("already_filled", "already_cancelled", "unknown_order", "not_owner"):
                    self.live_orders.pop(order_id, None)
            else:
                _log(f"unexpected cancel ack status={status!r}: {msg!r}")
        else:
            _log(f"unknown ack target for={ack_for!r}: {msg!r}")

    def _handle_fill(self, msg: dict[str, Any]) -> None:
        order_id = msg.get("order_id")
        side = msg.get("side")
        price = msg.get("price")
        qty = msg.get("qty")
        remaining = msg.get("remaining")

        if (
            not _is_int(order_id)
            or side not in ("buy", "sell")
            or not (_is_int(price) and price >= 1)
            or not (_is_int(qty) and qty >= 1)
            or not (_is_int(remaining) and remaining >= 0)
        ):
            _log(f"malformed fill message ignored: {msg!r}")
            return

        if side == "buy":
            self.inventory += qty
            self.cash -= price * qty
        else:
            self.inventory -= qty
            self.cash += price * qty
        self.total_fills += 1

        live = self.live_orders.get(order_id)
        if live is not None:
            if remaining == 0:
                del self.live_orders[order_id]
            else:
                live.remaining = remaining
        else:
            _log(f"note: fill for untracked order_id={order_id} side={side} qty={qty} remaining={remaining}")

    def _handle_cancelled(self, msg: dict[str, Any]) -> None:
        order_id = msg.get("order_id")
        if _is_int(order_id):
            self.live_orders.pop(order_id, None)
        else:
            _log(f"malformed cancelled message ignored: {msg!r}")

    def _handle_book_update(self, msg: dict[str, Any]) -> None:
        seq = msg.get("seq", -1)
        bids = _parse_levels(msg.get("bids"))
        asks = _parse_levels(msg.get("asks"))
        last_trade = msg.get("last_trade")
        if last_trade is not None and not (_is_int(last_trade) and last_trade >= 1):
            last_trade = None
        self.latest_book = BookSnapshot(
            seq=seq if _is_int(seq) else -1,
            bids=bids,
            asks=asks,
            last_trade=last_trade,
        )

    def _handle_frozen(self, msg: dict[str, Any]) -> None:
        self.frozen = True
        _log(
            f"frozen received reason={msg.get('reason')!r} "
            f"step={msg.get('step')!r}; halting all orders for remainder of session"
        )

    def _decide_and_send_actions(self, step_n: int) -> int:
        """Send at most max_msgs_per_step cancel/new_order messages for this step."""
        if not self.session_started or self.frozen:
            return 0

        msgs_sent = 0
        ref = self._compute_reference_price()

        # When book is completely empty and last_trade is null, send no orders unless
        # an existing resting order could breach max_inventory.
        if ref is None:
            for side in ("buy", "sell"):
                room = (
                    self.max_inventory - self.inventory
                    if side == "buy"
                    else self.max_inventory + self.inventory
                )
                committed = self._committed_qty(side)
                if committed > room:
                    for order in list(self._live_by_side(side)):
                        if msgs_sent >= self.max_msgs_per_step:
                            break
                        if not order.cancel_pending:
                            self._send({"type": "cancel", "order_id": order.order_id})
                            order.cancel_pending = True
                            msgs_sent += 1
            return msgs_sent

        desired_bid, desired_ask = self._desired_quotes(ref)
        desired_by_side: dict[str, tuple[int, int] | None] = {
            "buy": desired_bid,
            "sell": desired_ask,
        }

        # Pass 1: Cancel resting quotes that are disallowed, duplicate, stale, or risk-breaching.
        for side in ("buy", "sell"):
            desired = desired_by_side[side]
            orders = self._live_by_side(side)
            room = (
                self.max_inventory - self.inventory
                if side == "buy"
                else self.max_inventory + self.inventory
            )
            committed = self._committed_qty(side)

            for idx, order in enumerate(orders):
                if msgs_sent >= self.max_msgs_per_step:
                    break
                if order.cancel_pending:
                    continue

                reason: str | None = None
                if committed > room:
                    reason = "inventory_cap"
                elif desired is None:
                    reason = "soft_cap"
                elif idx > 0:
                    reason = "duplicate_side"
                else:
                    target_price, _ = desired
                    if abs(order.price - target_price) >= CANCEL_STALE_TICKS * self.tick:
                        reason = "stale_price"

                if reason is not None:
                    self._send({"type": "cancel", "order_id": order.order_id})
                    order.cancel_pending = True
                    msgs_sent += 1

        # Pass 2: Place new quotes only on sides with zero live and zero pending orders.
        for side in ("buy", "sell"):
            if msgs_sent >= self.max_msgs_per_step:
                break
            if self._live_by_side(side) or self._has_pending_new(side):
                continue

            # Recompute room freshly after any placements in this step.
            desired_bid, desired_ask = self._desired_quotes(ref)
            desired = desired_bid if side == "buy" else desired_ask
            if desired is None:
                continue

            price, qty = desired

            # Final sanity checks: positive tick-aligned int price, positive int qty.
            if not (_is_int(price) and price >= self.tick and price % self.tick == 0):
                continue
            if not (_is_int(qty) and qty >= 1):
                continue

            # Prevent self-trade against any live or pending quote on the opposite side.
            opp_side = "sell" if side == "buy" else "buy"
            opp_prices = [o.price for o in self._live_by_side(opp_side)] + [
                o.price for o in self.pending_new.values() if o.side == opp_side
            ]
            if side == "buy" and opp_prices and price >= min(opp_prices):
                continue
            if side == "sell" and opp_prices and price <= max(opp_prices):
                continue

            # Final hard worst-case inventory check against +/- max_inventory.
            committed = self._committed_qty(side)
            if side == "buy":
                if self.inventory + committed + qty > self.max_inventory:
                    continue
            else:
                if self.inventory - committed - qty < -self.max_inventory:
                    continue

            cid = self._next_client_id()
            self._send(
                {
                    "type": "new_order",
                    "client_id": cid,
                    "side": side,
                    "price": price,
                    "qty": qty,
                }
            )
            self.pending_new[cid] = PendingOrder(
                client_id=cid, side=side, price=price, qty=qty
            )
            msgs_sent += 1

        return msgs_sent

    def _handle_step(self, msg: dict[str, Any]) -> None:
        n = msg.get("n")
        step_inv = msg.get("inventory")
        step_cash = msg.get("cash")

        if not (_is_int(n) and n >= 0):
            _log(f"malformed step missing valid n: {msg!r}")
            return

        if _is_int(step_inv) and _is_int(step_cash):
            if (self.has_seen_step or self.total_fills > 0) and (
                self.inventory != step_inv or self.cash != step_cash
            ):
                self.reconcile_mismatches += 1
                _log(
                    f"reconcile step={n}: internal(inv={self.inventory},cash={self.cash}) "
                    f"!= authoritative(inv={step_inv},cash={step_cash}); trusting step"
                )
            self.inventory = step_inv
            self.cash = step_cash
            self.has_seen_step = True
        else:
            _log(f"warning: step={n} has non-int inventory/cash: {msg!r}")

        try:
            self._decide_and_send_actions(n)
        except Exception as exc:  # Defensive: never skip end_step on logic errors.
            _log(f"error deciding actions on step={n}: {type(exc).__name__}: {exc}")
        finally:
            self._send({"type": "end_step", "n": n})
            self.steps_answered += 1

    def run(self) -> int:
        """Process inbound JSON-Lines until session_end or connection EOF."""
        reader = self.sock.makefile("rb")
        try:
            for raw_line in reader:
                if not raw_line.strip():
                    continue
                try:
                    text = raw_line.decode("utf-8")
                    msg = json.loads(text)
                except (UnicodeDecodeError, json.JSONDecodeError) as exc:
                    _log(f"ignoring malformed line ({type(exc).__name__})")
                    continue

                if not isinstance(msg, dict):
                    _log("ignoring non-object JSON line")
                    continue

                msg_type = msg.get("type")
                if msg_type == "session_start":
                    self._handle_session_start(msg)
                elif msg_type == "ack":
                    self._handle_ack(msg)
                elif msg_type == "fill":
                    self._handle_fill(msg)
                elif msg_type == "cancelled":
                    self._handle_cancelled(msg)
                elif msg_type == "book_update":
                    self._handle_book_update(msg)
                elif msg_type == "step":
                    self._handle_step(msg)
                elif msg_type == "frozen":
                    self._handle_frozen(msg)
                elif msg_type == "error":
                    _log(f"server error message: reason={msg.get('reason')!r}")
                elif msg_type == "session_end":
                    _log(
                        f"session_end pnl={msg.get('pnl')} inventory={msg.get('inventory')} "
                        f"penalty={msg.get('penalty')} steps={self.steps_answered} "
                        f"fills={self.total_fills} reconcile_mismatches={self.reconcile_mismatches}"
                    )
                    return 0
                else:
                    _log(f"ignoring unknown message type={msg_type!r}")
        finally:
            reader.close()

        _log(
            f"connection closed by peer before session_end "
            f"(steps={self.steps_answered} fills={self.total_fills})"
        )
        return 0


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Contract 2 v1 conservative market-making bot (Singularity Part 6)."
    )
    parser.add_argument("--host", required=True, help="Simulator host address.")
    parser.add_argument("--port", type=int, required=True, help="Simulator TCP port.")
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    if args.port < 1 or args.port > 65535:
        _log(f"invalid port: {args.port} (must be 1-65535)")
        return 2

    try:
        with socket.create_connection((args.host, args.port)) as connection:
            connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            bot = MarketMakingBot(connection)
            return bot.run()
    except OSError as exc:
        _log(f"connection error ({args.host}:{args.port}): {exc}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
