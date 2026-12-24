# aprs-core · SelfTest de conformidad en PC (host libc; los firmwares usan además src/mini.c en freestanding)
CC ?= gcc
CORE = src/aprs_fmt.c src/ax25.c src/fx25.c src/il2p.c src/rs8.c
test: | build
	$(CC) -I src -O2 -Wall -Wextra -Wno-unused-parameter -o build/selftest test/selftest.c $(CORE) -lm
	./build/selftest
build:
	mkdir -p build
.PHONY: test
