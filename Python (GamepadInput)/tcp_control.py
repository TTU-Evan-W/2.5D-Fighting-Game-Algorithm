# Python to accept controller input to manually control our bot
# (for menu selections and testing)

import socket
import struct
from inputs import get_gamepad

# See https://docs.python.org/3/library/struct.html for types
# < = Little endian (no padding)
# H = unsigned short (2 bytes)
# B = unsigned char (unused)
# e = _Float16 (16-bit/2 byte float) * 6
# Format: BUTTONS (+DPAD), lx, ly, rx, ry, lt, rt
struct_format = "<Heeeeee"
# struct_format MUST match C++ server

TARGET_IP = input("TCP IP: ")
TARGET_PORT = 4527 # IJ2P

# Start TCP Stream
sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)

# Connect to server (bot program)
sock.connect((TARGET_IP, TARGET_PORT))

# Button bitmask map for our controller
BUTTON_MAP = {
    "BTN_SOUTH" : 0x1000, # A
    "BTN_EAST":    0x2000,  # B
    "BTN_NORTH":   0x4000,  # Y
    "BTN_WEST":    0x8000,  # X
    "BTN_SELECT":  0x0010,  # Back
    "BTN_START":   0x0020,  # Start
    "BTN_TL":      0x0100,  # LB
    "BTN_TR":      0x0200,  # RB
    "BTN_THUMBL":  0x0040,  # LS (thumbstick) press
    "BTN_THUMBR":  0x0080,  # RS (thumbstick) press
}

# D-Pad bits: map hat to buttons
DPAD_BITS = {
    "ABS_HAT0X": (0x0004, 0x0008),  # Left, Right
    "ABS_HAT0Y": (0x0001, 0x0002),  # Up, Down
}

# Initialize values
buttons = 0
lx = ly = rx = ry = 0
lt = rt = 0

def stick_to_float(value):
    # Scale -32768..32767 to (0.0f)..(1.0f)
    return float(value/32768)

def trigger_to_float(value):
    # Scale 0..65535 to (0.0f)..(1.0f)
    return float(value/255)

while True:
    for ev in get_gamepad():
        if ev.ev_type == "Key":
            bit = BUTTON_MAP.get(ev.code)
            if bit:
                if ev.state:
                    buttons |= bit
                else:
                    buttons &= ~bit

        elif ev.ev_type == "Absolute":
            # Sticks
            if ev.code == "ABS_X":
                lx = stick_to_float(ev.state)
            elif ev.code == "ABS_Y":
                ly = stick_to_float(ev.state)
            elif ev.code == "ABS_RX":
                rx = stick_to_float(ev.state)
            elif ev.code == "ABS_RY":
                ry = stick_to_float(ev.state)
            # Triggers
            elif ev.code == "ABS_Z":
                lt = trigger_to_float(ev.state)
            elif ev.code == "ABS_RZ":
                rt = trigger_to_float(ev.state)
            # D-Pad
            elif ev.code in DPAD_BITS:
                neg_bit, pos_bit = DPAD_BITS[ev.code]
                if ev.state == 0:
                    buttons &= ~neg_bit
                    buttons &= ~pos_bit
                elif ev.state < 0:
                    buttons |= neg_bit
                    buttons &= ~pos_bit
                else:
                    buttons |= pos_bit
                    buttons &= ~neg_bit

        # Pack everything into a struct for easy data reading in C++
        data = struct.pack(struct_format, buttons, lx, ly, rx, ry, lt, rt)

        # Send our struct
        sock.sendall(data)