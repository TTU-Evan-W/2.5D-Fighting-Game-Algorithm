# Python GUI "virtual controller" to manually control our bot over TCP
# (for menu selections, testing, and acting as the 2nd controller for versus)
#
# Same packet as tcp_control.py, but inputs come from a Tkinter window
# (mouse + keyboard) instead of a physical gamepad.
#
# Only needs the standard library (tkinter ships with Python on Windows).

import socket
import struct
import tkinter as tk

# See https://docs.python.org/3/library/struct.html for types
# < = Little endian (no padding)
# H = unsigned short (2 bytes)
# f = float (4 bytes) * 6
# Format: BUTTONS (+DPAD), lx, ly, rx, ry, lt, rt
struct_format = "<Hffffff"
# struct_format MUST match C++ server (DataPacket, 26 bytes)
assert struct.calcsize(struct_format) == 26

DEFAULT_PORT = 4527  # IJ2P
SEND_HZ = 60         # packets per second while connected

# Button bitmask map (same bits as tcp_control.py / TCPManager.cpp)
BUTTON_BITS = {
    "A":     0x1000,
    "B":     0x2000,
    "Y":     0x4000,
    "X":     0x8000,
    "Back":  0x0010,
    "Start": 0x0020,
    "LB":    0x0100,
    "RB":    0x0200,
    "LS":    0x0040,  # Left thumbstick press
    "RS":    0x0080,  # Right thumbstick press
    "Up":    0x0001,
    "Down":  0x0002,
    "Left":  0x0004,
    "Right": 0x0008,
}
TRIGGERS = ("LT", "RT")  # Sent as floats (0.0 or 1.0), server threshold is 0.5

# Keyboard bindings: keysym (lowercase) -> control name
KEY_MAP = {
    "w": "Up", "a": "Left", "s": "Down", "d": "Right",   # D-pad
    "k": "A", "l": "B", "j": "X", "i": "Y",              # Face buttons
    "u": "LB", "o": "RB", "q": "LT", "e": "RT",          # Shoulders / triggers
    "return": "Start", "backspace": "Back",
    "z": "LS", "c": "RS",
}
# Arrow keys drive the left stick
STICK_KEYS = {"up": (0, 1), "down": (0, -1), "left": (-1, 0), "right": (1, 0)}

# Colors
BG = "#1e1e24"
PANEL = "#2a2a33"
IDLE = "#3a3a46"
PRESSED = "#e0a020"
LATCHED = "#c0392b"
FG = "#f0f0f0"
FACE_COLORS = {"A": "#2e8b57", "B": "#b03a2e", "X": "#2e6fb0", "Y": "#c9a227"}


class Stick(tk.Canvas):
    """Draggable analog stick. Snaps back to center when released."""

    def __init__(self, master, label, on_change, size=140):
        super().__init__(master, width=size, height=size + 18, bg=PANEL,
                         highlightthickness=0)
        self.size = size
        self.r = size / 2 - 8          # travel radius
        self.c = size / 2              # center
        self.on_change = on_change
        self.x = self.y = 0.0
        self.mouse_active = False

        self.create_oval(8, 8, size - 8, size - 8, outline="#666", width=2)
        self.create_line(self.c, 8, self.c, size - 8, fill="#444")
        self.create_line(8, self.c, size - 8, self.c, fill="#444")
        self.knob = self.create_oval(0, 0, 0, 0, fill="#888", outline="#ccc", width=2)
        self.create_text(self.c, size + 8, text=label, fill=FG, font=("Segoe UI", 9))
        self._draw()

        self.bind("<ButtonPress-1>", self._drag)
        self.bind("<B1-Motion>", self._drag)
        self.bind("<ButtonRelease-1>", self._release)

    def _drag(self, ev):
        self.mouse_active = True
        dx = (ev.x - self.c) / self.r
        dy = (self.c - ev.y) / self.r   # screen y is down, stick y is up
        self.set(dx, dy)

    def _release(self, _ev):
        self.mouse_active = False
        self.set(0.0, 0.0)

    def set(self, x, y):
        mag = (x * x + y * y) ** 0.5
        if mag > 1.0:
            x, y = x / mag, y / mag
        self.x, self.y = x, y
        self._draw()
        self.on_change()

    def _draw(self):
        kr = 16
        px = self.c + self.x * self.r
        py = self.c - self.y * self.r
        self.coords(self.knob, px - kr, py - kr, px + kr, py + kr)
        active = abs(self.x) > 0.01 or abs(self.y) > 0.01
        self.itemconfig(self.knob, fill=PRESSED if active else "#888")


