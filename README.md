# IoT Parking Space Detection

This prototype monitors two parking spaces. The Android app shows whether each space is available, occupied or missing data.

## Current status

- **Hardware** — The ultrasonic sensors have been tested and verified. The current [Pico W firmware](raspberry_Pi_Code/raspberry_Pi_Code.c) uses FreeRTOS to read one sensor (echo on GP2, trigger on GP3) and print distances over USB.
- **App and backend** — The [Android app](MobileApp/) checks [FastAPI](server.py) about once a second. `GET /api/spots` returns the parking states stored in MySQL. A [simulator](simulate_data.py) can update both spaces for testing.

## TODO — Test real sensor data in the app

- [ ] Stop `simulate_data.py` so it won't overwrite real readings.
- [ ] Read both sensors on the Pico W. Check the USB output to confirm each sensor maps to the correct bay.
- [ ] Set the distance threshold for each bay and verify that moving an object changes its occupancy state.
- [ ] Add an API endpoint to save occupancy updates in MySQL. Send a test update and check `GET /api/spots`.
- [ ] Connect the Pico W to Wi-Fi and send both bays' states to the server. Check that the API values follow the sensors.
- [ ] Verify all four combinations in the Android app — both free, only bay 1 occupied, only bay 2 occupied and both occupied.

## Run the demo without hardware

1. Create a MySQL database named `iot_parking` and run [database.sql](database.sql) in it once. In `server.py`, set `get_conn()` to use a MySQL account with read and update access to `parking_spots`.
2. From the repository root, install the Python dependencies and start the server.

   ```sh
   python -m pip install fastapi "uvicorn[standard]" mysql-connector-python
   python -m uvicorn server:app --host 0.0.0.0 --port 8000
   ```

3. In a second terminal, run `python simulate_data.py`. It changes the parking states in MySQL every three seconds. Refresh [the API response](http://localhost:8000/api/spots) to check the values.
4. Open `MobileApp` in Android Studio. Set `BASE_URL` in [ParkingApi.kt](MobileApp/app/src/main/java/com/example/iotparkingapp/ParkingApi.kt) to `http://10.0.2.2:8000/` for the emulator or `http://<computer-IP>:8000/` for a phone on the same network. Run the app to see the spaces change.
