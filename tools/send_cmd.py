#!/usr/bin/env python3
"""
send_cmd.py — Host-side test tool for TextWall16Seg master/slave firmware.

Usage:
    python3 send_cmd.py <port> <command> [args...]

Commands:
    ping                           -- Send a PING, print ACK
    clear <target> <row>           -- Clear row (row=255 for all)
    text  <target> <row> <offset> <string>
    scroll <target> <row> <dir:L|R> <speed_ms> <string>
    brightness <target> <row> <0..15>
    mode <target> <row> <0..3>     -- 0=static 1=scroll_l 2=scroll_r 3=rotate
    raw <target> <row> <start> <ic1,ic2 ic1,ic2 ...>
    reset <target>

<target>: slave bitmask in hex (e.g. 0x0001=slave0, 0xFFFF=broadcast)

Examples:
    python3 send_cmd.py /dev/ttyACM0 ping
    python3 send_cmd.py /dev/ttyACM0 text 0xFFFF 0 0 "HELLO WORLD"
    python3 send_cmd.py /dev/ttyACM0 scroll 0x0001 0 L 150 "TODAYS SPECIAL: PASTA 12.50"
    python3 send_cmd.py /dev/ttyACM0 brightness 0xFFFF 255 8
    python3 send_cmd.py /dev/ttyACM0 raw 0x0001 0 0 "A0,20 B1,11"
"""

import serial
import struct
import sys
import time

# ---- Protocol constants ------------------------------------------------

SOF       = 0xAA
ACK_SOF   = 0xBB

CMD_SET_TEXT        = 0x01
CMD_SET_SCROLL      = 0x02
CMD_CLEAR           = 0x03
CMD_SET_BRIGHTNESS  = 0x04
CMD_RAW_SEGMENTS    = 0x05
CMD_SET_MODE        = 0x06
CMD_PING            = 0x07
CMD_GET_STATUS      = 0x08
CMD_RESET           = 0xFF

STATUS_NAMES = {
    0x00: "ACK",
    0x01: "NAK_CRC",
    0x02: "NAK_UNKNOWN_CMD",
    0x03: "NAK_SLAVE_TIMEOUT",
    0x04: "NAK_BAD_PARAM",
}

# ---- CRC-8/MAXIM -------------------------------------------------------

def crc8_maxim(data: bytes) -> int:
    crc = 0
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ 0x8C if (crc & 1) else (crc >> 1)
    return crc

# ---- Packet builder ----------------------------------------------------

def build_packet(cmd: int, target_mask: int, payload: bytes) -> bytes:
    """Build a host→master packet: [SOF][CMD][MASK_HI][MASK_LO][LEN][PAYLOAD][CRC8]"""
    body = struct.pack(">BHB", cmd, target_mask, len(payload)) + payload
    crc  = crc8_maxim(body)
    return bytes([SOF]) + body + bytes([crc])

# ---- ACK reader --------------------------------------------------------

def read_ack(ser: serial.Serial, timeout: float = 1.0) -> tuple[int, int]:
    """Read an ACK packet from the serial port. Returns (cmd_echo, status)."""
    ser.timeout = timeout
    buf = b""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        b = ser.read(1)
        if not b:
            continue
        buf += b
        if len(buf) == 1 and buf[0] != ACK_SOF:
            buf = b""  # resync
            continue
        if len(buf) == 4:
            sof, cmd_echo, status, crc = buf
            body = bytes([cmd_echo, status])
            if crc == crc8_maxim(body):
                return cmd_echo, status
            else:
                print(f"  [warn] ACK CRC mismatch (got {crc:#04x}, expected {crc8_maxim(body):#04x})")
                buf = b""
    raise TimeoutError("No ACK received within timeout")

# ---- Command helpers ---------------------------------------------------

def send_and_print(ser: serial.Serial, cmd: int, target: int, payload: bytes, label: str):
    pkt = build_packet(cmd, target, payload)
    print(f"  → Sending {label}: {pkt.hex(' ')}")
    ser.write(pkt)
    try:
        cmd_echo, status = read_ack(ser)
        status_str = STATUS_NAMES.get(status, f"0x{status:02X}")
        print(f"  ← ACK: cmd=0x{cmd_echo:02X} status={status_str}")
    except TimeoutError as e:
        print(f"  ← {e}")

