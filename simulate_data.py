import argparse
import time

from server import get_conn


STATES = ((1, 0), (0, 1), (0, 0))


#WHAT DOES THIS DO
#SWAPS THE STATES OF THE SPOTS
#CYCLE THROUGH THEM

def update_spots(state):
    conn = get_conn()
    cursor = conn.cursor()
    try:
        cursor.execute(
            "SELECT spot_id FROM parking_spots WHERE spot_id IN (1, 2)"
        )
        existing_ids = {row[0] for row in cursor.fetchall()}
        missing_ids = {1, 2} - existing_ids
        if missing_ids:
            raise RuntimeError(
                "Missing parking spot rows: "
                + ", ".join(str(spot_id) for spot_id in sorted(missing_ids))
                + ". Initialize the database with database.sql."
            )

        cursor.executemany(
            "UPDATE parking_spots SET is_occupied = %s WHERE spot_id = %s",
            [
                (occupied, spot_id)
                for spot_id, occupied in enumerate(state, start=1)
            ],
        )
        conn.commit()
    except Exception:
        conn.rollback()
        raise
    finally:
        cursor.close()
        conn.close()


def main():
    parser = argparse.ArgumentParser(
        description="Cycle simulated occupancy values in the parking database."
    )
    parser.add_argument(
        "--interval",
        type=float,
        default=3,
        help="seconds between database updates (default: 3)",
    )
    args = parser.parse_args()
    if args.interval <= 0:
        parser.error("--interval must be greater than zero")

    cycle = 0
    try:
        while True:
            state = STATES[cycle % len(STATES)]
            update_spots(state)
            labels = ("OCCUPIED" if value else "AVAILABLE" for value in state)
            print(
                f"Bay 1: {next(labels)} | Bay 2: {next(labels)}",
                flush=True,
            )
            cycle += 1
            time.sleep(args.interval)
    except KeyboardInterrupt:
        print("\nSimulator stopped.")


if __name__ == "__main__":
    main()
