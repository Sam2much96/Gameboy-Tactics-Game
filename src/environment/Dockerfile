# The game's environment: GBDK-2020 to build the Game Boy ROM, binjgb to play it in the browser,
# and PyBoy so models and judges can run the ROM headless and take screenshots.
FROM ubuntu:24.04

# xvfb, xauth and Mesa give the judges a virtual display with software OpenGL.
RUN apt-get update && apt-get install -y --no-install-recommends \
      ca-certificates curl git bash make python3 python3-pip python3-pil \
      xvfb xauth libgl1-mesa-dri \
 && rm -rf /var/lib/apt/lists/*

# GBDK-2020, in /opt/gbdk where the Makefile looks for it on Linux; lcc, png2asset and friends on PATH.
ARG GBDK_VERSION=4.5.0
RUN curl -fsSL "https://github.com/gbdk-2020/gbdk-2020/releases/download/${GBDK_VERSION}/gbdk-linux64.tar.gz" | tar -xz -C /opt \
 && /opt/gbdk/bin/lcc -v
ENV GBDK_HOME=/opt/gbdk
ENV PATH="/opt/gbdk/bin:${PATH}"

# binjgb (MIT), a WebAssembly Game Boy emulator, and its embeddable page (from GB Studio, MIT), pinned to one commit.
ARG BINJGB_COMMIT=6c04827f63d272f32afd86138a8e7262b3800344
RUN mkdir -p /opt/binjgb && cd /opt/binjgb \
 && for f in docs/binjgb.js docs/binjgb.wasm docs/simple.js docs/simple.css docs/LICENSE.gbstudio LICENSE; do \
      curl -fsSL -o "$(basename "$f")" "https://raw.githubusercontent.com/binji/binjgb/${BINJGB_COMMIT}/$f"; \
    done

# PyBoy, a Game Boy emulator for Python: `python3 -c 'from pyboy import PyBoy; p = PyBoy("my_game.gb", window="null"); ...'`.
ARG PYBOY_VERSION=2.9.0
RUN pip install --no-cache-dir --break-system-packages "pyboy==${PYBOY_VERSION}" \
 && python3 -c 'import pyboy'
