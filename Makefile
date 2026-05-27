CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -pedantic -Werror -Iinclude
LDFLAGS ?=

SRC = src/main.c src/command.c src/problem.c src/runner.c src/state.c src/ui.c
OBJ = $(SRC:src/%.c=build/%.o)
HEADERS = include/app.h include/command.h include/problem.h include/runner.h include/state.h include/ui.h

.PHONY: all test clean lsp compile_commands.json

all: build/cday

build:
	mkdir -p build

build/cday: $(OBJ) | build
	$(CC) $(CFLAGS) $(OBJ) -o $@ $(LDFLAGS)

build/%.o: src/%.c $(HEADERS) | build
	$(CC) $(CFLAGS) -c $< -o $@

test: build/cday
	sh tests/app/test-core.sh
	sh tests/app/test-multiple-completions.sh
	sh tests/app/test-state-isolation.sh

lsp: compile_commands.json

compile_commands.json:
	@{ \
		printf '[\n'; \
		first=1; \
		for src in $(SRC); do \
			obj=build/$${src#src/}; \
			obj=$${obj%.c}.o; \
			if [ $$first -eq 0 ]; then printf ',\n'; fi; \
			first=0; \
			printf '  {\n'; \
			printf '    "directory": "%s",\n' '$(CURDIR)'; \
			printf '    "command": "%s %s -c %s -o %s",\n' '$(CC)' '$(CFLAGS)' "$$src" "$$obj"; \
			printf '    "file": "%s"\n' "$$src"; \
			printf '  }'; \
		done; \
		printf '\n]\n'; \
	} > $@
	@printf 'Generated compile_commands.json\n'

clean:
	rm -rf build
	mkdir -p build
	touch build/.gitkeep
