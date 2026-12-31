CFLAGS = -Wall -Wextra -O2 -pthread
P = bin/eczane_srv bin/yazici_srv bin/kiosk_ui bin/watchdog
all: $(P)
bin/%: src/%.c src/ortak.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $< -o $@
