"""The HTTP side of serve.py, with a made-up recogniser. Standard library only."""

import io
import json
import threading
import unittest
import urllib.error
import urllib.request
import wave

import serve


def sound(samples=160, rate=16000):
    out = io.BytesIO()
    with wave.open(out, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(b"\x00\x40" * samples)
    return out.getvalue()


def upload(data, name="file"):
    head = f'--b\r\nContent-Disposition: form-data; name="{name}"; filename="v.wav"\r\n\r\n'
    return head.encode() + data + b"\r\n--b--\r\n"


class Serve(unittest.TestCase):
    def setUp(self):
        self.heard = []

        def recognise(rate, samples):
            self.heard.append((rate, len(samples), samples[0]))
            return " Feed. "

        self.server = serve.server(("127.0.0.1", 0), recognise)
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        self.url = f"http://127.0.0.1:{self.server.server_address[1]}"

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()

    def post(self, body):
        req = urllib.request.Request(
            self.url + "/v1/audio/transcriptions", body, {"Content-Type": "multipart/form-data; boundary=b"}
        )
        with urllib.request.urlopen(req, timeout=5) as r:
            return json.load(r)

    def code(self, body):
        with self.assertRaises(urllib.error.HTTPError) as e:
            self.post(body)
        e.exception.close()
        return e.exception.code

    def test_a_wav_comes_back_as_text(self):
        self.assertEqual(self.post(upload(sound())), {"text": "Feed."})
        self.assertEqual(self.heard, [(16000, 160, 0.5)])

    def test_rubbish_is_refused(self):
        self.assertEqual(self.code(upload(b"not sound")), 400)
        self.assertEqual(self.code(upload(sound(), name="other")), 400)
        self.assertEqual(self.code(upload(sound(samples=serve.MOST))), 413)
        self.assertEqual(self.heard, [])


if __name__ == "__main__":
    unittest.main()
