"""Camera viewer for the camera_stream program.

Reads the camera pictures the board sends over USB and shows them live in your browser,
with the mic level as a bar underneath. Only needs pyserial (PlatformIO already has it).

Run it with PlatformIO's Python:
    ~/.platformio/penv/bin/python tools/cam_viewer.py
Optional: give the serial port yourself, e.g.  ... cam_viewer.py /dev/cu.usbmodem5CE50124241
Stop it with Ctrl+C.
"""
import glob
import http.server
import json
import socketserver
import struct
import sys
import threading
import time
import webbrowser

import serial

BAUD = 2_000_000
MAGIC = b"CAMF"
HTTP_PORT = 8765

latest = {"jpeg": None, "mic": 0, "count": 0, "fps": 0.0}
lock = threading.Lock()


def find_port():
    if len(sys.argv) > 1:
        return sys.argv[1]
    ports = sorted(glob.glob("/dev/cu.usbmodem*") + glob.glob("/dev/cu.wchusbserial*") +
                   glob.glob("/dev/cu.usbserial*") + glob.glob("/dev/ttyACM*") + glob.glob("/dev/ttyUSB*"))
    if not ports:
        sys.exit("No board found. Plug the USB cable into the board's UART port and try again.")
    return ports[0]


def parse(buf):
    """Takes bytes, returns (list of (jpeg, mic) frames, leftover bytes)."""
    frames = []
    while True:
        i = buf.find(MAGIC)
        if i < 0:
            return frames, buf[-3:]               # keep a possible partial "CAM"
        if len(buf) < i + 10:
            return frames, buf[i:]
        length, mic = struct.unpack_from("<IH", buf, i + 4)
        if length > 200_000:                       # not a real frame, skip this marker
            buf = buf[i + 4:]
            continue
        end = i + 10 + length
        if len(buf) < end:
            return frames, buf[i:]
        frames.append((bytes(buf[i + 10:end]), mic))
        buf = buf[end:]


def reader(port):
    ser = serial.Serial()
    ser.port, ser.baudrate, ser.timeout = port, BAUD, 0.2
    ser.dtr = False                                # do not reset the board when opening
    ser.rts = False
    ser.open()
    print(f"Listening on {port} at {BAUD} baud")
    buf = b""
    t0, n = time.time(), 0
    while True:
        buf += ser.read(max(1, ser.in_waiting))
        frames, buf = parse(buf)
        for jpeg, mic in frames:
            n += 1
            with lock:
                latest["jpeg"], latest["mic"] = jpeg, mic
                latest["count"] += 1
        if time.time() - t0 >= 1:
            with lock:
                latest["fps"] = n / (time.time() - t0)
            t0, n = time.time(), 0


PAGE = b"""<!doctype html><meta name=viewport content="width=device-width,initial-scale=1">
<title>Board camera</title>
<style>body{margin:0;background:#111;color:#eee;font:15px system-ui;display:flex;flex-direction:column;align-items:center;gap:12px;padding:16px}
img{width:min(640px,95vw);image-rendering:pixelated;border-radius:8px;background:#000}
.bar{width:min(640px,95vw);height:18px;background:#333;border-radius:9px;overflow:hidden}
.bar div{height:100%;width:0;background:#3c3;transition:width .1s}</style>
<img src="/stream" alt="camera">
<div class=bar><div id=mic></div></div>
<div id=info>waiting for the board...</div>
<script>
setInterval(async()=>{try{const s=await (await fetch('/stats')).json();
const p=Math.min(100,s.mic/10);const m=document.getElementById('mic');m.style.width=p+'%';
m.style.background=p<50?'#3c3':p<80?'#ec3':'#e33';
document.getElementById('info').textContent=`${s.fps.toFixed(1)} fps   mic ${s.mic}   frames ${s.count}`}catch(e){}},150)
</script>"""


class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def do_GET(self):
        if self.path == "/":
            self.send_response(200)
            self.send_header("Content-Type", "text/html")
            self.end_headers()
            self.wfile.write(PAGE)
        elif self.path == "/stats":
            with lock:
                body = json.dumps({"mic": latest["mic"], "fps": latest["fps"], "count": latest["count"]}).encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.end_headers()
            self.wfile.write(body)
        elif self.path == "/stream":
            self.send_response(200)
            self.send_header("Content-Type", "multipart/x-mixed-replace; boundary=frame")
            self.end_headers()
            seen = -1
            try:
                while True:
                    with lock:
                        jpeg, count = latest["jpeg"], latest["count"]
                    if jpeg and count != seen:
                        seen = count
                        self.wfile.write(b"--frame\r\nContent-Type: image/jpeg\r\nContent-Length: "
                                         + str(len(jpeg)).encode() + b"\r\n\r\n" + jpeg + b"\r\n")
                    time.sleep(0.02)
            except (BrokenPipeError, ConnectionResetError):
                pass
        else:
            self.send_error(404)


def main():
    port = find_port()
    threading.Thread(target=reader, args=(port,), daemon=True).start()
    socketserver.ThreadingTCPServer.allow_reuse_address = True
    server = socketserver.ThreadingTCPServer(("127.0.0.1", HTTP_PORT), Handler)
    server.daemon_threads = True
    url = f"http://localhost:{HTTP_PORT}"
    print(f"Open {url}  (Ctrl+C to stop)")
    webbrowser.open(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nbye")


if __name__ == "__main__":
    main()
