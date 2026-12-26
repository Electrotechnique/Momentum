"""Client for the development build's USB serial commands (Momentum/DevSerial.h).

Build and flash the development firmware with: pio run -e teensymm_dev -t upload
Needs pyserial and Pillow. Close any serial monitor on the port first.

Commands run in order:
    page N        go to page N (State value, e.g. 9 = Oscillator 1)
    enc E D       turn encoder E (0 TR, 1 BR, 2 TL, 3 BL) by D steps
    push E        push encoder E
    note N V      play note N at velocity V (V 0 releases it)
    cc C V        send MIDI CC C with value V (the patch isn't saved)
    kbd           toggle keyboard mode
    rec           toggle sequence recording
    wait S        wait S seconds
    shot F.png    save a screenshot (and F@2x.png)
    timing        print frame drawing times and audio CPU since the last 'timing'
    excl          toggle timing the drawing alone (the scheduler is stopped while a frame is drawn)
    vals          print the four encoder values and counters (TR BR TL BL). A small-range
                  encoder steps only after several turns and its counter carries over, so
                  to change a value, turn one step at a time until vals shows the change

    python tools/dev_serial.py COM7 page 9 wait 1 shot osc1.png timing wait 5 timing
"""
import sys
import time
import serial
from PIL import Image


def read_screen(s):
    s.reset_input_buffer()
    s.write(b"S")
    end = time.time() + 6
    line = b""
    while not line.startswith(b"SCREEN"):
        line = s.readline()
        if time.time() > end:
            raise SystemExit("No screenshot")
    w, h = (int(v) for v in line[6:].strip().split(b"x"))
    data = b""
    end = time.time() + 6
    while len(data) < w * h * 2 and time.time() < end:
        data += s.read(w * h * 2 - len(data))
    return data, w, h


def save(data, w, h, png):
    im = Image.frombytes("RGB", (w, h), bytes(
        b for i in range(0, w * h * 2, 2)
        for c in [data[i] | (data[i + 1] << 8)]
        for b in (((c >> 11) & 31) << 3, ((c >> 5) & 63) << 2, (c & 31) << 3)))
    im.save(png)
    im.resize((w * 2, h * 2), Image.NEAREST).save(png.replace(".png", "@2x.png"))


def main(port, *cmds):
    with serial.Serial(port, 115200, timeout=2) as s:
        if hasattr(s, "set_buffer_size"):
            s.set_buffer_size(rx_size=262144)
        time.sleep(0.2)
        cmds = list(cmds)
        while cmds:
            c = cmds.pop(0)
            if c == "page":
                s.write(b"P" + bytes([int(cmds.pop(0))]))
            elif c == "enc":
                e, d = int(cmds.pop(0)), int(cmds.pop(0))
                s.write(b"E" + bytes([e, d & 255]))
                time.sleep(0.03)
            elif c == "excl":
                s.write(b"X")
                print(s.readline().decode(errors="replace").strip())
            elif c == "vals":
                s.reset_input_buffer()
                s.write(b"V")
                print(s.readline().decode(errors="replace").strip())
            elif c == "push":
                s.write(b"U" + bytes([int(cmds.pop(0))]))
            elif c == "rec":
                s.write(b"R")
            elif c == "arp":
                s.reset_input_buffer()
                s.write(b"A")
                print(s.readline().decode(errors="replace").strip())
            elif c == "kbd":
                s.write(b"K")
            elif c == "note":
                n, v = int(cmds.pop(0)), int(cmds.pop(0))
                s.write(b"N" + bytes([n & 127, v & 127]))
            elif c == "cc":
                n, v = int(cmds.pop(0)), int(cmds.pop(0))
                s.write(b"C" + bytes([n & 127, v & 127]))
                time.sleep(0.03)
            elif c == "wait":
                time.sleep(float(cmds.pop(0)))
            elif c == "shot":
                png = cmds.pop(0)
                for _ in range(3):
                    data, w, h = read_screen(s)
                    if len(data) == w * h * 2:
                        break
                save(data, w, h, png)
                print("saved", png)
            elif c == "timing":
                s.reset_input_buffer()
                s.write(b"T")
                end = time.time() + 3
                while time.time() < end:
                    line = s.readline().decode(errors="replace").strip()
                    if line == "END":
                        break
                    if line:
                        print(line)
            else:
                raise SystemExit("unknown " + c)


if __name__ == "__main__":
    main(*sys.argv[1:])
