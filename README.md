# EarWorm

## Project Overview
EarWorm is an ESP32-S3 portable media player (built with PlatformIO and Arduino) that syncs with a Navidrome server via the Subsonic API. The device is designed around a lean-back interaction model: press play and music runs indefinitely, with a rotary encoder for volume and genre filtering, local MicroSD storage, wired I2S DAC audio output, and an IPS display for album art and track information.

**Planned Features**
* Navidrome/Subsonic sync over WiFi
* Local music storage on MicroSD for offline playback
* High-quality wired audio output (via 3.5mm jack / I2S DAC)
* 2.8" IPS display for album art and track information (title, album, artist, duration)
* Deep-sleep mode for extended standby
* Built-in battery charging via USB-C
* Three playback modes:
  * Shuffle all tracks
  * Shuffle genre-specific tracks
  * Single track repeat

### Current Implementation Status
| Area | Status | Notes |
|---|---|---|
| Audio playback (`audio_player`) | In progress | MP3 streaming via `BackgroundAudio` + `ESP32I2SAudio`, pause/resume, next/prev, repeat single |
| Playlist & SD (`playlist_manager`) | In progress | Mounts SD card, parses `/library.json` into PSRAM (up to 1,200 tracks), shuffles & filters by genre |
| Subsonic API (`subsonic`) | In progress | Token+salt MD5 auth (`/rest/ping`), `get_albums`, `get_songs`, track & cover downloads |
| WiFi & Sync (`sync`) | In progress | WiFi connection helper; sync orchestration (`_full_sync`, `_incremental_sync`, `_reconciliation_sync`) stubbed with `TODO`s |
| Credentials (`credentials`) | Implemented | Reads WiFi/Navidrome config from NVS (`"earworm"` namespace); provisioning template in `src/credentials_writer.cpp` |
| Display (`ui.cpp`) | Stub | Empty file; basic `TFT_eSPI` test code currently commented in `src/main.cpp` |
| Rotary encoder (`encoder.cpp`) | Stub | Empty file |
| Power & sleep (`power.cpp`) | Stub | Empty file |

---

## Hardware Components

| Component | Product # | Cost | Notes |
|---|---|---|---|
| Adafruit ESP32-S3 Feather | 5400 | $12.50 | Uses PSRAM (`qio_qspi`) for playlist storage |
| 2.8" TFT Display | 1770 | $29.95 | Driven via `TFT_eSPI` |
| Adafruit TLV320 I2S DAC | — | $6.95 | Driven via `ESP32I2SAudio` / `Adafruit TLV320 I2S` |
| MicroSD Breakout | 254 | $7.50 | Driven via `SdFat` |
| 3.7V 2500mAh LiPo Battery | 328 | $14.95 | |
| Rotary Encoder | — | — | Planned |
| Tactile Buttons | — | — | Planned |
| Perma-proto board | — | — | |
| Jumper Wires | — | $8.00 | |

---

## Wiring Connections

Pin assignments below reflect `src/audio_player.cpp`, `src/playlist_manager.cpp`, and the breadboard layout in `pins`:

### MicroSD Breakout (SPI)
| Breakout Pin | Feather Pin / GPIO | Notes |
|---|---|---|
| `3V` | `3V` | Power |
| `GND` | `GND` | Ground |
| `SCK` / `CLK` | `SCK` | Shared SPI clock |
| `MISO` | `MISO` | Shared SPI MISO |
| `MOSI` | `MOSI` | Shared SPI MOSI |
| `CS` | `9` (`SD_CS_PIN`) | Defined in `src/playlist_manager.cpp` |

### 2.8" TFT Display (SPI + Touch I2C)
| Display Pin | Feather Pin / GPIO | Notes |
|---|---|---|
| `3V` | `3V` | Power |
| `GND` | `GND` | Ground |
| `CLK` | `SCK` | Shared SPI clock |
| `MISO` | `MISO` | Shared SPI MISO |
| `MOSI` | `MOSI` | Shared SPI MOSI |
| `CS` | `6` (`TFT_CS`) | Configure in `TFT_eSPI` `User_Setup.h` or build flags |
| `D/C` | `10` (`TFT_DC`) | Configure in `TFT_eSPI` `User_Setup.h` or build flags |
| `SCL` / `SDA` | `SCL` / `SDA` | Optional I2C (e.g., capacitive touch) |

