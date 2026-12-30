CC ?= cc
CFLAGS = -std=c99 -Wall -Wextra -Werror -O2
test: tests/test_babb
	./tests/test_babb
tests/test_babb: core/babb.c core/babb.h tests/test_babb.c
	$(CC) $(CFLAGS) -o $@ core/babb.c tests/test_babb.c
clean:
	rm -f tests/test_ui tests/test_babb tests/test_port tests/test_characterization tests/test_journal_grid tests/test_crash_flood tests/test_flash_journal
test-port: tests/test_port tests/test_characterization
	./tests/test_port && ./tests/test_characterization
tests/test_port: core/babb.c port/gesture.c port/view.c port/app.c port/bonjour.c port/grid.c port/ui.c port/storage_file.c tests/test_port.c
	$(CC) $(CFLAGS) -o $@ core/babb.c port/gesture.c port/view.c port/app.c port/bonjour.c port/grid.c port/ui.c port/storage_file.c tests/test_port.c
tests/test_characterization: core/babb.c port/app.c port/bonjour.c port/grid.c port/ui.c port/view.c tests/test_characterization.c
	$(CC) $(CFLAGS) -o $@ core/babb.c port/app.c port/bonjour.c port/grid.c port/ui.c port/view.c tests/test_characterization.c
test-journal-grid: tests/test_journal_grid
	./tests/test_journal_grid
tests/test_journal_grid: core/babb.c port/journal.c port/grid.c port/app.c port/bonjour.c port/ui.c port/view.c port/gesture.c tests/test_journal_grid.c
	$(CC) $(CFLAGS) -o $@ core/babb.c port/journal.c port/grid.c port/app.c port/bonjour.c port/ui.c port/view.c port/gesture.c tests/test_journal_grid.c
test-probes: tests/test_crash_flood
	./tests/test_crash_flood
tests/test_crash_flood: core/babb.c port/journal.c port/gesture.c tests/test_crash_flood.c
	$(CC) $(CFLAGS) -o $@ core/babb.c port/journal.c port/gesture.c tests/test_crash_flood.c
test-flash: tests/test_flash_journal
	./tests/test_flash_journal
tests/test_flash_journal: core/babb.c port/journal.c port/flash_journal.c port/app.c port/bonjour.c port/grid.c port/ui.c port/view.c port/gesture.c tests/test_flash_journal.c
	$(CC) $(CFLAGS) -o $@ core/babb.c port/journal.c port/flash_journal.c port/app.c port/bonjour.c port/grid.c port/ui.c port/view.c port/gesture.c tests/test_flash_journal.c
test-tools:
	python3 tools/test_babb_sync.py
test-ui: tests/test_ui
	./tests/test_ui
tests/test_ui: core/babb.c port/ui.c port/view.c port/app.c port/bonjour.c port/grid.c port/gesture.c tests/test_ui.c
	$(CC) $(CFLAGS) -o $@ core/babb.c port/ui.c port/view.c port/app.c port/bonjour.c port/grid.c port/gesture.c tests/test_ui.c
test-all: test test-port test-journal-grid test-probes test-flash test-ui test-tools
