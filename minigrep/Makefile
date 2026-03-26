all: test_minigrep

minigrep: minigrep.c Makefile
	gcc minigrep.c -Wall -Werror -O3 -fno-omit-frame-pointer -fsanitize=address -o $@ -lpcre

test_minigrep: minigrep
	python3 -u test_minigrep.py ./minigrep

clean:
	rm -f minigrep

.PHONY: all test_minigrep clean
