
import serial
import csv
import time
import os

PORT = "COM3"       # Change this if your ESP32 uses another port
BAUD = 115200
OUTPUT_FILE = "gesture_dataset.csv"

GESTURES = [
    "idle",
    "swipe_left",
    "swipe_right",
    "swipe_up",
    "swipe_down",
    "shake"
]

HEADER = [
    "label", "recording", "sample", "timestamp_ms",
    "ax", "ay", "az", "gx", "gy", "gz"
]

def main():
    ser = serial.Serial(PORT, BAUD, timeout=3)

    # ESP32 may reset when the serial port opens
    time.sleep(2)
    ser.reset_input_buffer()

    print("Connected to ESP32-C3.")
    print("Waiting for READY...")

    while True:
        line = ser.readline().decode(errors="ignore").strip()
        if line == "READY":
            break

    file_exists = os.path.exists(OUTPUT_FILE)

    with open(OUTPUT_FILE, "a", newline="") as file:
        writer = csv.writer(file)

        if not file_exists:
            writer.writerow(HEADER)

        recording_number = 0

        try:
            while True:
                print("\nChoose gesture:")

                for i, gesture in enumerate(GESTURES):
                    print(f"{i}: {gesture}")

                print("q: quit")

                choice = input("Selection: ").strip().lower()

                if choice == "q":
                    break

                if not choice.isdigit():
                    print("Invalid selection.")
                    continue

                index = int(choice)

                if index < 0 or index >= len(GESTURES):
                    print("Invalid selection.")
                    continue

                label = GESTURES[index]

                repetitions = input(
                    "How many recordings? "
                ).strip()

                if not repetitions.isdigit() or int(repetitions) < 1:
                    print("Enter a positive number.")
                    continue

                for rep in range(int(repetitions)):
                    input(
                        f"\nPrepare {label} "
                        f"({rep + 1}/{repetitions}). "
                        "Press ENTER when ready..."
                    )

                    print("Capturing...")

                    ser.write(b'S')

                    samples = 0
                    recording_number += 1

                    while True:
                        line = ser.readline().decode(
                            errors="ignore"
                        ).strip()

                        if line == "END":
                            break

                        if line == "ERROR":
                            print("Sensor read failed!")
                            break

                        if not line.startswith("D,"):
                            continue

                        parts = line.split(",")

                        if len(parts) != 9:
                            continue

                        sample, timestamp = parts[1], parts[2]
                        values = parts[3:9]

                        writer.writerow([
                            label,
                            recording_number,
                            sample,
                            timestamp,
                            *values
                        ])

                        samples += 1

                    file.flush()

                    print(
                        f"Saved {samples} samples "
                        f"for {label}."
                    )

                    # Wait for ESP32 to become ready
                    while True:
                        line = ser.readline().decode(
                            errors="ignore"
                        ).strip()

                        if line == "READY":
                            break

        except KeyboardInterrupt:
            print("\nStopping collector.")

    ser.close()
    print(f"Dataset saved to {OUTPUT_FILE}")


if __name__ == "__main__":
    main()
