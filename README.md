# IoT Parking Space Detection System

A parking space detection system built on a **Raspberry Pi Pico W**. IR sensors detect whether each parking space is occupied, a small backend stores the status, and an **Android app** shows which spaces are free.

> **Status: work in progress.** The Pico firmware currently runs a FreeRTOS LED blink test, and the backend API and Android app skeleton are in place. Reading the IR sensors and sending data over Wi-Fi are not implemented yet. See [Current status](#current-status).

## How it works

```text
IR sensors ──> Raspberry Pi Pico W ──(Wi-Fi, planned)──> Server (FastAPI) <──> MySQL
                                                              ^
                                                              │ HTTP GET /api/spots (JSON)
                                                         Android app
```

1. One IR sensor per parking space detects whether a car is present.
2. The Pico W (running FreeRTOS) reads the sensors and reports the status to the server. *(planned)*
3. The server stores the status in a MySQL table and exposes it through a REST API.
4. The Android app fetches the status from the API and shows each space as available or occupied.

## Repository structure

```text
IoT-Project/
├── raspberry_Pi_Code/        # Pico W firmware (C, Pico SDK, FreeRTOS)
│   ├── raspberry_Pi_Code.c   # Application code (currently an LED blink task)
│   ├── CMakeLists.txt        # Build configuration (board: pico_w)
│   ├── FreeRTOSConfig.h      # FreeRTOS settings
│   ├── FreeRTOS-Kernel/      # FreeRTOS kernel (copy included in the repo)
│   └── .vscode/              # VS Code settings and tasks for the Pico extension
├── MobileApp/                # Android app (Kotlin, Jetpack Compose)
│   └── app/src/main/java/com/example/iotparkingapp/
│       ├── MainActivity.kt   # UI: list of parking spaces
│       ├── ParkingApi.kt     # Retrofit client for GET /api/spots
│       └── ParkingSpot.kt    # Data model matching the API's JSON
├── server.py                 # FastAPI backend
├── database.sql              # MySQL table and initial data (4 spaces)
└── README.md
```

## Tech stack

| Part | Technology |
|------|------------|
| Firmware | C11, Raspberry Pi Pico SDK 2.3.1, FreeRTOS, CMake + Ninja |
| Backend | Python, FastAPI, MySQL, mysql-connector-python |
| Android app | Kotlin 2.0.21, Jetpack Compose (Material 3), Retrofit 2.11.0 + Gson, minSdk 26 / targetSdk 36 |

## Hardware

- Raspberry Pi Pico W
- IR sensors, one per parking space (the database is set up for 4 spaces)
- Micro-USB cable

Sensor wiring and pin assignments will be documented once the sensor code is added.

## Getting started

### 1. Clone the repository

```bash
git clone https://github.com/AESDE3/IoT-Project.git
cd IoT-Project
```

The FreeRTOS kernel is included in the repository, so no submodule step is needed.

### 2. Build and flash the Pico W firmware

Requirements: [Visual Studio Code](https://code.visualstudio.com/) with the **Raspberry Pi Pico** extension (`raspberry-pi.raspberry-pi-pico`). The extension installs the Pico SDK 2.3.1, ARM toolchain, CMake, Ninja and picotool.

1. In VS Code, open the **`raspberry_Pi_Code`** folder (not the repository root).
2. Let the extension configure the project. The first time this can take a few minutes while it downloads the SDK and toolchain.
3. Run the **Compile Project** task (`Ctrl+Shift+B`). The output is `build/raspberry_Pi_Code.uf2`.
4. Hold the **BOOTSEL** button on the Pico W while plugging it into USB, then either run the **Run Project** task, or drag `build/raspberry_Pi_Code.uf2` onto the `RPI-RP2` drive that appears.
5. The onboard LED should start blinking once per second.

### 3. Run the backend

Requirements: Python 3.10 or newer and a MySQL server.

**Create the database and table.** Run these from the repository root:

```bash
mysql -u root -p
```

```sql
CREATE DATABASE IF NOT EXISTS iot_parking;
USE iot_parking;
SOURCE database.sql;
```

**Set the database credentials.** Open `server.py` and edit `get_conn()` so that `host`, `user`, `password` and `database` match your MySQL setup. The defaults are `root` / `password` / `iot_parking`.

**Install dependencies and start the server** (Windows PowerShell):

```powershell
python -m venv .venv
.venv\Scripts\Activate.ps1
pip install fastapi "uvicorn[standard]" mysql-connector-python
uvicorn server:app --host 0.0.0.0 --port 8000 --reload
```

On macOS/Linux, activate the environment with `source .venv/bin/activate` instead.

**Test it.** Open <http://localhost:8000/api/spots> in a browser. Example response:

```json
[
  {"spot_id": 1, "is_occupied": 0, "updated_at": "2026-12-04T11:00:00"},
  {"spot_id": 2, "is_occupied": 0, "updated_at": "2026-12-04T11:00:00"}
]
```

Interactive API docs are available at <http://localhost:8000/docs>.

Until the Pico can report its status, you can simulate a car by changing a row manually:

```sql
UPDATE parking_spots SET is_occupied = 1 WHERE spot_id = 2;
```

### 4. Run the Android app

Requirements: a recent version of [Android Studio](https://developer.android.com/studio) (the project uses Android Gradle Plugin 8.13.2) and an Android device or emulator with Android 8.0 (API 26) or newer.

1. Open the **`MobileApp`** folder in Android Studio and wait for the Gradle sync to finish.
2. Open `app/src/main/java/com/example/iotparkingapp/ParkingApi.kt` and replace `"TODO"` in `BASE_URL` with the server address. It must start with `http://` and end with `/`:
   - Physical phone (same Wi-Fi as the laptop): `http://<laptop-IP>:8000/` (find the IP with `ipconfig`)
   - Android emulator: `http://10.0.2.2:8000/`
3. Open `MainActivity.kt` and switch from sample data to live data:
   - Replace the temporary `var spots by remember { ... }` block with the commented-out line `var spots by remember { mutableStateOf<List<ParkingSpot>>(emptyList()) }`.
   - In the `LaunchedEffect` loop, uncomment `spots = ParkingApi.instance.getSpots()`.
4. Run the app. It refreshes the list every 10 seconds.

## API

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/spots` | Returns all parking spaces: `spot_id`, `is_occupied` (0 = free, 1 = occupied) and `updated_at` |

## Current status

- [x] Pico W + FreeRTOS project set up, with a working LED blink test
- [x] MySQL schema for 4 parking spaces
- [x] REST endpoint `GET /api/spots`
- [x] Android app skeleton with data model, Retrofit client and a simple spot list
- [ ] Read the IR sensors on the Pico
- [ ] Connect the Pico W to Wi-Fi
- [ ] Add a server endpoint the Pico can use to update `parking_spots`
- [ ] Send sensor status from the Pico to the server
- [ ] Connect the Android app to live server data
- [ ] Improve the app UI

## Troubleshooting

- **The app crashes right after enabling live data:** check that `BASE_URL` starts with `http://` and ends with `/`.
- **The phone cannot reach the server:** make sure the phone and laptop are on the same network, the server was started with `--host 0.0.0.0`, and Windows Firewall allows incoming connections on port 8000.
- **The app shows 5 spaces but the database has 4:** the app currently shows hard-coded sample data until live data is enabled.