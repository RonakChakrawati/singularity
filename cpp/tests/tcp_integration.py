#!/usr/bin/env python3
"""Small black-box Contract 2 smoke test for the local TCP engine."""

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
            self.buffer += self.sock.recv(8192)
        result = []
        for _ in range(count):
            raw, self.buffer = self.buffer.split(b"\n", 1)
            result.append(json.loads(raw))
        return result


def main():
    executable = sys.argv[1]
    port = 19126
    server = subprocess.Popen([executable, "--port", str(port)],
                              stdout=subprocess.DEVNULL,
                              stderr=subprocess.PIPE,
                              text=True)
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

        for index, sock in enumerate(sockets):
            sock.sendall((json.dumps({"type": "connect", "client_id": index + 1}) + "\n").encode())
            assert readers[index].lines(1)[0]["sequence"] == index + 1

        ask = json.dumps({"type": "new_order", "client_id": 1, "order_id": 100,
                          "side": "SELL", "price_ticks": 100, "quantity": 5}) + "\n"
        sockets[0].sendall(ask[:17].encode())
        time.sleep(.02)
        sockets[0].sendall(ask[17:].encode())
        assert [item["type"] for item in readers[0].lines(2)] == ["ack", "book_update"]
        for reader in readers[1:]:
            reader.lines(1)

        buy = json.dumps({"type": "new_order", "client_id": 2, "order_id": 200,
                          "side": "BUY", "price_ticks": 101, "quantity": 3}) + "\n"
        sockets[1].sendall(buy.encode())
        response = readers[1].lines(3)
        assert [item["type"] for item in response] == ["ack", "fill", "book_update"]
        assert response[1]["price_ticks"] == 100
        assert [item["type"] for item in readers[0].lines(2)] == ["fill", "book_update"]
        readers[2].lines(1)
        readers[3].lines(1)

        sockets[0].close()
        sockets[0] = None
        time.sleep(.05)
        sockets[2].sendall((json.dumps({"type": "cancel", "client_id": 3,
                                        "order_id": 100}) + "\n").encode())
        denied = readers[2].lines(2)
        assert denied[0]["type"] == "reject"
        assert denied[0]["reason"] == "ORDER_NOT_ACTIVE"
        readers[1].lines(1)
        readers[3].lines(1)

        reconnected = socket.create_connection(("127.0.0.1", port), 1)
        sockets[0] = reconnected
        readers[0] = Reader(reconnected)
        reconnected.sendall((json.dumps({"type": "connect", "client_id": 1}) + "\n").encode())
        assert readers[0].lines(1)[0]["type"] == "ack"
        reconnected.sendall((json.dumps({"type": "cancel", "client_id": 1,
                                         "order_id": 100}) + "\n").encode())
        assert readers[0].lines(2)[0]["status"] == "CANCELLED"
        readers[1].lines(1)
        readers[2].lines(1)
        readers[3].lines(1)

        sockets[2].sendall(b"not json\n")
        assert readers[2].lines(1)[0]["reason"] == "MALFORMED_JSON"
        sockets[2].sendall(b"x" * 5000 + b"\n")
        assert readers[2].lines(1)[0]["reason"] == "MALFORMED_JSON"

        sockets[2].sendall(b'{"type":"reset"}\n')
        assert readers[2].lines(1)[0]["sequence"] == 0
        assert readers[1].lines(1)[0]["sequence"] == 0
        assert readers[3].lines(1)[0]["sequence"] == 0
        print("TCP integration passed")
    finally:
        for sock in sockets:
            if sock is not None:
                sock.close()
        server.terminate()
        try:
            server.wait(timeout=2)
        except subprocess.TimeoutExpired:
            server.kill()
        if server.returncode not in (0, -15):
            sys.stderr.write(server.stderr.read())
            return server.returncode
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
