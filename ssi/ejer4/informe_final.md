# Documento técnico — Trabajo Final SSI (Grupo SSI07)

## 1. Resumen

El trabajo final de SSI planteaba cuatro fases alrededor de un binario
vulnerable proporcionado al grupo: crear una aplicación en C con un buffer
overflow deliberado, explotar el binario del grupo, desarrollar un módulo de
Metasploit y documentar el proceso. El binario asignado, `irc2.64.bin`, es un
ELF64 estático, no PIE y con símbolos, que presta servicio en
`10.6.31.40:4207` (puerto `42XX` del grupo SSI07).

Las cuatro fases se completaron. Los vectores de las partes 2 y 3 se validaron
contra el servicio real; la explotación permitió ejecutar una shell y recuperar
la flag del grupo:

```text
trabajo{fd9163b098c57555d01748e1c8838224}
```

Este documento describe la metodología, las decisiones técnicas y los
problemas encontrados. Los detalles operativos y los comandos exactos se
conservan en los `README.md` de cada apartado (`ejer1`, `ejer2`, `ejer3`).

## 2. Entorno y metodología

El laboratorio utilizó dos máquinas con conectividad distinta:

- `eim-alu-69224` (`172.18.69.224`), con Metasploit y herramientas de
  análisis, pero sin ruta hacia `10.6.31.40`.
- `XUBUNTU24-0051`, con Python 3 y conectividad tanto hacia el servicio como
  hacia eim. Su dirección IP cambia entre sesiones del laboratorio.

El servicio corre en un contenedor (`172.18.0.2`) y la única traducción de
puertos publicada es `10.6.31.40:4207 -> 172.18.0.2:42007`. El contenedor no
tiene salida hacia el exterior, un dato decisivo para elegir el tipo de
payload en la tercera parte.

La metodología fue incremental:

1. **Reconocimiento estático** con `file`, `checksec`, `nm` y `objdump`.
   Interesaban arquitectura, PIE, canario, NX, símbolos y el código de las
   funciones implicadas.
2. **Reproducción local** con `socat TCP-LISTEN:4207,reuseaddr,fork
   EXEC:./irc2.64.bin`, para probar sin depender del servicio remoto.
3. **Instrumentación y depuración** con patrones cíclicos, desensamblado y
   pruebas controladas para localizar offsets y confirmar la alineación.
4. **Explotación y validación**, primero en local con un exploit autónomo,
   después en local con el módulo de Metasploit y finalmente contra el
   servicio real.
5. **Documentación** de cada decisión y de los callejones sin salida, para que
   el procedimiento fuese reproducible en máquinas efímeras.

## 3. Primera parte: aplicación con vulnerabilidad deliberada

### 3.1. Diseño

Se desarrolló `programa.c`, una aplicación de consola para gestionar una
plantilla de fútbol. Incluye menús jerárquicos, registro e inicio de sesión,
control de usuarios duplicados, CRUD de jugadores, búsqueda por nombre o
posición, ordenación por goles, filtrado y cálculo del jugador más efectivo.
Los usuarios y jugadores persisten en `users.dat` y `players.dat`.

La función `win()` lee `./flag.txt` y muestra su contenido, pero no se invoca
desde ningún menú. Su única finalidad es ser el objetivo del
desbordamiento.

### 3.2. Vulnerabilidad y offset

La vulnerabilidad se introdujo en `searchPlayer`:

```c
char query[32];
gets(query);
```

`gets()` no limita la escritura. El compilador situó `query` en `ebp-0x40` y
la dirección de retorno en `ebp+4`, de modo que el offset hasta EIP es
`0x44 = 68` bytes. El binario resultante es de 32 bits, no PIE, sin canario y
con NX activo. El enunciado exige compilar en 32 bits porque el binario del
grupo es de 64 bits.

El exploit `exploit_local.py` usa pwntools, crea un usuario temporal, inicia
sesión, entra en la búsqueda y envía `68` bytes de relleno más `p32(win)`.
La prueba local mostró el mensaje `BUFFER OVERFLOW EXITOSO - FUNCION WIN` y
el contenido de `flag.txt`.

### 3.3. Problemas

- La primera compilación en 32 bits falló por falta de cabeceras multilib.
  Se documentó el comando y se añadió un `Makefile` reproducible.
- `gets()` ya no se declara en `<stdio.h>` con gcc moderno; fue necesario
  `-Wno-implicit-function-declaration`, manteniendo la función por ser la
  vulnerabilidad pedida.
- El offset depende del compilador y de los flags. Se fijó el valor `68` para
  el binario entregado y se dejó la opción `--offset` para recompilaciones.

## 4. Segunda parte: exploit del binario del grupo

### 4.1. Análisis

