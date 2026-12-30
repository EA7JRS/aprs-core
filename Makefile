# aprs-core · SelfTests de conformidad en PC (host libc; los firmwares usan además src/mini.c en freestanding)
CC ?= gcc
CFLAGS ?= -I src -O2 -Wall -Wextra -Wno-unused-parameter
SAN = -I src -g -O1 -Wall -Wextra -Wno-unused-parameter -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all
CORE = src/aprs_fmt.c src/ax25.c src/fx25.c src/il2p.c
test: | build
	$(CC) $(CFLAGS) -o build/selftest test/selftest.c $(CORE) -lm
	./build/selftest
	$(CC) $(CFLAGS) -o build/vectors_test test/vectors_test.c $(CORE) -lm
	./build/vectors_test vectors/aprs.tsv
	$(CC) $(CFLAGS) -o build/rules_test test/rules_test.c src/aprs_rules.c
	./build/rules_test vectors/rules.tsv
	$(CC) $(CFLAGS) -o build/cwkeyer_test test/cwkeyer_test.c src/cwkeyer.c
	./build/cwkeyer_test
	$(CC) $(CFLAGS) -o build/cwdec_nav_test test/cwdec_nav_test.c src/cwdec.c -lm
	./build/cwdec_nav_test
	$(CC) $(CFLAGS) -o build/cwdec_pitch_test test/cwdec_pitch_test.c src/cwdec.c -lm
	./build/cwdec_pitch_test
	$(CC) $(CFLAGS) -o build/adsp_test test/adsp_test.c src/adsp.c -lm
	./build/adsp_test
	$(CC) $(CFLAGS) -o build/geo_test test/geo_test.c src/geo.c -lm
	./build/geo_test
	$(CC) $(CFLAGS) -DGEO_FMATH -o build/geo_fmath_test test/geo_test.c src/geo.c src/fmath.c -lm
	./build/geo_fmath_test
	$(CC) $(CFLAGS) -o build/hf_aprs_test test/hf_aprs_test.c src/hf_aprs.c
	./build/hf_aprs_test vectors/hf_aprs.tsv
# Con vigilancia de memoria y desbordamientos, y con char con y sin signo (las radios ARM y C-SKY lo tienen sin signo)
seguro: | build
	for c in signed unsigned; do \
		$(CC) $(SAN) -f$$c-char -o build/vectors_$$c test/vectors_test.c $(CORE) -lm && ./build/vectors_$$c vectors/aprs.tsv && \
		$(CC) $(SAN) -f$$c-char -o build/rules_$$c test/rules_test.c src/aprs_rules.c && ./build/rules_$$c vectors/rules.tsv && \
		$(CC) $(SAN) -f$$c-char -o build/fuzz_$$c test/fuzz.c $(CORE) -lm && ./build/fuzz_$$c 200000 || exit 1; done
	$(CC) $(SAN) -o build/cwdec_nav_san test/cwdec_nav_test.c src/cwdec.c -lm && ./build/cwdec_nav_san
	$(CC) $(SAN) -o build/cwdec_pitch_san test/cwdec_pitch_test.c src/cwdec.c -lm && ./build/cwdec_pitch_san
# Los módulos enlazan en una radio sin biblioteca de C (solo libgcc)
AR = arm-none-eabi-gcc
ARM = -mcpu=cortex-m4 -mthumb -Os -ffreestanding -fno-builtin -nostdlib -I src -isystem test/libre
enlace: | build
	$(AR) $(ARM) -Wl,-e,todo -Wl,--no-undefined -o build/enlace.elf test/enlace.c $(CORE) src/aprs_rules.c src/geo.c src/fmath.c src/cwkeyer.c src/cwdec.c src/adsp.c src/rs8.c src/mini.c -lgcc
build:
	mkdir -p build
.PHONY: test seguro enlace
