# Eldenreach co-op relay

One Python process lists open two-player rooms and forwards gameplay packets between two phones. The host phone runs the world. Nearby LAN play works independently of this server.

## Local test

Run these commands from the repository root with Python 3.11 or newer, preferably in a virtual environment.

```sh
python3 -m pip install -r tools/coop/requirements.txt
python3 -B -m unittest discover -s tools/coop -p 'test_relay.py' -v
python3 tools/coop/relay.py --port 8765
```

The server listens only at `ws://127.0.0.1:8765/coop`. The tests create a separate, temporary loopback listener. Restarting the process drops connections and clears all listings. Run exactly one worker because the room table lives in memory.

## Internet hosting

For internet play, run the relay under a service manager on a host you control. Put a TLS reverse proxy on the same machine. For example, a Caddyfile for a hostname that points to that server could contain the following block.

```caddyfile
play.example.org {
    reverse_proxy /coop 127.0.0.1:8765
}
```

Replace the example hostname, arrange a valid certificate and direct both clients to the same `wss://play.example.org/coop` address. Allow WebSocket upgrades, preserve the path, and set proxy idle timeouts above 60 seconds. Keep port 8765 private. Apply connection and request limits at the edge before allowing public access.

**An open room accepts the first person who joins.** Room numbers identify listings. They provide no authentication. Anyone who can reach the relay can list open rooms. Use a private network or restrict access at the proxy for a friends-only service. The relay can read gameplay traffic. It keeps no persistent player data.

## Protocol

Send one command per WebSocket text message. Room IDs are six decimal digits. An `ERROR` response includes a short reason.

| Client message | Effect or reply |
| --- | --- |
| `LIST` | `ROOMS` followed by space-separated open IDs, or just `ROOMS` when empty |
| `HOST` | `HOSTED 123456` reserves a room. Joining is disabled initially |
| `OPEN` | `OPENED` lists the room and permits joins |
| `HIDE` | `HIDDEN` removes it. Even a guest who knows the ID cannot join |
| `JOIN 123456` | The relay removes the listing immediately and sends `PAIRED` to both phones |
| `DATA <base64>` | After pairing, the other phone receives the identical text message |

Sending invalid data or exceeding a limit ends the session. Disconnecting either phone closes both sockets. Start a fresh room to play again.

The relay permits 128 sockets, 64 waiting rooms and 12 lobby commands per second per client. Browsers have 60 seconds to host or join. Hosts can wait 10 minutes. Once paired, each client must send data at least once per minute. Each direction allows up to 120 messages and 100 KiB of decoded data per second, with 1–8192 decoded bytes per packet. The WebSocket message limit is 12 KiB.

## Android build and play test

The optional Internet tab reads the `Relay` key under `[Eldenreach.Coop]` in `unreal/Config/DefaultGame.ini`. Use the same deployed `wss://` endpoint ending in `/coop` for both installations and rebuild. Leaving the setting blank keeps online connections disabled. The Android build does not deploy a server.

1. Install the same APK on two phones. Use a private Wi-Fi network with communication between devices enabled. Select **Solo** on one phone and confirm the game stays out of the other phone’s **Co-op → Join game** list.
2. Use **Co-op → Host game** at startup or **Bag → Co-op** during play. The host starts private. On a trusted network, use **IP + code** to join directly. The six-digit code helps prevent accidental connections. Nearby traffic is unencrypted. A routed private VPN can use a reachable private IP even where broadcasts do not cross subnets.
3. For an open game, check **Looking for a partner**. Confirm the nearby list shows the host alias. Uncheck it and verify the listing expires within three seconds and a previously issued join ticket no longer works. Check it again and use **Play while waiting**. Local hosting waits for up to five minutes.
4. Tap **Join** on the second phone. Confirm the room disappears and another player cannot join. Check positions, the partner marker, independent controls, combat against the same enemy, quest collection and opening a passage.
5. Use the bag to leave. Confirm the host continues solo and the visitor returns to startup with the original solo save. Test again after backgrounding each phone. The host uses the usual save restrictions, including dry ground.
6. Check the gold menu edges on folded and unfolded screens. Confirm both sticks, jump, spell, attack, skill and the quick bar keep their existing appearance. Hold the map for four seconds and confirm that the gold outline stays clear of the map labels.

7. Install the same ship-enabled build on both devices. The gameplay and discovery protocols now use version 2. On the mainland pier, the host boards the black-sailed flagship. The guest joins the gun station automatically when free. Test joining while the host is already at sea. The host steers with the left stick and docks with Interact. Each player can orbit the camera independently.
8. On the guest phone, try Fire Left and Fire Right. Each side reloads independently. Switch from Quick Fire to Manual. Tap a bank to load, swipe up on the same bank to ram the shot, then hold for 0.6 seconds to light the fuse. Release early and make sure the shot stays loaded. Confirm the same volley on both phones and that only the host resolves patrol hits.
9. Dock and check both heroes land on the pier. Sail again and disconnect the guest. The host should regain both cannon banks and keep steering. Verify the guest's solo adventure remains intact.

Shared state includes adventurers, enemy poses and health, the fleet, the field clock, campaign quest progress, breaches and prison doors. Equipment and consumables are individual. Card and dice tables, merchant transactions and ambient townspeople remain local. Guest progress in the shared world lasts for that session.
