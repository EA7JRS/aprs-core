# aprs-core · SelfTests de conformidad en PC (host libc; los firmwares usan además src/mini.c en freestanding)
CC ?= gcc
CFLAGS ?= -I src -O2 -Wall -Wextra -Wno-unused-parameter
CORE = src/aprs_fmt.c src/ax25.c src/fx25.c src/il2p.c src/rs8.c
test: | build
	$(CC) $(CFLAGS) -o build/selftest test/selftest.c $(CORE) -lm
	./build/selftest
	$(CC) $(CFLAGS) -o build/cwkeyer_test test/cwkeyer_test.c src/cwkeyer.c
	./build/cwkeyer_test
	$(CC) $(CFLAGS) -o build/adsp_test test/adsp_test.c src/adsp.c -lm
	./build/adsp_test
	$(CC) $(CFLAGS) -o build/geo_test test/geo_test.c src/geo.c -lm
	./build/geo_test
build:
	mkdir -p build
.PHONY: test
