"""Loopback integration tests for the actual relay and actual WebSocket clients."""

import asyncio
import base64
import unittest

from websockets.asyncio.client import connect
from websockets.exceptions import ConnectionClosed, InvalidStatus

from relay import Relay


def packet(value):
    return "DATA " + base64.b64encode(value).decode("ascii")


class RelayTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.relay = Relay()
        server = await self.enterAsyncContext(self.relay.listen(0))
        self.url = f"ws://127.0.0.1:{server.sockets[0].getsockname()[1]}/coop"

    async def client(self):
        return await self.enterAsyncContext(connect(self.url, proxy=None, close_timeout=1))

    async def receive(self, ws):
        return await asyncio.wait_for(ws.recv(), 2)

    async def expect(self, ws, message, response):
        await ws.send(message)
        self.assertEqual(await self.receive(ws), response)

    async def host(self):
        host = await self.client()
        await host.send("HOST")
        hosted = await self.receive(host)
        self.assertRegex(hosted, r"^HOSTED [1-9][0-9]{5}$")
        return host, hosted[7:]

    async def pair(self):
        host, key = await self.host()
        await self.expect(host, "OPEN", "OPENED")
        guest = await self.client()
        await self.expect(guest, "JOIN " + key, "PAIRED")
        self.assertEqual(await self.receive(host), "PAIRED")
        return host, guest

    async def test_private_and_hidden_rooms_refuse_known_ids(self):
        host, key = await self.host()
        guest = await self.client()
        await self.expect(guest, "LIST", "ROOMS")
        await self.expect(guest, "JOIN " + key, "ERROR Room unavailable")
        await self.expect(host, "OPEN", "OPENED")
        await self.expect(guest, "LIST", "ROOMS " + key)
        await self.expect(host, "HIDE", "HIDDEN")
        await self.expect(guest, "LIST", "ROOMS")
        await self.expect(guest, "JOIN " + key, "ERROR Room unavailable")
        await self.expect(host, "OPEN", "OPENED")
        await host.close()
        await self.expect(guest, "LIST", "ROOMS")

    async def test_only_one_guest_can_claim_a_room(self):
        host, key = await self.host()
        await self.expect(host, "OPEN", "OPENED")
        guests = [await self.client(), await self.client()]
        await asyncio.gather(*(guest.send("JOIN " + key) for guest in guests))
        replies = await asyncio.gather(*(self.receive(guest) for guest in guests))
        self.assertCountEqual(replies, ["PAIRED", "ERROR Room unavailable"])
        self.assertEqual(await self.receive(host), "PAIRED")
        loser = guests[replies.index("ERROR Room unavailable")]
        await self.expect(loser, "LIST", "ROOMS")
        await host.close()
        with self.assertRaises(ConnectionClosed):
            await self.receive(guests[replies.index("PAIRED")])

    async def test_exact_frames_in_both_directions_and_guest_disconnect(self):
        host, guest = await self.pair()
        frame = packet(bytes(range(256)) * 32)
        await host.send(frame)
        self.assertEqual(await self.receive(guest), frame)
        await guest.send(packet(b"\0"))
        self.assertEqual(await self.receive(host), packet(b"\0"))
        await guest.close()
        with self.assertRaises(ConnectionClosed):
            await self.receive(host)

    async def test_reject_bad_frames_and_oversize_payloads(self):
        ws = await self.client()
        await self.expect(ws, packet(b"premature"), "ERROR Invalid lobby command")
        for frame in (b"DATA dA==", "DATA $$$", packet(bytes(8193)), "LIST", "DATA "):
            host, guest = await self.pair()
            await guest.send(frame)
            self.assertTrue((await self.receive(guest)).startswith("ERROR "))
            with self.assertRaises(ConnectionClosed):
                await self.receive(host)

    async def test_sender_budget_and_lobby_expiration(self):
        self.relay.bytes_per_second = 8
        host, guest = await self.pair()
        await guest.send(packet(bytes(8)))
        self.assertEqual(await self.receive(host), packet(bytes(8)))
        await self.expect(guest, packet(b"a"), "ERROR Data limit exceeded")
        self.relay.lobby_seconds = .1
        waiting, key = await self.host()
        await self.expect(waiting, "OPEN", "OPENED")
        self.assertEqual(await self.receive(waiting), "ERROR Session expired")
        await self.expect(await self.client(), "JOIN " + key, "ERROR Room unavailable")

    async def test_path(self):
        with self.assertRaises(InvalidStatus) as request:
            async with connect(self.url + "/extra", proxy=None):
                self.fail("unexpected upgrade")
        self.assertEqual(request.exception.response.status_code, 404)


if __name__ == "__main__":
    unittest.main()
