# /// script
# requires-python = ">=3.10"
# dependencies = ["python-xlib==0.33"]
# ///
import argparse
import os
import subprocess
import sys
import tempfile
import time

try:
    from Xlib import X, XK, display, protocol
    from Xlib.ext import xtest
except ImportError:  # internal mode does not need X11
    X = None

WINDOW_TIMEOUT = 15.0
FOCUS_DELAY = 0.2
SAVE_FILES = ("progress.dat", "settings.dat")


def find_window(dpy, pid):
    pid_atom = dpy.intern_atom("_NET_WM_PID")
    pending = [dpy.screen().root]
    while pending:
        window = pending.pop()
        try:
            prop = window.get_full_property(pid_atom, X.AnyPropertyType)
            if prop is not None and prop.value[0] == pid and window.get_wm_name():
                return window
            pending.extend(window.query_tree().children)
        except Exception:
            continue
    return None


def wait_for_window(dpy, pid):
    deadline = time.time() + WINDOW_TIMEOUT
    while time.time() < deadline:
        window = find_window(dpy, pid)
        if window is not None:
            return window
        time.sleep(0.2)
    return None


def keycode(dpy, name):
    code = dpy.keysym_to_keycode(XK.string_to_keysym(name))
    if code == 0:
        sys.exit(f"unknown key: {name}")
    return code


def has_focus(dpy, window):
    active = dpy.screen().root.get_full_property(dpy.intern_atom("_NET_ACTIVE_WINDOW"), X.AnyPropertyType)
    return active is not None and active.value[0] == window.id


def send(dpy, window, code, pressed):
    if not has_focus(dpy, window):
        # The window manager may refuse focus (another window is active): deliver the key to the window directly.
        kind = protocol.event.KeyPress if pressed else protocol.event.KeyRelease
        event = kind(time=X.CurrentTime, root=dpy.screen().root, window=window, same_screen=1, child=X.NONE,
                     root_x=1, root_y=1, event_x=1, event_y=1, state=0, detail=code)
        window.send_event(event, event_mask=X.KeyPressMask if pressed else X.KeyReleaseMask, propagate=False)
        dpy.sync()
        return
    window.set_input_focus(X.RevertToParent, X.CurrentTime)
    dpy.sync()
    xtest.fake_input(dpy, X.KeyPress if pressed else X.KeyRelease, code)
    dpy.sync()


def screenshot(window, path):
    subprocess.run(["import", "-window", str(window.id), path], check=True)
    print(f"saved {path}")


def run_step(dpy, window, out, step):
    parts = step.split()
    action = parts[0]
    if action == "key":
        code = keycode(dpy, parts[1])
        send(dpy, window, code, True)
        time.sleep(0.05)
        send(dpy, window, code, False)
    elif action == "hold":
        codes = [keycode(dpy, name) for name in parts[1].split("+")]
        for code in codes:
            send(dpy, window, code, True)
        time.sleep(float(parts[2]))
        for code in codes:
            send(dpy, window, code, False)
    elif action == "wait":
        time.sleep(float(parts[1]))
    elif action == "shot":
        screenshot(window, os.path.join(out, parts[1] + ".png"))
    elif action == "burst":
        count, delay = int(parts[2]), float(parts[3])
        for i in range(count):
            screenshot(window, os.path.join(out, f"{parts[1]}_{i:02d}.png"))
            time.sleep(delay)
    else:
        sys.exit(f"unknown step: {step}")


def backup_saves():
    saved = {}
    for name in SAVE_FILES:
        if os.path.exists(name):
            with open(name, "rb") as f:
                saved[name] = f.read()
    return saved


def restore_saves(saved):
    for name in SAVE_FILES:
        if name in saved:
            with open(name, "wb") as f:
                f.write(saved[name])
        elif os.path.exists(name):
            os.remove(name)


def run_internal(args):
    """Hidden window, injected input: nothing appears on the screen and the saves are never touched."""
    command = ["./diorama", "--hidden", "--out", args.out, "--size", args.size]
    if args.level:
        command += ["--level"] + args.level
    if args.map:
        command += ["--map", args.map]
    if args.file:
        command += ["--file", args.file]
    with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False) as f:
        f.write("\n".join([f"wait {args.start}"] + args.steps + ["quit"]) + "\n")
    try:
        run = subprocess.run(command + ["--script", f.name], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    finally:
        os.remove(f.name)
    print("\n".join(l for l in run.stdout.splitlines() if l.startswith(("saved", "perf"))))
    if run.returncode != 0:
        sys.exit(f"diorama exited with status {run.returncode}")


def main():
    parser = argparse.ArgumentParser(description="Drive Diorama with key presses and capture screenshots.")
    parser.add_argument("--out", default="tools/out", help="folder for screenshots")
    parser.add_argument("--start", type=float, default=None, help="seconds to wait after the window appears")
    parser.add_argument("--level", nargs=2, metavar=("WORLD", "LEVEL"), help="start directly in a level (1-based)")
    parser.add_argument("--map", metavar="WORLD", help="start directly on a world map (1-based)")
    parser.add_argument("--file", metavar="PATH", help="internal mode: play a level file (world 1 assets)")
    parser.add_argument("--window", action="store_true", help="legacy mode: visible window driven through X11")
    parser.add_argument("--internal", action="store_true", help="hidden window (default)")
    parser.add_argument("--size", default="1280x720", help="internal mode window size WxH (1920x1080 for perf)")
    parser.add_argument("--keep-settings", action="store_true", help="use your settings.dat (fullscreen breaks captures)")
    parser.add_argument("steps", nargs="+")
    args = parser.parse_args()

    os.makedirs(args.out, exist_ok=True)
    if args.start is None:
        args.start = 4.0 if args.window else 1.0
    if not args.window:
        run_internal(args)
        return
    if X is None:
        sys.exit("python-xlib missing: run with uv")
    saved = backup_saves()
    if not args.keep_settings and os.path.exists("settings.dat"):
        os.remove("settings.dat")
    command = ["./diorama"] + (["--level"] + args.level if args.level else []) + (["--map", args.map] if args.map else [])
    game = subprocess.Popen(command, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        dpy = display.Display()
        window = wait_for_window(dpy, game.pid)
        if window is None:
            sys.exit("game window not found")
        time.sleep(args.start)
        time.sleep(FOCUS_DELAY)
        for step in args.steps:
            run_step(dpy, window, args.out, step)
    finally:
        game.terminate()
        game.wait()
        restore_saves(saved)


if __name__ == "__main__":
    main()