### I2S DAC (TLV320)
| DAC Pin | Feather Pin / GPIO | Notes |
|---|---|---|
| `3V` | `3V` | Power |
| `GND` | `GND` | Ground |
| `D_IN` | `A3` (GPIO `15`) | `DAC_DIN` in `src/audio_player.cpp` |
| `WSEL` | `A4` (GPIO `14`) | `DAC_WSEL` in `src/audio_player.cpp` |
| `BCK` / `BCLK` | `A5` (GPIO `8`) | `DAC_BCLK` in `src/audio_player.cpp` |
| `RST` | `11` (`DAC_RST`) | Planned hardware reset |
| `SCL` / `SDA` | `SCL` / `SDA` | I2C control for TLV320 |

---

## Getting Started

### 1. Build & Flash
This project uses **PlatformIO** targeting `adafruit_feather_esp32s3` (see `platformio.ini`).

```bash
pio run
pio run --target upload
pio device monitor
```

### 2. Provision NVS Credentials
WiFi and Navidrome credentials are stored in ESP32 NVS under the `"earworm"` namespace (`ssid`, `wifiPass`, `server`, `user`, `password`) and loaded by `loadCredentials()` in `src/credentials.h`.
1. Temporarily uncomment `src/credentials_writer.cpp` (and exclude `src/main.cpp` or adapt it) to write your credentials to NVS.
2. Flash and run once, then re-comment `src/credentials_writer.cpp` and flash the main firmware.

### 3. Prepare the MicroSD Card
Place a pre-populated `library.json` (with at least one track) at the root of the MicroSD card (`/library.json`) along with your `/music/` directory. *(Note: an empty SD card or empty `library.json` will currently cause `init_player()` to fail and halt at boot until first-boot sync is implemented.)*

---

## Software Architecture

### Core Libraries

| Library | Purpose |
|---|---|
| `Arduino.h` | Core Arduino framework |
| `WiFi.h` | WiFi connectivity |
| `HTTPClient.h` | HTTP requests for Subsonic API |
| `Preferences.h` | NVS storage for credentials and sync timestamps |
| `SdFat` (`adafruit/SdFat - Adafruit Fork`) | MicroSD card file operations |
| `ArduinoJson` (`bblanchon/ArduinoJson`) | JSON parsing for `library.json` and API responses |
| `TFT_eSPI` (`bodmer/TFT_eSPI`) | 2.8" TFT display rendering |
| `Adafruit TLV320 I2S` | TLV320 I2S DAC driver |
| `BackgroundAudio` (`earlephilhower/BackgroundAudio`) | Background MP3 decoding and I2S audio streaming |

### SD Card Directory Structure

```
/music/
    /artist_name/
        /album_name/
            track_num. track_title.mp3
            cover.jpg
library.json
```

### `library.json` Structure
```json
[
  {
    "id": "Q2oBz7VJR5aIaaqZFvfWsu",
    "name": "Suit & Tie",
    "album": "The 20/20 Experience",
    "artist": "Justin Timberlake feat. JAY‐Z",
    "genre": "Pop",
    "duration_ms": 326321,
    "filepath": "/music/Justin Timberlake/The 20_20 Experience/2. Suit & Tie.mp3",
    "cover_path": "/music/Justin Timberlake/The 20_20 Experience/cover.jpg"
  }
]
```

---

## Software Modules

### `src/main.cpp`
* `void setup()` — Initializes serial, SPI, and `init_player()`. (Display, WiFi, and Subsonic calls are currently commented out for testing.)
* `void loop()` — Calls `play_track()` to feed the MP3 decoder buffer.

