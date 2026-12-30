FROM python:3.12-slim-bookworm@sha256:632b142d1919e68b62ff253ce73cec78dc0ea7ae7809f096f50e36311ac3d0b2
WORKDIR /app
ADD --checksum=sha256:35681b4f1910a95f51a592ad9701f059ff60d2902ad94df9e1ad7ee59ab6b7ca https://registry.npmjs.org/esp-web-tools/-/esp-web-tools-10.5.2.tgz /tmp/tools.tgz
RUN tar xzf /tmp/tools.tgz --strip-components=1 package/dist/web package/LICENSE
COPY server.py index.html ./
CMD ["python", "-B", "-u", "server.py"]
