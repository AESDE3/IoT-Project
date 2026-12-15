# IoT Parking Space Detection

A Raspberry Pi Pico W monitors two parking spaces with ultrasonic sensors. You can see which spaces are free in the Android app or on the Pico’s built-in web page.

## How it works

The [FreeRTOS firmware](raspberry_Pi_Code/raspberry_Pi_Code.c) reads the sensors one at a time. A distance **under 15 cm** means occupied. If a reading times out, the Pico keeps the previous state.

| Parking space | Trigger | Echo |
| --- | --- | --- |
| 1 | GP3 | GP2 |
| 2 | GP7 | GP6 |

The Android app requests `GET /api/spots` about once a second. Each time, [FastAPI](server.py) fetches both states from the Pico’s `/api/occupancy` endpoint over Wi-Fi, updates MySQL and returns the parking spaces to the app.

## Run the system

Connect the Pico W, computer and phone to the same local network.

1. **Pico W** — Set `WIFI_SSID` and `WIFI_PASSWORD` locally, then build and flash the firmware in [raspberry_Pi_Code](raspberry_Pi_Code/). Open the address printed over USB serial (`http://<pico-ip>/`) to check both sensors in a browser.
2. **MySQL** — Create the `iot_parking` database and run [database.sql](database.sql) once in it. Configure `get_conn()` in `server.py` with an account that can read and update `parking_spots`.
3. **FastAPI** — Set `PICO_OCCUPANCY_URL` in `server.py` to `http://<pico-ip>/api/occupancy`. From the repository root, run the following commands.

   ```sh
   python -m pip install fastapi "uvicorn[standard]" mysql-connector-python
   python -m uvicorn server:app --host 0.0.0.0 --port 8000
   ```

4. **Android** — Open [MobileApp](MobileApp/) in Android Studio. Set `BASE_URL` in [ParkingApi.kt](MobileApp/app/src/main/java/com/example/iotparkingapp/ParkingApi.kt) to `http://<computer-ip>:8000/` or `http://10.0.2.2:8000/` for the emulator. Run the app.

## Quick check

Move an object within 15 cm of each sensor in turn. The same bay should change on the Pico’s web page, in the [backend response](http://localhost:8000/api/spots) and in the app.

If the backend returns **HTTP 502**, check that the computer can reach the Pico and that `/api/occupancy` returns both `spot1_occupied` and `spot2_occupied` as `0` or `1`. The [simulator](simulate_data.py) only writes to MySQL, so it cannot replace the Pico for this test.
