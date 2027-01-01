# Parakeet unified English, int8, on the processor. The model is in the image: 477 MB to fetch once.
FROM python:3.12-slim
RUN pip install --no-cache-dir sherpa-onnx==1.13.8 numpy==2.3.5
COPY fetch.py /opt/fetch.py
RUN python /opt/fetch.py /model && rm /opt/fetch.py && chmod -R a+rX /model
COPY serve.py /opt/serve.py
USER 1000:1000
EXPOSE 8096
HEALTHCHECK --interval=30s --start-period=30s CMD ["python", "-c", "import urllib.request; urllib.request.urlopen('http://127.0.0.1:8096/health', timeout=3)"]
CMD ["python", "-B", "/opt/serve.py"]
