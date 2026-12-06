# Banco de pruebas en host del firmware SMA-LAMP (gcc). Uso: make -C tests/host -f pruebas.mk
# Compila el firmware real de src/ (drivers incluidos) contra mock/xc.h.
RAIZ    := ../..
CC      ?= gcc
CFLAGS  := -std=c99 -Wall -Wextra -Wpedantic -Wno-unknown-pragmas -Wshadow -Werror -g \
           -Imock -I$(RAIZ)/include -I$(RAIZ)/lib $(CFLAGS_EXTRA)
FUENTES := $(shell find $(RAIZ)/src -name '*.c' | sort) mock/sim.c
TESTS   := TEST_BLINK TEST_TIMER TEST_UART TEST_PWM TEST_SPI TEST_ADC TEST_I2C TEST_EEPROM TEST_PROTOCOL

.PHONY: all run configs clean
all: run configs

build/test_firmware: test_firmware.c $(FUENTES) $(wildcard $(RAIZ)/include/*/*.h $(RAIZ)/include/*/*/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) -Dmain=fw_main -c $(RAIZ)/src/main.c -o build/fw_main.o
	$(CC) $(CFLAGS) -o $@ test_firmware.c build/fw_main.o $(filter-out %/main.c,$(FUENTES)) -lm

run: build/test_firmware
	./build/test_firmware

# Comprueba que las 9 configuraciones -DTEST_* compilan (no se ejecutan: son bucles infinitos)
configs:
	@mkdir -p build
	@for t in $(TESTS); do \
	  $(CC) $(CFLAGS) -D$$t -c $(RAIZ)/src/tests/pruebas_sistema.c -o build/$$t.o && \
	  $(CC) $(CFLAGS) -D$$t -Dmain=fw_main -c $(RAIZ)/src/main.c -o build/main_$$t.o && echo "  $$t: compila OK" || exit 1; \
	done

clean:
	rm -rf build
