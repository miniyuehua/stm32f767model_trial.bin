#!/usr/bin/env python3
"""
RTT terminal monitor for cmakef767ing.

Reads SEGGER RTT channel 0 from the OpenOCD RTT TCP server and prints it
to the terminal in real time. OpenOCD must already be running, e.g.:

    openocd -f interface/stlink.cfg -f target/stm32f7x.cfg \
      -c "init; rtt setup 0x20000000 0x10000 {SEGGER RTT}; \
          rtt start; rtt server start 9090 0"

Usage:
    python tools/rtt_monitor.py
    python tools/rtt_monitor.py --host 127.0.0.1 --port 9090
    python tools/rtt_monitor.py --timestamp --log rtt.log
    python tools/rtt_monitor.py --no-color

On startup the script re-syncs OpenOCD's RTT pointer (rtt stop/start) via
its telnet control port (default 4444) using a raw socket -- telnet.exe is
NOT required. This fixes the "no output after target reset" problem. Disable
with --no-resync if OpenOCD is not running the RTT server.

Press Ctrl+C to quit.
"""

import argparse
import datetime as _dt
import socket
import sys
import time

RECONNECT_DELAY = 1.0          # seconds between reconnection attempts
RECV_SIZE = 4096
LINE_BUFFER_LIMIT = 8192       # guard against a never-ending binary stream

# ANSI colors (only used when --color is active and stdout is a TTY)
_C = {
    "reset": "\033[0m",
    "dim": "\033[2m",
    "cyan": "\033[36m",
    "green": "\033[32m",
    "yellow": "\033[33m",
}


def colorize(line: str, enabled: bool) -> str:
    if not enabled:
        return line
    if "[BOOT]" in line:
        return f"{_C['cyan']}{line}{_C['reset']}"
    if "[KEY]" in line:
        return f"{_C['green']}{line}{_C['reset']}"
    if "error" in line.lower() or "warn" in line.lower():
        return f"{_C['yellow']}{line}{_C['reset']}"
    return line


def resync_rtt(ctl_host: str, ctl_port: int) -> bool:
    """Re-sync OpenOCD RTT via its telnet control port using a raw socket.

    After a target reset, OpenOCD's cached RTT read pointer can go stale, so
    no new data is forwarded to the RTT TCP server. `rtt stop` + `rtt start`
    re-reads the control block and restores the stream. No telnet.exe needed.
    """
    try:
        with socket.create_connection((ctl_host, ctl_port), timeout=3.0) as sock:
            sock.settimeout(0.8)
            try:
                sock.recv(8192)  # greeting
            except socket.timeout:
                pass
            for cmd in (b"rtt stop\n", b"rtt start\n"):
                sock.sendall(cmd)
                time.sleep(0.15)
                try:
                    while sock.recv(8192):
                        pass
                except socket.timeout:
                    pass
        return True
    except OSError:
        return False


def stream_rtt(host: str, port: int, timestamp: bool, color: bool,
               log_path: str | None, resync: bool, ctl_host: str,
               ctl_port: int) -> None:
    """Connect to the RTT TCP server and print lines until interrupted."""
    log = open(log_path, "a", encoding="utf-8", buffering=1) if log_path else None
    pending = bytearray()

    if resync:
        ok = resync_rtt(ctl_host, ctl_port)
        note = "RTT re-synced" if ok else "RTT control port unreachable; continuing"
        print(f"-- {note} ({ctl_host}:{ctl_port}) --", flush=True)

    try:
        while True:
            try:
                with socket.create_connection((host, port), timeout=3.0) as sock:
                    sock.settimeout(0.5)
                    if color:
                        print(f"{_C['dim']}-- RTT connected {host}:{port} "
                              f"(Ctrl+C to quit) --{_C['reset']}", flush=True)
                    else:
                        print(f"-- RTT connected {host}:{port} (Ctrl+C to quit) --",
                              flush=True)

                    while True:
                        try:
                            chunk = sock.recv(RECV_SIZE)
                        except socket.timeout:
                            continue
                        if not chunk:
                            raise ConnectionError("server closed connection")

                        pending.extend(chunk)
                        # Emit complete lines; keep the trailing partial line.
                        while b"\n" in pending:
                            raw, _, pending = pending.partition(b"\n")
                            text = raw.decode("utf-8", errors="replace").rstrip("\r")
                            stamp = ""
                            if timestamp:
                                stamp = _dt.datetime.now().strftime("[%H:%M:%S.%f")[:-3] + "] "
                            out = stamp + colorize(text, color)
                            print(out, flush=True)
                            if log:
                                log.write(stamp + text + "\n")

                        if len(pending) > LINE_BUFFER_LIMIT:
                            # No newline for a long time: flush as one blob.
                            text = pending.decode("utf-8", errors="replace")
                            stamp = ""
                            if timestamp:
                                stamp = _dt.datetime.now().strftime("[%H:%M:%S.%f")[:-3] + "] "
                            print(colorize(text, color), end="", flush=True)
                            if log:
                                log.write(stamp + text)
                            pending.clear()

            except (ConnectionError, OSError) as exc:
                print(f"-- RTT link down ({exc}); retrying in {RECONNECT_DELAY:g}s --",
                      file=sys.stderr, flush=True)
                time.sleep(RECONNECT_DELAY)
    except KeyboardInterrupt:
        print("\n-- RTT monitor stopped --", flush=True)
    finally:
        if log:
            log.close()


def main() -> None:
    ap = argparse.ArgumentParser(description="Print SEGGER RTT channel 0 to terminal")
    ap.add_argument("--host", default="127.0.0.1", help="RTT server host (default: 127.0.0.1)")
    ap.add_argument("--port", type=int, default=9090, help="RTT server port (default: 9090)")
    ap.add_argument("--timestamp", action="store_true", help="prefix each line with a timestamp")
    ap.add_argument("--no-color", dest="color", action="store_false",
                    help="disable ANSI colors")
    ap.set_defaults(color=True)
    ap.add_argument("--log", metavar="FILE", help="also append output to FILE")
    ap.add_argument("--ctl-host", default="127.0.0.1",
                    help="OpenOCD control (telnet) host, default 127.0.0.1")
    ap.add_argument("--ctl-port", type=int, default=4444,
                    help="OpenOCD control (telnet) port, default 4444")
    ap.add_argument("--no-resync", dest="resync", action="store_false",
                    help="skip the startup RTT re-sync (rtt stop/start)")
    ap.set_defaults(resync=True)
    args = ap.parse_args()

    color = args.color and sys.stdout.isatty()
    stream_rtt(args.host, args.port, args.timestamp, color, args.log,
               args.resync, args.ctl_host, args.ctl_port)


if __name__ == "__main__":
    main()
