# Compilacion del Ejercicio 1.
#
# El binario del grupo (irc2.64.bin) es de 64 bits, por lo que el enunciado
# exige que esta aplicacion se compile en 32 bits.
#
# -fno-stack-protector y -no-pie reproducen el binario entregado (sin canario
# y sin PIE). No hace falta -z execstack: el exploit reutiliza win(), no
# ejecuta shellcode.
#
# -Wno-implicit-function-declaration es necesario con gcc moderno porque
# gets() ya no se declara en <stdio.h>; la funcion sigue existiendo en glibc.

CC       = gcc
CFLAGS  ?= -m32 -Wall -Wno-implicit-function-declaration -fno-stack-protector -no-pie -g
TARGET   = gestion_app

.PHONY: all clean

all: $(TARGET)

$(TARGET): programa.c
	$(CC) $(CFLAGS) programa.c -o $(TARGET)

clean:
	$(RM) $(TARGET)
