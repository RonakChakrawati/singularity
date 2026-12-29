#!/usr/bin/env python3
"""Black-box Contract 2 v1 smoke test for the local TCP engine.

Usage: python3 cpp/tests/tcp_integration.py <path-to-engine-binary>
Covers: 4 simultaneous connections, split packet framing, ack/fill ordering,
book_update broadcast with seq, disconnect persistence, cancel ownership,
malformed + oversized lines, reset.
"""

import json
import socket
import subprocess
import sys
import time


class Reader:
    def __init__(self, sock):
        self.sock = sock
        self.buffer = b""

    def lines(self, count):
        self.sock.settimeout(3)
        while self.buffer.count(b"\n") < count:
            chunk = self.sock.recv(8192)
            if not chunk:
                raise AssertionError("engine closed connection unexpectedly")
            self.buffer += chunk
        result = []
        for _ in range(count):
            raw, self.buffer = self.buffer.split(b"\n", 1)
            result.append(json.loads(raw))
        return result


def send(sock, obj):
    sock.sendall((json.dumps(obj) + "\n").encode())


def free_port():
    """Ask the OS for an ephemeral port (avoids fixed-port collisions and
    Windows Hyper-V excluded ranges). Small race before the engine binds,
    acceptable for a local smoke test."""
    probe = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    try:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]
    finally:
        probe.close()


