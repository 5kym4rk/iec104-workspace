CC=gcc
CFLAGS=-Wall -O2 -Iinclude -Ifreyr_sdk/header
LDFLAGS=freyr_sdk/lib/libx86_x64-iec104.a -lmosquitto -lpthread -lm

TARGET=build/iec104_mqtt_gateway

SRC=src/main.c \
    src/gateway_config.c \
    src/gateway_state.c \
    src/ioa_mapping.c \
    src/mqtt_bridge.c \
    src/iec104_gateway.c \
    src/iec104_freyr_adapter.c

OBJ=$(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	mkdir -p build
	$(CC) -o $(TARGET) $(OBJ) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f src/*.o $(TARGET)
