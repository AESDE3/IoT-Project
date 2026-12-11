# server.py
from fastapi import FastAPI
import mysql.connector

app = FastAPI()

def get_conn():
    return mysql.connector.connect(
        host="localhost",
        user="iot_app",          # your DB user
        password="choose-your-own-password",  # your DB password
        database="iot_parking" # your DB name
    )

@app.get("/api/spots")
def get_spots():
    conn = get_conn()
    cur = conn.cursor(dictionary=True)
    cur.execute("SELECT spot_id, is_occupied, updated_at FROM parking_spots ORDER BY spot_id")
    rows = cur.fetchall()
    cur.close()
    conn.close()
    return rows