# ---- CLI dispatcher ----------------------------------------------------

def run(port: str, args: list[str]):
    if not args:
        print(__doc__)
        sys.exit(1)

    command = args[0].lower()

    if command == "ping":
        with serial.Serial(port, 115200, timeout=1) as ser:
            send_and_print(ser, CMD_PING, 0xFFFF, b"", "PING")
        return

    if len(args) < 2:
        print("Error: missing <target> argument")
        sys.exit(1)

    target = int(args[1], 0)  # accepts 0xFFFF or decimal

    with serial.Serial(port, 115200, timeout=1) as ser:

        if command == "reset":
            send_and_print(ser, CMD_RESET, target, b"", "RESET")

        elif command == "clear":
            row = int(args[2]) if len(args) > 2 else 255
            send_and_print(ser, CMD_CLEAR, target, bytes([row]), f"CLEAR row={row}")

        elif command == "text":
            if len(args) < 6:
                print("Usage: text <target> <row> <offset> <string>")
                sys.exit(1)
            row    = int(args[2])
            offset = int(args[3])
            text   = args[4].encode("ascii", errors="replace")
            payload = bytes([row, offset]) + text
            send_and_print(ser, CMD_SET_TEXT, target, payload,
                           f"SET_TEXT row={row} offset={offset} '{args[4]}'")

        elif command == "scroll":
            if len(args) < 7:
                print("Usage: scroll <target> <row> <L|R> <speed_ms> <string>")
                sys.exit(1)
            row      = int(args[2])
            dir_byte = 0 if args[3].upper() == "L" else 1
            speed    = int(args[4])
            text     = args[5].encode("ascii", errors="replace")
            payload  = bytes([row, dir_byte]) + struct.pack(">H", speed) + text
            send_and_print(ser, CMD_SET_SCROLL, target, payload,
                           f"SET_SCROLL row={row} dir={args[3]} speed={speed}ms '{args[5]}'")

        elif command == "brightness":
            if len(args) < 5:
                print("Usage: brightness <target> <row> <level 0-15>")
                sys.exit(1)
            row   = int(args[2])
            level = int(args[3]) & 0x0F
            send_and_print(ser, CMD_SET_BRIGHTNESS, target, bytes([row, level]),
                           f"SET_BRIGHTNESS row={row} level={level}")

        elif command == "mode":
            if len(args) < 5:
                print("Usage: mode <target> <row> <0..3>")
                sys.exit(1)
            row  = int(args[2])
            mode = int(args[3]) & 0x0F
            send_and_print(ser, CMD_SET_MODE, target, bytes([row, mode]),
                           f"SET_MODE row={row} mode={mode}")

        elif command == "raw":
            # raw <target> <row> <start> <ic1hex,ic2hex ...>
            if len(args) < 6:
                print("Usage: raw <target> <row> <digit_start> <ic1,ic2 ic1,ic2 ...>")
                sys.exit(1)
            row   = int(args[2])
            start = int(args[3])
            pairs = []
            for pair_str in args[4:]:
                parts = pair_str.split(",")
                if len(parts) != 2:
                    print(f"  Bad pair '{pair_str}' — expected 'ic1hex,ic2hex'")
                    sys.exit(1)
                pairs.append((int(parts[0], 16), int(parts[1], 16)))
            count = len(pairs)
            data  = b"".join(bytes([ic1, ic2]) for ic1, ic2 in pairs)
            payload = bytes([row, start, count]) + data
            send_and_print(ser, CMD_RAW_SEGMENTS, target, payload,
                           f"RAW_SEGMENTS row={row} start={start} count={count}")

        elif command == "status":
            send_and_print(ser, CMD_GET_STATUS, target, b"", "GET_STATUS")

        else:
            print(f"Unknown command: {command}")
            print(__doc__)
            sys.exit(1)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    run(sys.argv[1], sys.argv[2:])
