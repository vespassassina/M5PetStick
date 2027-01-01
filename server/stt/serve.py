"""Speech to text for the Hub: Parakeet English behind an OpenAI-style door.

POST /v1/audio/transcriptions, multipart with `file` (16-bit mono WAV) -> {"text": ...}
GET /health -> ok
Nothing is written to disk and nothing leaves the machine.
"""

import array
import io
import json
import os
import pathlib
import sys
import threading
import wave
from email import policy
from email.parser import BytesParser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

MOST = 2 * 1024 * 1024  # bytes of one request: a minute of 16 kHz, far more than the stick sends


def file_part(content_type, body):
    head = b"Content-Type: " + content_type.encode("latin-1") + b"\r\n\r\n"
    message = BytesParser(policy=policy.default).parsebytes(head + body)
    for part in message.iter_parts():
        if part.get_param("name", header="content-disposition") == "file":
            return part.get_payload(decode=True)
    raise ValueError("no file")


def samples_of(data):
    with wave.open(io.BytesIO(data)) as w:
        if w.getnchannels() != 1 or w.getsampwidth() != 2:
            raise ValueError("16-bit mono WAV only")
        pcm = array.array("h", w.readframes(w.getnframes()))
        if sys.byteorder == "big":
            pcm.byteswap()
        return w.getframerate(), [s / 32768 for s in pcm]


def server(address, recognise):
    one_at_a_time = threading.Lock()

    class Handler(BaseHTTPRequestHandler):
        timeout = 20

        def reply(self, code, value):
            body = json.dumps(value).encode()
            self.send_response(code)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            self.reply(*((200, "ok") if self.path == "/health" else (404, "no")))

        def do_POST(self):
            if self.path != "/v1/audio/transcriptions":
                return self.reply(404, "no")
            length = self.headers.get("Content-Length", "")
            if not length.isdigit() or int(length) > MOST:
                # read it away so the sender gets the answer, not a broken pipe
                left = min(int(length), 4 * MOST) if length.isdigit() else 0
                while left > 0 and (got := self.rfile.read(min(left, 65536))):
                    left -= len(got)
                return self.reply(413, {"error": "too big"})
            body = self.rfile.read(int(length))
            try:
                rate, samples = samples_of(file_part(self.headers.get("Content-Type", ""), body))
            except (ValueError, EOFError, wave.Error) as e:
                return self.reply(400, {"error": str(e)})
            with one_at_a_time:
                text = recognise(rate, samples)
            self.reply(200, {"text": text.strip()})

    return ThreadingHTTPServer(address, Handler)


def parakeet(folder, threads):
    import numpy
    import sherpa_onnx

    def one(pattern):
        return str(next(pathlib.Path(folder).glob(pattern)))

    model = sherpa_onnx.OfflineRecognizer.from_transducer(
        encoder=one("encoder*.onnx"),
        decoder=one("decoder*.onnx"),
        joiner=one("joiner*.onnx"),
        tokens=one("tokens.txt"),
        num_threads=threads,
        model_type="nemo_transducer",
    )

    def recognise(rate, samples):
        stream = model.create_stream()
        stream.accept_waveform(rate, numpy.array(samples, dtype=numpy.float32))
        model.decode_stream(stream)
        return stream.result.text

    return recognise


if __name__ == "__main__":
    recognise = parakeet(os.environ.get("MODEL", "/model"), int(os.environ.get("THREADS", "2")))
    server(("0.0.0.0", int(os.environ.get("PORT", "8096"))), recognise).serve_forever()
