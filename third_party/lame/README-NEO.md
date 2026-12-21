# LAME 3.100 (MP3 encoder)

The encoder behind REDLINE SYNTH's EXPORT .MP3.

- Upstream: LAME 3.100, https://lame.sourceforge.io/ (`lame-3.100.tar.gz`, SHA-256 `ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e`)
- License: GNU LGPL 2 or later (see `COPYING` and `LICENSE`).
- What is here: the unmodified `libmp3lame/*.c` and `*.h` files (without the optional SSE sources, NASM code and mpglib decoder; only the `vector/lame_intrin.h` header is kept, because `fft.c` includes it) and `include/lame.h`.
- `config.h` is hand-written (the upstream one comes from autotools). `CMakeLists.txt` builds a static library, `mp3lame`.
