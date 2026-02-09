CC = gcc
CFLAGS = -Wall -O2
LDFLAGS = -lm
TARGET = bloom

all: $(TARGET)

$(TARGET): bloom.c
	$(CC) $(CFLAGS) -o $(TARGET) bloom.c $(LDFLAGS)

clean:
	rm -f $(TARGET)

install:
	install -Dm755 $(TARGET) $(DESTDIR)/usr/bin/$(TARGET)

uninstall:
	rm -f $(DESTDIR)/usr/bin/$(TARGET)
