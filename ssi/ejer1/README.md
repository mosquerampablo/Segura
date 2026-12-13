# Ejercicio 1 — Aplicación C con buffer overflow deliberado

Documentación breve de la primera parte del trabajo final de SSI. El objetivo
era escribir una aplicación de consola en C con una vulnerabilidad de *buffer
overflow* introducida a propósito y explotarla para llamar a una función
`win` que no forma parte del flujo normal del programa.

## Enunciado (resumen)

- Aplicación en C con interfaz TUI: menús, gestión de usuarios (registro,
  login, logout, usuarios duplicados), gestión de datos (alta, listado,
  búsqueda, modificación, borrado), ficheros locales persistentes y al menos
  tres operaciones de procesamiento (ordenación, filtrado, estadísticas).
- Debe incluir una función `win` que lea `./flag.txt` y muestre su contenido.
  Esa función **no puede llamarse desde el flujo normal**; solo debe existir
  en el binario.
- Hay que introducir una vulnerabilidad explotable que permita redirigir la
  ejecución a `win`.
- Si el binario del grupo es de 32 bits, esta aplicación debe compilarse en
  64 bits; si es de 64 bits, en 32 bits. El binario del grupo
  (`irc2.64.bin`) es de 64 bits, así que `gestion_app` es de **32 bits**.
- Entregables: código fuente, `Makefile`, binario compilado y exploit en Bash
  o Python.

## Aplicación desarrollada

`programa.c` implementa una aplicación de gestión de una plantilla de fútbol
(«FC Barcelona DB») con:

- Menú principal, submenús y navegación con opción de volver atrás.
- Registro e inicio de sesión con validación y control de usuarios duplicados.
- CRUD de jugadores (nombre, posición, goles, asistencias, partidos).
- Búsqueda por nombre o posición.
- Estadísticas: ordenación por goles, filtrado por posición y cálculo del
  jugador más efectivo.
- Persistencia en `users.dat` y `players.dat`.

La función `win()` está implementada pero no se invoca desde ningún menú:

```c
void win() {
    clearScreen();
    printf("[!] BUFFER OVERFLOW EXITOSO - FUNCION WIN\n");
    FILE *f = fopen("./flag.txt", "r");
    if (f) {
        char flag[256];
        if (fgets(flag, sizeof(flag), f) != NULL)
            printf("\nBandera capturada:\n%s\n", flag);
        fclose(f);
    }
    exit(0);
}
```

## Vulnerabilidad introducida

En `searchPlayer` (menú «Buscar jugador»):

```c
char query[32];
printf("Introduce el nombre o posicion a buscar: ");
gets(query);          // sin límite de longitud
```

`gets()` no comprueba el tamaño del destino. El compilador coloca `query` en
`ebp-0x40`; la dirección de retorno guardada está en `ebp+4`. Por tanto el
desplazamiento hasta EIP es:

```text
0x40 (query -> ebp) + 4 (ebp -> EIP guardado) = 0x44 = 68 bytes
```

El binario tiene NX activo, pero el exploit no necesita shellcode: reutiliza
la función `win` ya presente en el código. Tampoco hay canario en esta
compilación.

## Compilación

Se incluye un `Makefile` reproducible:

```bash
cd ejer1
make
```

Equivale a:

```bash
gcc -m32 -Wall -Wno-implicit-function-declaration \
    -fno-stack-protector -no-pie -g programa.c -o gestion_app
```

Notas:

- `-m32` es obligatorio por la regla del enunciado (el binario del grupo es de
  64 bits).
- `-fno-stack-protector` y `-no-pie` reproducen el binario entregado (sin
  canario y sin PIE). No se usa `-z execstack` porque no se ejecuta shellcode.
- En gcc/glibc modernos `gets()` ya no se declara en `<stdio.h>`; por eso se
  añade `-Wno-implicit-function-declaration`. La función sigue existiendo en
  glibc y el enlazador solo emite un aviso.

Binario resultante (comprobado):

```text
ELF 32-bit LSB executable, Intel i386, dynamically linked, not stripped
Arch: i386-32-little | NX enabled | No canary found | No PIE (0x8048000)
win = 0x08049276
```

## Exploit

`exploit_local.py` usa pwntools y automatiza el flujo completo:

1. Crea un usuario temporal (`lab_<aleatorio>`) para no depender de
   `users.dat`.
2. Inicia sesión con ese usuario.
3. Entra en «Buscar jugador» (opción 3).
4. Envía `68` bytes de relleno seguidos de `p32(win)`.

Uso:

```bash
cd ejer1
printf 'flag{prueba_local_ejercicio1}\n' > flag.txt
../venv/bin/python exploit_local.py --binary ./gestion_app
```

El script detecta la arquitectura, obtiene `win` del símbolo ELF y comprueba
que la dirección no contenga un byte `\n` (lo truncaría `gets`). Si se
recompila con otro compilador y cambia el marco de pila, se puede ajustar el
desplazamiento con `--offset`.

Resultado comprobado en local:

```text
[!] BUFFER OVERFLOW EXITOSO - FUNCION WIN
Bandera capturada:
flag{prueba_local_ejercicio1}
```

## Problemas y decisiones

- El primer intento de compilación en 32 bits falló por falta de cabeceras
  multilib (`bits/libc-header-start.h`). Se resolvió instalando el soporte de
  32 bits; el `Makefile` deja el comando exacto.
- `gets()` está obsoleto y el compilador avisa, pero es precisamente la
  vulnerabilidad pedida. En un proyecto real se sustituiría por
  `fgets(query, sizeof(query), stdin)`.
- El desplazamiento depende del compilador y de los flags. El valor `68` es el
  del binario entregado; si se recompila, conviene localizarlo con un patrón
  cíclico o con gdb.
- La dirección de `win` no contiene `\n`, requisito para que `gets` no corte
  el payload.

## Entregables de esta parte

- [x] `programa.c`
- [x] `Makefile`
- [x] `gestion_app` (binario 32 bits)
- [x] `exploit_local.py`
- [x] `flag.txt` de prueba local (no se entrega; se crea para probar)