### `src/audio_player.h` / `src/audio_player.cpp`
* `bool init_player()` — Initializes `playlist_manager`, `ESP32I2SAudio`, `BackgroundAudioMP3`, and builds the initial playlist.
* `bool play_track()` — Streams the active `track*` from SD into `BackgroundAudioMP3` in 512-byte chunks; advances to `next_track()` on EOF.
* `void pause_track()` / `void resume_track()` — Pauses or resumes playback.
* `bool next_track()` / `bool prev_track()` — Advances or steps back in the playlist (replays current track if repeat-single is enabled).
* `void set_repeat_single(bool enable)` / `bool is_repeat_single()` — Toggles/queries single-track repeat.
* `bool is_playing()` — Returns `true` if not paused and a file is open.
* `uint32_t get_playback_position()` — Returns bytes read in the current track.
* `uint32_t get_track_duration()` — Returns current track duration in milliseconds.

### `src/playlist_manager.h` / `src/playlist_manager.cpp`
* `bool init_playlist_manager()` — Mounts the MicroSD card (`SD_CS_PIN = 9`) and allocates the playlist array (up to 1,200 `track` structs) in PSRAM.
* `int build_playlist()` — Streams `/library.json` using an ArduinoJson filter, filters by active genre if set, shuffles with Fisher–Yates, and returns the track count (or `-1` on error).
* `track* get_current_track()` — Returns a pointer to the current `track` (`id`, `filepath`, `duration`), or `nullptr` if empty.
* `track* get_next_track()` — Advances to the next track; reshuffles and wraps around when exhausted.
* `track* get_prev_track()` — Steps back in playlist history (clamps at index `0`).
* `String get_active_genre()` / `void set_active_genre(String genre)` — Gets or sets the active genre filter (`""` for all tracks).

### `src/subsonic.h` / `src/subsonic.cpp`
* `bool authenticate(HTTPClient& client, String serverURL, String username, String password)` — Authenticates against `/rest/ping` (port `4533`, API `1.16.1`) using Subsonic MD5 token + salt.
* `int get_indexes(HTTPClient& client, int modified_since)` — *(TODO)* Fetch artist index (full if `0`, incremental otherwise).
* `int get_albums(HTTPClient& client, String artist_id, String* album_array, int max_count)` — Queries artist albums (currently hits `/rest/Artist?`; JSON parsing `TODO`).
* `int get_songs(HTTPClient& client, String album_id, Song* song_array, int max_count)` — Queries `/rest/getAlbum` for track metadata (JSON parsing `TODO`).
* `bool download_track(HTTPClient& client, String title, String filepath)` — Queries `/rest/stream` for a track (SD file streaming/writing `TODO`).
* `bool download_cover_art(HTTPClient& client, String album_id, String filepath)` — Queries `/rest/getCoverArt` for album cover art (SD file streaming/writing `TODO`).

### `src/sync.h` / `src/sync.cpp`
* `bool run_sync(HTTPClient& client)` — Checks `lastSync` / `lastFull` in NVS and dispatches to `_full_sync()` or `_incremental_sync()` (download queue and `library.json` updates `TODO`).
* `void handle_wifi_connection(String SSID, String Password)` — Connects to WiFi and logs IP/RSSI (currently blocks without a timeout).

### `src/credentials.h` & `src/credentials_writer.cpp`
* `Credentials loadCredentials()` — Loads `ssid`, `wifiPass`, `server`, `user`, and `password` from NVS namespace `"earworm"`.

### Planned / Stubbed Modules
* **`src/encoder.cpp`** — Rotary encoder GPIO/interrupts, rotation delta, click detection, and `VOLUME` / `GENRE_SELECT` mode switching.
* **`src/ui.cpp`** — Boot screen, now-playing layout, album art rendering, progress bar, battery status, sync status, genre selector, and repeat/encoder indicators.
* **`src/power.cpp`** — Deep sleep entry/wake handling, NVS state persistence, battery ADC reading, and auto-sleep idle timer.

---

## Planned Behavior & Error Handling *(TBD)*

### Playback & Controls
* **Playback Modes**: Shuffle all, shuffle by genre, repeat single.
* **Rotary Encoder Modes**: Toggle between volume control and genre selection.
* **Track History**: Back/forward navigation within the active shuffled session.

### Error States to Handle
* SD card missing on boot
* `library.json` missing or corrupt
* WiFi unavailable on boot / sync server unreachable
* SD card full during sync
* Track missing or corrupt during playback
* Album art missing (fallback placeholder)
* Critical battery level
