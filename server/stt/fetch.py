"""Fetches the model while the image is built, and refuses anything but the file we checked."""

import hashlib
import pathlib
import sys
import tarfile
import urllib.request

NAME = "sherpa-onnx-nemo-parakeet-unified-en-0.6b-int8-non-streaming"
URL = f"https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models/{NAME}.tar.bz2"
SHA256 = "b27b56caa981ab573c6768ba1fb54a00775b34634ac69d8950059f0b3f790eeb"

to = pathlib.Path(sys.argv[1])
to.mkdir()
archive = to / "model.tar.bz2"
urllib.request.urlretrieve(URL, archive)
with open(archive, "rb") as f:
    if hashlib.file_digest(f, "sha256").hexdigest() != SHA256:
        sys.exit("the model is not the file we expect: nothing was unpacked")
with tarfile.open(archive) as tar:
    for member in tar:
        name = pathlib.PurePosixPath(member.name).name
        if member.isfile() and not name.endswith(".wav"):  # all but the sample sounds
            member.name = name  # flat, whatever folder it came in
            tar.extract(member, to, filter="data")
archive.unlink()
