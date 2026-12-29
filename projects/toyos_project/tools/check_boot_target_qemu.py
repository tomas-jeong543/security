"""QEMU VGA-based observation of boot-boundary gates, not host-only CRC tests."""
import argparse
import json
from pathlib import Path
import socket
import struct
import subprocess
import tempfile
import time
from boot_target_image import config, check_image

def qmp_request(stream, command, args=None):
    packet = {"execute": command}
    if args is not None:
        packet["arguments"] = args
    stream.write((json.dumps(packet)+"\n").encode())
    stream.flush()
    while True:
        line = stream.readline()
        if not line:
            raise RuntimeError("QMP disconnected")
        reply = json.loads(line)
        if "error" in reply:
            raise RuntimeError(str(reply["error"]))
        if "return" in reply:
            return reply["return"]

def run_case(qemu, directory, image, expected, timeout):
    case_path = directory/"case.img"
    case_path.write_bytes(image)
    sock_path = directory/"monitor.sock"
    dump_path = directory/"vga.bin"
    if sock_path.exists():
        sock_path.unlink()
    process = subprocess.Popen([qemu, "-machine", "pc", "-m", "32M",
        "-drive", f"file={case_path},format=raw,if=ide", "-boot", "c",
        "-display", "none", "-serial", "none", "-monitor", "none",
        "-qmp", f"unix:{sock_path},server=on,wait=off", "-no-reboot", "-no-shutdown"],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    last = ""
    deadline = time.monotonic()+timeout
    try:
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as conn:
            conn.settimeout(timeout)
            while True:
                if process.poll() is not None:
                    raise RuntimeError("QEMU stopped: "+process.stderr.read().decode(errors="replace"))
                try:
                    conn.connect(str(sock_path))
                    break
                except (FileNotFoundError, ConnectionRefusedError):
                    if time.monotonic() >= deadline:
                        raise TimeoutError("QMP startup")
                    time.sleep(0.05)
            with conn.makefile("rwb") as stream:
                greeting = json.loads(stream.readline())
                if "QMP" not in greeting:
                    raise RuntimeError("invalid QMP greeting")
                qmp_request(stream, "qmp_capabilities")
                while time.monotonic() < deadline:
                    dump_path.unlink(missing_ok=True)
                    result = qmp_request(stream, "human-monitor-command", {
                        "command-line": f'pmemsave 0xb8000 4000 "{dump_path}"'})
                    if not dump_path.exists():
                        raise RuntimeError("VGA read failed: "+str(result))
                    text = dump_path.read_bytes()[::2]
                    last = text.decode("ascii", errors="replace")
                    last = "\n".join(last[i:i+80].rstrip() for i in range(0,len(last),80))
                    if expected in last:
                        print("QEMU PASS:", expected)
                        return
                    # Neither an unrelated error nor false TODO success can pass.
                    time.sleep(0.15)
        raise AssertionError(f"expected {expected!r}; last VGA:\n{last}")
    finally:
        if process.poll() is None:
            process.terminate()
            try:
                process.wait(timeout=2)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
        process.stderr.close()

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    parser.add_argument("--qemu", default="qemu-system-i386")
    parser.add_argument("--study", action="store_true")
    parser.add_argument("--timeout", type=float, default=12)
    args = parser.parse_args()
    c = config(args.directory)
    image = (args.directory/"os12-target.img").read_bytes()
    raw = check_image(c,image)
    hdr = c["BOOT_HEADER_LBA"]*c["BOOT_SECTOR_BYTES"]
    start = c["BOOT_KERNEL_LBA"]*c["BOOT_SECTOR_BYTES"]
    with tempfile.TemporaryDirectory(prefix="toyos-boot-") as tmp:
        directory = Path(tmp)
        if args.study:
            run_case(args.qemu, directory, image, "E7F", args.timeout)
            return
        run_case(args.qemu, directory, image, "BootInfo import OK - smoke kernel", args.timeout)
        for field, value in [(0, 0), (4, 0), (4, c["BOOT_KERNEL_MAX_BYTES"]+1)]:
            damaged = bytearray(image)
            struct.pack_into("<I", damaged, hdr+field, value)
            run_case(args.qemu, directory, damaged, "E06", args.timeout)
        damaged = bytearray(image)
        damaged[start+len(raw)//2] ^= 1
        run_case(args.qemu, directory, damaged, "E08", args.timeout)
if __name__ == "__main__":
    main()