`irc2.64.bin` es un ELF64 estático, no PIE, con símbolos y NX. Tiene canario
en algunas funciones, pero `start_irc` no lo comprueba: su epílogo es
`leave; ret`. El manejador de `NICK` copia el token con
`sprintf(buf, "%s", token)` sobre un buffer de 196 bytes en `rbp-0xc4`. La
dirección de retorno está 204 bytes después del inicio del buffer (196 del
buffer más 8 del RBP guardado).

La función objetivo es `execute_cmd` (`0x40222f`), que ejecuta
`system("/bin/sh")`. El binario no es PIE, así que basta con sobrescribir los
tres bytes bajos de la dirección de retorno y conservar los altos.

### 4.2. Decisiones de explotación

**Salto a `execute_cmd + 1`.** El `ret` secuestrado deja `RSP` alineado a 16
bytes, mientras que una función invocada con `call` entra con
`RSP ≡ 8 (mod 16)`. Si se salta al inicio de `execute_cmd`, el `push rbp`
desplaza la pila y `system()` recibe una alineación incorrecta; `do_system()`
falla en una instrucción `movaps`. Saltar a `0x402230` omite `push rbp` y
compensa esos 8 bytes.

**Overwrite parcial y strip del último carácter.** Tras el `sprintf`, el
programa ejecuta `buf[strlen(buf)-1] = 0` y elimina el newline final. Si la
dirección se envía seguida de `\n`, ese cero cae sobre el newline y los tres
bytes quedan intactos. El payload incluye además un byte sacrificable
(`0x41`) y un terminador explícito para no depender de ese detalle:

```text
'A' * 196 + 'B' * 8 + \x30\x22\x40 + \x41 + \x00
```

El strip convierte el `0x41` en `0x00`, dejando la dirección `0x00402230`.
Los bytes `0x30`, `0x22` y `0x40` quedan fuera del rango que `parsetoupper`
convierte a mayúsculas.

**`USER` + `NICK` + `QUIT` en un solo envío.** Después de un `NICK` válido, el
programa pone `stdin` en no bloqueante. Si el bucle no encuentra datos ya
bufferizados, `fgets` devuelve `NULL` por `EAGAIN` y entra en un camino de
`sleep(1)` y reintento; el `QUIT` que llega después ya no se consume de forma
fiable y el intento termina sin alcanzar el `ret`. Enviando las tres líneas
en un único `sendall`, el primer `fgets` deja el resto en el buffer de stdio.
Cuando se consume `QUIT`, el programa restaura `stdin` a bloqueante y salta
al epílogo; solo entonces el `ret` contaminado entra en `execute_cmd + 1`.
Así la shell arranca con el descriptor 0 bloqueante y puede leer comandos. El
envío completo ocupa 233 bytes, por debajo del buffer global de 384 bytes.

### 4.3. Exploit y resultados

`exploit.py` no tiene dependencias externas. Acepta IP y puerto, construye el
payload, envía el bloque completo, espera a que arranque la shell y ejecuta
una secuencia de búsqueda de flag entre marcadores. Prueba primero
`/flag/flag.txt` y después `/flags/<usuario>_flag.txt`; en el contenedor real
la flag está en `/flags/ssi07_flag.txt`. Si no encuentra esas rutas, busca
ficheros de `/flags` propiedad del usuario del servicio, evitando leer flags
de otros grupos.

La prueba local con `socat` recuperó una flag de prueba. El vector de esta
parte (desbordamiento de `NICK` y retorno a `execute_cmd + 1`) es el mismo
que explota el módulo de la Parte 3; con él se obtuvo shell contra el
servicio real `10.6.31.40:4207` y se leyó la flag del grupo. El servicio usa
`fork` por conexión, por lo que los reintentos no lo dejan caído.

## 5. Tercera parte: módulo de Metasploit

### 5.1. Diseño del módulo

Se desarrolló `irc2_64_nick_bof.rb` como módulo `exploit/linux/misc`. Incluye
dos targets:

- **Linux Dropper**: sube un ELF con `CmdStager` y lo ejecuta. Es el target
  por defecto y permite Meterpreter.
- **Unix Command**: permite payloads `cmd/unix/*` sin subir binario.

El módulo reutiliza el mismo desbordamiento de `NICK` y el mismo retorno
parcial a `execute_cmd + 1`. Se validó con `linux/x64/meterpreter/bind_tcp` y
`reverse_tcp` en local.

### 5.2. Restricción del laboratorio

El contenedor no tiene salida, así que `reverse_tcp` no puede conectar con
Metasploit. La alternativa es `bind_tcp` en el 42007 interno, pero aparece un
problema: mientras dura la conexión de explotación, el lado servidor de esa
conexión ya ocupa el puerto local 42007 dentro del contenedor. El stager de
Metasploit no usa `SO_REUSEADDR`, de modo que su `bind()` falla con
`EADDRINUSE` y `listen()` cae en un puerto efímero.

