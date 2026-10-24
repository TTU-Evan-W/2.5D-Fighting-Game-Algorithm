import vgamepad as vg

if 'gamepad' not in globals():
    gamepad = vg.VDS4Gamepad()

buttons = [
    vg.DS4_BUTTONS.DS4_BUTTON_CROSS,            # 0
    vg.DS4_BUTTONS.DS4_BUTTON_SQUARE,           # 1
    vg.DS4_BUTTONS.DS4_BUTTON_TRIANGLE,         # 2
    vg.DS4_BUTTONS.DS4_BUTTON_CIRCLE,           # 3
    vg.DS4_BUTTONS.DS4_BUTTON_SHOULDER_LEFT,    # 4
    vg.DS4_BUTTONS.DS4_BUTTON_SHOULDER_RIGHT,   # 5
    vg.DS4_BUTTONS.DS4_BUTTON_TRIGGER_LEFT,     # 6
    vg.DS4_BUTTONS.DS4_BUTTON_TRIGGER_RIGHT,    # 7
    vg.DS4_BUTTONS.DS4_BUTTON_THUMB_LEFT,       # 8
    vg.DS4_BUTTONS.DS4_BUTTON_THUMB_RIGHT,      # 9
    vg.DS4_BUTTONS.DS4_BUTTON_OPTIONS,          # 10
    vg.DS4_BUTTONS.DS4_BUTTON_SHARE,            # 11
]

special_buttons = [
    vg.DS4_SPECIAL_BUTTONS.DS4_SPECIAL_BUTTON_TOUCHPAD, # 0
    vg.DS4_SPECIAL_BUTTONS.DS4_SPECIAL_BUTTON_PS,       # 1
]

DPAD_directions = [
    vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_NONE,        # 0
    vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_NORTH,       # 1
    vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_EAST,        # 2
    vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_WEST,        # 3
    vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_SOUTH,       # 4
    vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_NORTHEAST,   # 5
    vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_NORTHWEST,   # 6
    vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_SOUTHEAST,   # 7
    vg.DS4_DPAD_DIRECTIONS.DS4_BUTTON_DPAD_SOUTHWEST,   # 8
]


def get_buttons():
    return buttons

def get_special_buttons():
    return special_buttons

def get_dpad_directions():
    return DPAD_directions

def press_button(b):
    gamepad.press_button(button=b)

def release_button(b):
    gamepad.release_button(button=b)

def press_special(s):
    gamepad.press_special_button(special_button=s)

def release_special(s):
    gamepad.release_special_button(special_button=s)

def dpad(d):
    gamepad.directional_pad(direction=d)

def l_trigger(lt):
    gamepad.left_trigger(value=lt)

def r_trigger(rt):
    gamepad.right_trigger(value=rt)

def l_trigger_float(lt):
    gamepad.left_trigger_float(value_float=lt)

def r_trigger_float(rt):
    gamepad.right_trigger_float(value_float=rt)

def left_stick(x,y):
    gamepad.left_joystick(x_value=x, y_value=y)

def left_stick_float(x,y):
    gamepad.left_joystick_float(x_value_float=x, y_value_float=y)

def right_stick(x,y):
    gamepad.right_joystick(x_value=x,y_value=y)

def right_stick_float(x,y):
    gamepad.right_joystick_float(x_value_float=x,y_value_float=y)

def update():
    gamepad.update()