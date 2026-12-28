"""Record the preview screen over USB as an animated GIF."""
import argparse
import time

from PIL import Image
import serial


def read_frame(port):
    port.write(b"s")
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        line = port.readline()
        if line.strip() == b"BABB_FRAME 128 128 RGB565":
            data = bytearray()
            while len(data) < 128 * 128 * 2 and time.monotonic() < deadline:
                data.extend(port.read(128 * 128 * 2 - len(data)))
            if len(data) != 128 * 128 * 2:
                raise TimeoutError("incomplete frame")
            rgb = bytearray()
            for index in range(0, len(data), 2):
                pixel = (data[index] << 8) | data[index + 1]
                rgb.extend(((pixel >> 11 & 31) * 255 // 31,
                            (pixel >> 5 & 63) * 255 // 63,
                            (pixel & 31) * 255 // 31))
            return Image.frombytes("RGB", (128, 128), bytes(rgb))
    raise TimeoutError("no capture frame received")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("output", help="output GIF path")
    parser.add_argument("--port", default="/dev/ttyACM1")
    parser.add_argument("--seconds", type=float, default=5)
    parser.add_argument("--fps", type=int, default=4)
    args = parser.parse_args()
    if args.seconds <= 0 or not 1 <= args.fps <= 10:
        parser.error("seconds must be positive and fps must be 1–10")
    frames = []
    timestamps = []
    with serial.Serial(args.port, 115200, timeout=1) as port:
        port.reset_input_buffer()
        stop = time.monotonic() + args.seconds
        while not frames or time.monotonic() < stop:
            started = time.monotonic()
            frames.append(read_frame(port))
            timestamps.append(started)
            time.sleep(min(max(0, stop - time.monotonic()),
                           max(0, 1 / args.fps - (time.monotonic() - started))))
    durations = [max(10, round((b - a) * 1000))
                 for a, b in zip(timestamps, timestamps[1:])]
    durations.append(max(10, round((stop - timestamps[-1]) * 1000)))
    frames[0].save(args.output, save_all=True, append_images=frames[1:],
                   duration=durations, loop=0)
    print(f"Saved {len(frames)} frames to {args.output}")


if __name__ == "__main__":
    main()