Para resolverlo se añadieron dos opciones desactivadas por defecto, de forma
que una instalación estándar no cambia de comportamiento:

- **`PRE_CMD`**: ejecuta un comando antes de subir el stager. En el
  laboratorio mata el `socat` que escucha en 42007 para liberar el puerto.
- **`STAGER_AFTER_CLOSE`**: sube el stager pero no lo ejecuta de inmediato.
  Un vigilante espera a que la conexión de explotación se cierre y el puerto
  quede libre; solo entonces lanza el stager.

El módulo cierra la conexión y espera. El handler `bind_tcp` conecta a través
del relay de XUBUNTU, que reenvía tanto el puerto de explotación (14207) como
el del handler (42007) hacia `10.6.31.40:4207`.

### 5.3. Validación

Se probó primero en local con el binario real y un `socat` controlado:
`Meterpreter session 1 opened` y la sesión aparecía en `sessions -l`. También
se validó el circuito completo Metasploit -> relay -> stager usando IPv6 para
el relay, de modo que su listener no colisionara con el puerto IPv4 del
stager.

La prueba remota definitiva se hizo con el relay en XUBUNTU y Metasploit en
eim. La sesión se abrió correctamente:

```text
[*] Started bind TCP handler against 172.24.48.89:42007
[*] Sending stage (3106788 bytes) to 172.24.48.89
[*] Meterpreter session 1 opened (172.18.69.224:34369 -> 172.24.48.89:42007)
```

Dentro de la sesión se ejecutó `cat /flags/ssi07_flag.txt` y se obtuvo la
flag del grupo.

### 5.4. Problemas

- **Caché de módulos**: `use` fallaba al arrancar `msfconsole -r` aunque el
  módulo estuviera instalado. Se resolvió con `reload_all` o borrando
  `~/.msf4/store`. Un auxiliar de comprobación antiguo abortaba `reload_all`
  por usar `Opt::RHOST.new`; se corrigió a `OptAddress`/`OptPort`.
- **Identificación del proceso `socat`**: `pgrep -f` podía matar el wrapper
  en lugar del listener real. En local se usó `pgrep -x socat`; en el
  contenedor, `pgrep -o -u ssi07 -f TCP-LISTEN:42007` selecciona el proceso
  más antiguo, que es el listener.
- **Efecto secundario**: matar el `socat` deja el servicio IRC caído y
  `execute.sh` no lo reinicia. Para repetir la prueba hay que reiniciar el
  contenedor o relanzar `execute.sh`.
- **Handler único**: dentro de una misma sesión de `msfconsole`, el handler
  `bind_tcp` solo se registra una vez por `RHOST:LPORT`; para reintentar hay
  que cerrar y volver a abrir el console.

## 6. Problemas transversales y lecciones

Los principales obstáculos no fueron la localización del desbordamiento,
sino los detalles de entorno y de ABI:

- La **alineación de pila** es tan importante como la dirección de salto.
  Un `movaps` en `system()` puede parecer un fallo del exploit cuando en
  realidad es un `push rbp` de más.
- Las **transformaciones posteriores** a la copia (`buf[strlen-1]=0`,
  `parsetoupper`) modifican el payload y deben tenerse en cuenta al elegir
  bytes.
- El **modo del descriptor** (`O_NONBLOCK`) cambia el flujo del programa y
  obliga a enviar la secuencia completa de comandos de una vez.
- En el laboratorio, la **topología de red** (DNAT, contenedor sin salida,
  puerto reutilizado) condiciona más el ataque que la propia vulnerabilidad.
- Las máquinas del laboratorio son **efímeras**: la IP de XUBUNTU cambia y
  el estado se pierde. Por eso todo el procedimiento quedó escrito en el
  repositorio y se automatizó con `relay.py` y `remote_ssi07.rc`.
- Conviene **validar por capas**: primero local, después relay local,
  después remoto. Cada capa aísla un tipo distinto de fallo.

## 7. Conclusiones

Se completaron las cuatro partes del trabajo. La aplicación de la primera
parte cumple los requisitos funcionales y contiene la vulnerabilidad
deliberada. El exploit de la segunda parte obtuvo shell y flag en local y
reproduce el mismo vector que se validó contra el servicio real. El módulo de
la tercera parte explota esa vulnerabilidad desde Metasploit y se verificó
con Meterpreter en una instalación estándar, incluyendo el caso especial del
NAT del laboratorio. La documentación recoge los comandos, las decisiones y
los problemas, de modo que el trabajo puede reproducirse en una sesión nueva
del laboratorio.

La flag del grupo, objetivo de las partes 2 y 3, es:

```text
trabajo{fd9163b098c57555d01748e1c8838224}
```
