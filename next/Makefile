CC ?= cc
CFLAGS = -std=c99 -Wall -Wextra -Werror -O2
test: tests/test_babb
	./tests/test_babb
tests/test_babb: core/babb.c core/babb.h tests/test_babb.c
	$(CC) $(CFLAGS) -o $@ core/babb.c tests/test_babb.c
clean:
	rm -f tests/test_babb
test-port: tests/test_port tests/test_characterization
	./tests/test_port && ./tests/test_characterization
tests/test_port: core/babb.c port/gesture.c port/view.c port/app.c port/storage_file.c tests/test_port.c
	$(CC) $(CFLAGS) -o $@ core/babb.c port/gesture.c port/view.c port/app.c port/storage_file.c tests/test_port.c
tests/test_characterization: core/babb.c port/app.c tests/test_characterization.c
	$(CC) $(CFLAGS) -o $@ core/babb.c port/app.c tests/test_characterization.c