class VirtualController:
    def __init__(self, root):
        self.root = root
        self.sock = None

        self.held = set()      # held by mouse/keyboard (momentary)
        self.latched = set()   # toggled on with right-click
        self.keys_down = set()
        self.stick_keys_down = set()
        self.widgets = {}

        root.title("IJ2 Bot - Virtual Controller")
        root.configure(bg=BG)
        root.resizable(False, False)

        self.invert_y = tk.BooleanVar(value=False)
        self._build_connection_bar()
        self._build_controller()
        self._build_footer()

        root.bind("<KeyPress>", self._key_down)
        root.bind("<KeyRelease>", self._key_up)
        root.bind("<FocusOut>", lambda _e: self._clear_keys())
        root.protocol("WM_DELETE_WINDOW", self.close)

        self._tick()

    # ---------- UI construction ----------

    def _build_connection_bar(self):
        bar = tk.Frame(self.root, bg=BG, pady=6, padx=8)
        bar.pack(fill="x")

        tk.Label(bar, text="TCP IP:", bg=BG, fg=FG).pack(side="left")
        self.ip_entry = tk.Entry(bar, width=16)
        self.ip_entry.insert(0, "127.0.0.1")
        self.ip_entry.pack(side="left", padx=(2, 8))

        tk.Label(bar, text="Port:", bg=BG, fg=FG).pack(side="left")
        self.port_entry = tk.Entry(bar, width=6)
        self.port_entry.insert(0, str(DEFAULT_PORT))
        self.port_entry.pack(side="left", padx=(2, 8))

        self.connect_btn = tk.Button(bar, text="Connect", width=10, command=self.toggle_connection)
        self.connect_btn.pack(side="left")

        self.status = tk.Label(bar, text="Disconnected", bg=BG, fg="#e74c3c", padx=10)
        self.status.pack(side="left")

        # Pressing Enter in an entry box connects
        self.ip_entry.bind("<Return>", lambda _e: self.toggle_connection())
        self.port_entry.bind("<Return>", lambda _e: self.toggle_connection())

    def _make_button(self, parent, name, width=5, height=1, color=None):
        w = tk.Label(parent, text=name, width=width, height=height, bg=IDLE, fg=FG,
                     relief="raised", bd=2, font=("Segoe UI", 10, "bold"))
        w.base_color = color or IDLE
        w.configure(bg=w.base_color)
        w.bind("<ButtonPress-1>", lambda _e: self._press(name))
        w.bind("<ButtonRelease-1>", lambda _e: self._release(name))
        w.bind("<ButtonPress-3>", lambda _e: self._toggle_latch(name))
        self.widgets[name] = w
        return w

    def _build_controller(self):
        body = tk.Frame(self.root, bg=PANEL, padx=12, pady=10)
        body.pack(padx=8, pady=4)

        # Top row: triggers + bumpers
        top = tk.Frame(body, bg=PANEL)
        top.grid(row=0, column=0, columnspan=3, sticky="ew", pady=(0, 10))
        self._make_button(top, "LT", width=6).pack(side="left", padx=2)
        self._make_button(top, "LB", width=6).pack(side="left", padx=2)
        self._make_button(top, "RT", width=6).pack(side="right", padx=2)
        self._make_button(top, "RB", width=6).pack(side="right", padx=2)

        # Left: D-pad
        dpad = tk.Frame(body, bg=PANEL)
        dpad.grid(row=1, column=0, padx=10)
        self._make_button(dpad, "Up", width=4).grid(row=0, column=1, pady=1)
        self._make_button(dpad, "Left", width=4).grid(row=1, column=0, padx=1)
        self._make_button(dpad, "Right", width=4).grid(row=1, column=2, padx=1)
        self._make_button(dpad, "Down", width=4).grid(row=2, column=1, pady=1)

        # Middle: Back / Start
        mid = tk.Frame(body, bg=PANEL)
        mid.grid(row=1, column=1, padx=10)
        self._make_button(mid, "Back", width=6).pack(side="left", padx=3)
        self._make_button(mid, "Start", width=6).pack(side="left", padx=3)

        # Right: face buttons (Xbox layout)
        face = tk.Frame(body, bg=PANEL)
        face.grid(row=1, column=2, padx=10)
        self._make_button(face, "Y", width=3, color=FACE_COLORS["Y"]).grid(row=0, column=1, pady=1)
        self._make_button(face, "X", width=3, color=FACE_COLORS["X"]).grid(row=1, column=0, padx=1)
        self._make_button(face, "B", width=3, color=FACE_COLORS["B"]).grid(row=1, column=2, padx=1)
        self._make_button(face, "A", width=3, color=FACE_COLORS["A"]).grid(row=2, column=1, pady=1)

        # Bottom: sticks + stick clicks
        sticks = tk.Frame(body, bg=PANEL)
        sticks.grid(row=2, column=0, columnspan=3, pady=(12, 0))

        left = tk.Frame(sticks, bg=PANEL)
        left.pack(side="left", padx=20)
        self.lstick = Stick(left, "Left Stick", self._update_readout)
        self.lstick.pack()
        self._make_button(left, "LS", width=4).pack(pady=2)

        right = tk.Frame(sticks, bg=PANEL)
        right.pack(side="left", padx=20)
        self.rstick = Stick(right, "Right Stick", self._update_readout)
        self.rstick.pack()
        self._make_button(right, "RS", width=4).pack(pady=2)

    def _build_footer(self):
        foot = tk.Frame(self.root, bg=BG, padx=8, pady=4)
        foot.pack(fill="x")

        tk.Button(foot, text="Release All", command=self.release_all).pack(side="left")
        tk.Checkbutton(foot, text="Invert stick Y", variable=self.invert_y, bg=BG, fg=FG,
                       selectcolor=PANEL, activebackground=BG, activeforeground=FG
                       ).pack(side="left", padx=10)

        self.readout = tk.Label(foot, text="", bg=BG, fg="#9aa", font=("Consolas", 9))
        self.readout.pack(side="right")

        help_text = ("Mouse: left-click = hold, right-click = latch on/off, drag sticks\n"
                     "Keys: WASD d-pad | I/J/K/L = Y/X/A/B | U/O = LB/RB | Q/E = LT/RT | "
                     "Enter = Start | Backspace = Back | Z/C = LS/RS | Arrows = left stick")
        tk.Label(self.root, text=help_text, bg=BG, fg="#889", justify="left",
                 font=("Segoe UI", 8), padx=8, pady=4).pack(fill="x")

        self._update_readout()

    # ---------- Input handling ----------

    def _is_active(self, name):
        return name in self.held or name in self.latched

    def _refresh_button(self, name):
        w = self.widgets.get(name)
        if not w:
            return
        if name in self.latched:
            w.configure(bg=LATCHED, relief="sunken")
        elif name in self.held:
            w.configure(bg=PRESSED, relief="sunken")
        else:
            w.configure(bg=w.base_color, relief="raised")
        self._update_readout()

    def _press(self, name):
        self.held.add(name)
        self._refresh_button(name)

    def _release(self, name):
        self.held.discard(name)
        self._refresh_button(name)

    def _toggle_latch(self, name):
        if name in self.latched:
            self.latched.discard(name)
        else:
            self.latched.add(name)
        self._refresh_button(name)

    def _typing(self):
        # Don't treat keystrokes as controller input while editing IP/port
        return isinstance(self.root.focus_get(), tk.Entry)

    def _key_down(self, ev):
        if self._typing():
            return
        key = ev.keysym.lower()
        if key in self.keys_down:     # ignore OS auto-repeat
            return
        self.keys_down.add(key)
        if key in KEY_MAP:
            self._press(KEY_MAP[key])
        elif key in STICK_KEYS:
            self.stick_keys_down.add(key)
            self._apply_stick_keys()

    def _key_up(self, ev):
        key = ev.keysym.lower()
        self.keys_down.discard(key)
        if key in KEY_MAP:
            self._release(KEY_MAP[key])
        elif key in STICK_KEYS:
            self.stick_keys_down.discard(key)
            self._apply_stick_keys()

    def _apply_stick_keys(self):
        if self.lstick.mouse_active:
            return
        x = sum(STICK_KEYS[k][0] for k in self.stick_keys_down)
        y = sum(STICK_KEYS[k][1] for k in self.stick_keys_down)
        self.lstick.set(float(x), float(y))

    def _clear_keys(self):
        # Window lost focus: drop anything held by the keyboard so nothing sticks
        for key in list(self.keys_down):
            if key in KEY_MAP:
                self._release(KEY_MAP[key])
        self.keys_down.clear()
        self.stick_keys_down.clear()
        self._apply_stick_keys()

    def release_all(self):
        self.held.clear()
        self.latched.clear()
        self.keys_down.clear()
        self.stick_keys_down.clear()
        for name in self.widgets:
            self._refresh_button(name)
        self.lstick.set(0.0, 0.0)
        self.rstick.set(0.0, 0.0)

    # ---------- Packet ----------

    def build_packet(self):
        buttons = 0
        for name, bit in BUTTON_BITS.items():
            if self._is_active(name):
                buttons |= bit
        ysign = -1.0 if self.invert_y.get() else 1.0
        lx, ly = self.lstick.x, self.lstick.y * ysign
        rx, ry = self.rstick.x, self.rstick.y * ysign
        lt = 1.0 if self._is_active("LT") else 0.0
        rt = 1.0 if self._is_active("RT") else 0.0
        return buttons, lx, ly, rx, ry, lt, rt

    def _update_readout(self):
        b, lx, ly, rx, ry, lt, rt = self.build_packet()
        self.readout.configure(
            text=f"btn=0x{b:04X}  L=({lx:+.2f},{ly:+.2f})  R=({rx:+.2f},{ry:+.2f})  "
                 f"LT={lt:.0f} RT={rt:.0f}")

    # ---------- Networking ----------

    def toggle_connection(self):
        if self.sock:
            self.disconnect()
            return
        ip = self.ip_entry.get().strip()
        try:
            port = int(self.port_entry.get().strip())
        except ValueError:
            self._set_status("Bad port", "#e74c3c")
            return
        self._set_status("Connecting...", "#f1c40f")
        self.root.update_idletasks()
        try:
            s = socket.create_connection((ip, port), timeout=3)
            s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            s.settimeout(None)
            self.sock = s
            self._set_status(f"Connected to {ip}:{port}", "#2ecc71")
            self.connect_btn.configure(text="Disconnect")
            self.root.focus_set()  # move focus off the entry so keys work
        except OSError as e:
            self.sock = None
            self._set_status(f"Failed: {e}", "#e74c3c")

    def disconnect(self, reason="Disconnected"):
        if self.sock:
            try:
                # Send a neutral packet so the bot doesn't keep holding inputs
                self.sock.sendall(struct.pack(struct_format, 0, 0, 0, 0, 0, 0, 0))
            except OSError:
                pass
            try:
                self.sock.close()
            except OSError:
                pass
        self.sock = None
        self.connect_btn.configure(text="Connect")
        self._set_status(reason, "#e74c3c")

    def _set_status(self, text, color):
        self.status.configure(text=text, fg=color)

    def _tick(self):
        if self.sock:
            try:
                data = struct.pack(struct_format, *self.build_packet())
                self.sock.sendall(data)
            except OSError as e:
                self.disconnect(f"Lost connection: {e}")
        self.root.after(int(1000 / SEND_HZ), self._tick)

    def close(self):
        self.disconnect()
        self.root.destroy()


if __name__ == "__main__":
    root = tk.Tk()
    VirtualController(root)
    root.mainloop()
