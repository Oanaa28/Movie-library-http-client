PROGRAM := client
CSOURCES := client.c requests.c helper.c buffer.c parson.c
CFLAGS := -Wall -Wextra

.PHONY: all build run clean

all: build

build: $(PROGRAM)

$(PROGRAM): $(CSOURCES)
	gcc $(CFLAGS) -o $@ $(CSOURCES)

run: build
	./$(PROGRAM)

clean:
	rm -f $(PROGRAM)
