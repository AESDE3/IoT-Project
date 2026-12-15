# server.py
from fastapi import FastAPI
from fastapi import HTTPException
import json
import mysql.connector
from urllib.error import HTTPError, URLError
from urllib.request import urlopen

app = FastAPI()

PICO_OCCUPANCY_URL = "http://10.155.215.200/api/occupancy"

def get_conn():
    return mysql.connector.connect(
        host="localhost",
        user="iot_app",          # your DB user
        password="choose-your-own-password",  # your DB password
        database="iot_parking" # your DB name
    )

def get_pico_occupancy():
    try:
        with urlopen(PICO_OCCUPANCY_URL, timeout=5) as response:
            occupancy = json.loads(response.read())
    except (
        HTTPError,
        URLError,
        TimeoutError,
        OSError,
        json.JSONDecodeError,
        UnicodeDecodeError,
    ) as exc:
        raise HTTPException(
            status_code=502,
            detail=f"Could not retrieve valid occupancy data from the Pico: {exc}",
        ) from exc

    if not isinstance(occupancy, dict):
        raise HTTPException(
            status_code=502,
            detail="The Pico occupancy response must be a JSON object.",
        )

    spot_states = {}
    for spot_id in (1, 2):
        field = f"spot{spot_id}_occupied"
        value = occupancy.get(field)
        if type(value) is not int or value not in (0, 1):
            raise HTTPException(
                status_code=502,
                detail=f"The Pico occupancy response must include {field} as 0 or 1.",
            )
        spot_states[spot_id] = value

    return spot_states

@app.get("/api/spots")
def get_spots():
    spot_states = get_pico_occupancy()
    conn = get_conn()
    try:
        cur = conn.cursor(dictionary=True)
        try:
            for spot_id, is_occupied in spot_states.items():
                cur.execute(
                    "UPDATE parking_spots SET is_occupied = %s WHERE spot_id = %s",
                    (is_occupied, spot_id),
                )
            cur.execute(
                "SELECT spot_id, is_occupied, updated_at "
                "FROM parking_spots ORDER BY spot_id"
            )
            rows = cur.fetchall()
            conn.commit()
            return rows
        finally:
            cur.close()
    except mysql.connector.Error:
        conn.rollback()
        raise
    finally:
        conn.close()
        