CC = gcc
CFLAGS = -m64 -Wall -Wextra -fno-stack-protector -no-pie -g -Wno-deprecated-declarations
TARGET = lab_manager
SRCS = main.c usuarios.c datos.c procesamiento.c
OBJS = $(SRCS:.c=.o)

all: dirs $(TARGET)

dirs:
	@mkdir -p data

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c main.h
	$(CC) $(CFLAGS) -c $< -o $@

# Prueba funcional en 64 bits: NO es el binario final exigido
preview64: dirs
	$(CC) -m64 -Wall -Wextra -fno-stack-protector -no-pie -g -Wno-deprecated-declarations $(SRCS) -o lab_manager_64

clean:
	rm -f $(OBJS) $(TARGET) lab_manager_64

distclean: clean
	rm -rf data informe_equipos.txt

.PHONY: all dirs clean distclean preview64