def main():
    executable = sys.argv[1]
    port = free_port()
    # stderr to DEVNULL: piping it and reading after terminate() can deadlock
    # or raise on Windows (TerminateProcess has no SIGTERM semantics). Engine
    # diagnostics are not asserted by this test.
    server = subprocess.Popen([executable, "--port", str(port)],
                              stdout=subprocess.DEVNULL,
                              stderr=subprocess.DEVNULL)
    sockets = []
    readers = []
    try:
        deadline = time.time() + 3
        while time.time() < deadline:
            try:
                sockets.append(socket.create_connection(("127.0.0.1", port), .2))
                break
            except OSError:
                time.sleep(.05)
        if not sockets:
            raise AssertionError("engine did not listen")
        for _ in range(3):
            sockets.append(socket.create_connection(("127.0.0.1", port), 1))
        readers = [Reader(sock) for sock in sockets]

        # Resting ask from client 0; split across two packets to test framing.
        ask = json.dumps({"type": "new_order", "client_id": "alice-1",
                          "side": "sell", "price": 100, "qty": 5}) + "\n"
        sockets[0].sendall(ask[:17].encode())
        time.sleep(.02)
        sockets[0].sendall(ask[17:].encode())
        ack = readers[0].lines(2)
        assert [m["type"] for m in ack] == ["ack", "book_update"], ack
        assert ack[0]["status"] == "accepted" and ack[0]["order_id"] == 1, ack[0]
        assert ack[1]["seq"] == 1 and ack[1]["asks"] == [[100, 5]], ack[1]
        assert ack[1]["last_trade"] is None, ack[1]
        for reader in readers[1:]:
            update = reader.lines(1)
            assert update[0]["seq"] == 1, update

        # Crossing buy from client 1: ack, own fill, book_update to sender;
        # resting party gets its fill + book_update; bystanders book_update.
        send(sockets[1], {"type": "new_order", "client_id": "bob-1",
                          "side": "buy", "price": 101, "qty": 3})
        response = readers[1].lines(3)
        assert [m["type"] for m in response] == ["ack", "fill", "book_update"], response
        assert response[0]["order_id"] == 2, response[0]
        assert response[1]["order_id"] == 2 and response[1]["side"] == "buy", response[1]
        assert response[1]["price"] == 100 and response[1]["qty"] == 3, response[1]
        assert response[1]["remaining"] == 0, response[1]
        assert response[2]["seq"] == 2 and response[2]["last_trade"] == 100, response[2]
        assert response[2]["asks"] == [[100, 2]], response[2]
        resting = readers[0].lines(2)
        assert [m["type"] for m in resting] == ["fill", "book_update"], resting
        assert resting[0]["order_id"] == 1 and resting[0]["side"] == "sell", resting[0]
        assert resting[0]["trade_id"] == response[1]["trade_id"], (resting[0], response[1])
        assert resting[0]["remaining"] == 2, resting[0]
        readers[2].lines(1)
        readers[3].lines(1)

        # Disconnect persistence: client 0 leaves; its ask still rests and
        # another client's cancel is rejected as not_owner.
        sockets[0].close()
        sockets[0] = None
        time.sleep(.05)
        send(sockets[2], {"type": "cancel", "order_id": 1})
        denied = readers[2].lines(2)
        assert denied[0]["type"] == "ack" and denied[0]["status"] == "rejected", denied
        assert denied[0]["reason"] == "not_owner", denied[0]
        assert denied[1]["type"] == "book_update" and denied[1]["asks"] == [[100, 2]], denied[1]
        readers[1].lines(1)
        readers[3].lines(1)

        # Owner reconnects (new connection, same client_id string) and cancels.
        reconnected = socket.create_connection(("127.0.0.1", port), 1)
        sockets[0] = reconnected
        readers[0] = Reader(reconnected)
        send(reconnected, {"type": "cancel", "order_id": 1})
        # Owner ids are per-connection in v1 clients; the reconnecting
        # connection has owner 0 until it places an order, so this cancel is
        # not_owner. Place+cancel own order to prove reconnect works.
        reconnected_reply = readers[0].lines(2)
        assert reconnected_reply[0]["reason"] == "not_owner", reconnected_reply
        send(reconnected, {"type": "new_order", "client_id": "alice-9",
                           "side": "buy", "price": 99, "qty": 1})
        own = readers[0].lines(2)
        assert own[0]["status"] == "accepted", own
        own_order_id = own[0]["order_id"]
        send(reconnected, {"type": "cancel", "order_id": own_order_id})
        cancelled = readers[0].lines(2)
        assert cancelled[0]["status"] == "cancelled", cancelled
        assert cancelled[0]["remaining"] == 1, cancelled
        for idx in (1, 2, 3):
            # Three book_updates were pending per bystander: seq 4 (reconnect
            # cancel), seq 5 (reconnect new_order), seq 6 (reconnect cancel).
            readers[idx].lines(3)

        # Malformed + oversized lines: error to sender, book_update to all.
        sockets[2].sendall(b"not json\n")
        err = readers[2].lines(2)
        assert err[0] == {"type": "error", "reason": "malformed"}, err
        assert err[1]["type"] == "book_update", err
        readers[1].lines(1)
        readers[0].lines(1)
        readers[3].lines(1)

        sockets[2].sendall(b"x" * 5000 + b"\n")
        err = readers[2].lines(2)
        assert err[0] == {"type": "error", "reason": "malformed"}, err
        readers[1].lines(1)
        readers[0].lines(1)
        readers[3].lines(1)

        # Portal regressions (ME-27/28): an oversized line split across
        # packets must produce NO reply until its newline, then exactly one
        # error + book_update; the connection stays usable afterwards.
        sockets[2].sendall(b"x" * 3000)
        time.sleep(.1)
        # No reply may arrive before the newline completes the line.
        sockets[2].settimeout(.3)
        try:
            extra = sockets[2].recv(8192)
            raise AssertionError(f"reply before oversized newline: {extra!r}")
        except (TimeoutError, socket.timeout):
            pass
        finally:
            sockets[2].settimeout(3)
        sockets[2].sendall(b"x" * 1100 + b"\n")
        err = readers[2].lines(2)
        assert err[0] == {"type": "error", "reason": "malformed"}, err
        assert err[1]["type"] == "book_update", err
        readers[1].lines(1)
        readers[0].lines(1)
        readers[3].lines(1)
        # Exactly-4096 line (4095 content + newline), split across packets.
        base = {"type": "new_order", "client_id": "edge-4096", "side": "buy",
                "price": 100, "qty": 1, "pad": ""}
        raw = json.dumps(base).encode()
        base["pad"] = "x" * (4095 - len(raw))
        raw = json.dumps(base).encode()
        assert len(raw) == 4095
        sockets[2].sendall(raw[:3000]); time.sleep(.05); sockets[2].sendall(raw[3000:] + b"\n")
        # Buys at 100 cross the resting ask (2 left from earlier steps), so
        # expect ack + fill + book_update to the sender. The resting party
        # is the long-disconnected client 0, so no other client sees a fill;
        # bystanders each get only the book_update.
        edge = readers[2].lines(3)
        assert edge[0]["status"] == "accepted", edge
        assert edge[1]["type"] == "fill" and edge[1]["price"] == 100, edge
        assert edge[2]["type"] == "book_update", edge
        readers[1].lines(1)
        readers[0].lines(1)
        readers[3].lines(1)

        # ME-08 round 2: integer-but-never-issued cancels (negative/huge)
        # are rejected unknown_order with a book_update, never malformed,
        # and the connection stays usable.
        for oid in (-5, 0, 2147483648, 9999999999):
            sockets[2].sendall(
                (json.dumps({"type": "cancel", "order_id": oid}) + "\n").encode())
            reply = readers[2].lines(2)
            assert reply[0]["status"] == "rejected", (oid, reply)
            assert reply[0]["reason"] == "unknown_order", (oid, reply)
            assert reply[1]["type"] == "book_update", (oid, reply)
            readers[1].lines(1)
            readers[0].lines(1)
            readers[3].lines(1)

        # ME-28 round 3: client_id length counts CHARACTERS (32 multibyte
        # chars = 64 bytes must be accepted); invalid UTF-8 is malformed.
        mb32 = {"type": "new_order", "client_id": "é" * 32,
                "side": "buy", "price": 100, "qty": 1}
        sockets[2].sendall((json.dumps(mb32, ensure_ascii=False) + "\n").encode("utf-8"))
        mb = readers[2].lines(3)
        # mb32 buy @100 crosses the last resting ask unit, so the sender gets
        # ack + fill + book_update; bystanders get only the book_update.
        assert mb[0]["status"] == "accepted", mb
        assert mb[0]["client_id"] == "é" * 32, mb[0]
        assert mb[1]["type"] == "fill" and mb[1]["price"] == 100, mb
        assert mb[2]["type"] == "book_update", mb
        readers[1].lines(1)
        readers[0].lines(1)
        readers[3].lines(1)
        sockets[2].sendall(b'{"type":"new_order","client_id":"bad\xffid","side":"buy","price":100,"qty":1}\n')
        badu = readers[2].lines(2)
        assert badu[0] == {"type": "error", "reason": "malformed"}, badu
        assert badu[1]["type"] == "book_update", badu
        readers[1].lines(1)
        readers[0].lines(1)
        readers[3].lines(1)

        # ME-27 round 4: \u escapes decode to real UTF-8 in echoes;
        # duplicate keys keep the last value; bad numbers are malformed.
        sockets[2].sendall(rb'{"type":"new_order","client_id":"caf\u00e9-9","side":"buy","price":100,"qty":1}' + b"\n")
        esc = readers[2].lines(2)
        assert esc[0]["status"] == "accepted" and esc[0]["client_id"] == "café-9", esc
        assert esc[1]["type"] == "book_update", esc
        readers[1].lines(1); readers[0].lines(1); readers[3].lines(1)
        sockets[2].sendall(b'{"type":"cancel","type":"new_order","client_id":"dupk9","side":"buy","price":100,"qty":1}\n')
        dup = readers[2].lines(2)
        assert dup[0]["for"] == "new_order" and dup[0]["status"] == "accepted", dup
        readers[1].lines(1); readers[0].lines(1); readers[3].lines(1)
        sockets[2].sendall(b'{"type":"new_order","client_id":"lead0","side":"buy","qty":01,"price":100}\n')
        ln = readers[2].lines(2)
        assert ln[0] == {"type": "error", "reason": "malformed"}, ln
        readers[1].lines(1); readers[0].lines(1); readers[3].lines(1)
        sockets[2].sendall(b'{"type":"new_order","client_id":"otint","side":"buy","qty":1,"price":100,"order_type":5}\n')
        ot = readers[2].lines(2)
        assert ot[0] == {"type": "error", "reason": "malformed"}, ot
        readers[1].lines(1); readers[0].lines(1); readers[3].lines(1)

        # Reset: book_update seq 0 to everyone, book cleared.
        sockets[2].sendall(b'{"type":"reset"}\n')
        for idx in (0, 1, 2, 3):
            update = readers[idx].lines(1)
            assert update[0]["seq"] == 0, update
            assert update[0]["bids"] == [] and update[0]["asks"] == [], update
            assert update[0]["last_trade"] is None, update
        print("TCP integration passed")
        return 0
    finally:
        for sock in sockets:
            if sock is not None:
                sock.close()
        server.terminate()
        try:
            server.wait(timeout=2)
        except subprocess.TimeoutExpired:
            server.kill()
            server.wait(timeout=2)


if __name__ == "__main__":
    raise SystemExit(main())
