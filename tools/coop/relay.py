"""Two-player Eldenreach room directory and WebSocket relay. One event loop, no storage."""

import argparse
import asyncio
import base64
import binascii
import re
import secrets
from collections import deque
from dataclasses import dataclass
from time import monotonic

from websockets.asyncio.server import ServerConnection, serve
from websockets.exceptions import ConnectionClosed


@dataclass(slots=True, eq=False)
class Client:
    ws: ServerConnection
    deadline: float
    room: str = ""
    listed: bool = False
    peer: "Client | None" = None


class Relay:
    def __init__(self, lobby_seconds=600, idle_seconds=60, bytes_per_second=100 * 1024):
        self.lobby_seconds = lobby_seconds
        self.idle_seconds = idle_seconds
        self.bytes_per_second = bytes_per_second
        self.rooms: dict[str, Client] = {}
        self.connections = 0

    async def lobby(self, client, message):
        if message == "LIST":
            rooms = [key for key, host in self.rooms.items() if host.listed]
            return await client.ws.send(" ".join(["ROOMS", *rooms]))
        if message == "HOST" and not client.room:
            if len(self.rooms) >= 64:
                return await client.ws.send("ERROR Directory full")
            while True:
                key = str(100000 + secrets.randbelow(900000))
                if key not in self.rooms:
                    break
            client.room = key
            client.deadline = monotonic() + self.lobby_seconds
            self.rooms[key] = client
            return await client.ws.send("HOSTED " + key)
        if message in ("OPEN", "HIDE") and client.room:
            client.listed = message == "OPEN"
            return await client.ws.send("OPENED" if client.listed else "HIDDEN")
        if not client.room and re.fullmatch(r"JOIN [0-9]{6}", message):
            key = message[5:]
            host = self.rooms.get(key)
            if not host or not host.listed or host.deadline <= monotonic():
                return await client.ws.send("ERROR Room unavailable")
            # No await until the claim is final. A simultaneous second JOIN
            # cannot see this room. A paired host never re-enters the lobby.
            del self.rooms[key]
            host.room, host.listed = "", False
            host.peer, client.peer = client, host
            host.deadline = client.deadline = monotonic() + self.idle_seconds
            await client.ws.send("PAIRED")
            return await host.ws.send("PAIRED")
        await client.ws.send("ERROR Invalid lobby command")

    async def handle(self, ws):
        if self.connections >= 128:
            await ws.send("ERROR Relay full")
            return
        self.connections += 1
        client = Client(ws, monotonic() + self.idle_seconds)
        recent = deque()
        total = 0
        try:
            while True:
                remaining = client.deadline - monotonic()
                if remaining <= 0:
                    await ws.send("ERROR Session expired")
                    return
                # A waiting host can become paired during recv. Recheck its
                # deadline on a timeout instead of expiring the new session.
                try:
                    msg = await asyncio.wait_for(ws.recv(), min(remaining, self.idle_seconds))
                except TimeoutError:
                    continue
                if not isinstance(msg, str):
                    await ws.send("ERROR Text frames only")
                    return
                now = monotonic()
                while recent and recent[0][0] <= now - 1:
                    total -= recent.popleft()[1]
                if len(recent) >= (120 if client.peer else 12):
                    await ws.send("ERROR Too many frames")
                    return
                if not client.peer:
                    recent.append((now, 0))
                    await self.lobby(client, msg)
                    continue
                if not msg.startswith("DATA ") or len(msg) == 5:
                    await ws.send("ERROR Expected DATA")
                    return
                try:
                    size = len(base64.b64decode(msg[5:], validate=True))
                except (binascii.Error, ValueError):
                    await ws.send("ERROR Invalid Base64")
                    return
                if not 1 <= size <= 8192 or total + size > self.bytes_per_second:
                    await ws.send("ERROR Data limit exceeded")
                    return
                recent.append((now, size))
                total += size
                client.deadline = now + self.idle_seconds
                await client.peer.ws.send(msg)
        except ConnectionClosed:
            pass
        finally:
            self.connections -= 1
            if client.room:
                self.rooms.pop(client.room, None)
            if client.peer:
                await client.peer.ws.close(1000, "Partner left")

    def listen(self, port):
        def check_path(ws, request):
            if request.path != "/coop":
                return ws.respond(404, "Not found\n")

        return serve(self.handle, "127.0.0.1", port, process_request=check_path,
                     compression=None, max_size=12288, max_queue=8, write_limit=16384,
                     open_timeout=5, close_timeout=2, ping_interval=20, ping_timeout=20)


async def run(port):
    async with Relay().listen(port) as server:
        await server.serve_forever()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8765)
    asyncio.run(run(parser.parse_args().port))
