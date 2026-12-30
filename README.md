# Stickagotchi
A small creature on a pixel island, for the M5StickC Plus2. It gets hungry, tired, bored and lonely, never dies, and lives under your town's sky. It has a home that gets better as it grows, a voice, a boat and a fishing rod. It grows up into what you two did together. It goes to school, makes friends, throws parties, has hobbies and flies a plane. It visits eight cities, falls in love, marries and has children. When it is old they leave for space, and there is a new egg.

| Do | Get |
|---|---|
| A or B | Tools. B picks: apple, hand, ball. A uses it |
| C, the bottom button | Things to do together: house, boat, dance, fish, school, party, date, hobbies, plane, city trip. Only what it can do now. C picks, A does it |
| A when the bobber dips | Lands the fish. B or C stops |
| Tilt in the plane | Up and down. Catch the stars. B lands |
| B or C at sea, when it asks | The place at the top, or at the bottom |
| A in a city, by day | He takes a photo. It is on his postcard |
| Hold C 1 s, let go | Screen off. Holding it 6 s cuts the power |
| Hold A 3 s | Setup: Wi-Fi, town, brightness, sleep, sound |
| Hold B 3 s | Set the clock: B changes, A next |
| Hold A+B 3 s | Calls the ship. A again and he leaves for space, then a new egg. B and he stays |
| Shake | Apples fall |

On the egg screen: B picks, A hatches.

## Setup
Hold A. Scan the first code to join the stick, the second to open the page. Without a camera the network is `Stickagotchi`, the password is on the screen, the page is http://172.29.71.1. Your Wi-Fi must be 2.4 GHz.

The Wi-Fi password is stored unencrypted on the stick. The page never shows it again.

## Claude
He keeps the Claude desktop app company: sits at a laptop while it works, puts up a sign when it waits for you. On USB only.

1. Setup page: Claude on your computer, On.
2. Claude app: Help, Troubleshooting, Enable Developer Mode. Then Developer, Open Hardware Buddy, Connect.
3. Type the code the stick shows.

## Build
- Test: `test/run.sh`
- Preview on the Mac: `sim/run.sh` (writes `sim/out/*.png`)
- Setup page on the Mac: `python3 sim/page.py`, then http://localhost:8765
- Build: `. ~/esp/esp-idf-v6.1.1/export.sh && idf.py set-target esp32 && idf.py build`
- Flash: `idf.py -p <port> -b 460800 flash`. Never erase: the pet and the Wi-Fi live in NVS.
- Once per clone: `git config core.hooksPath .githooks`

Weather and town search: [Open-Meteo](https://open-meteo.com), CC BY 4.0.
