# Trabajo Final SSI — Grupo SSI07

Documentación general del trabajo final de la asignatura SSI. El proyecto
consiste en analizar y explotar el binario `irc2.64.bin` proporcionado al
grupo **SSI07**, que presta servicio en `10.6.31.40:4207`, y en desarrollar
las cuatro partes pedidas en el enunciado (`trabajoFinal.pdf`).

## Estado del trabajo

| Parte | Contenido pedido | Entregable | Estado |
| --- | --- | --- | --- |
| 1 | Aplicación C con buffer overflow deliberado hacia `win()` | `ejer1/programa.c`, `Makefile`, binario y exploit | Completada y probada en local |
| 2 | Exploit del binario del grupo hacia `execute_cmd` | `ejer2/exploit.py` | Completada; validada en local y vector confirmado en remoto (Parte 3) |
| 3 | Módulo de explotación para Metasploit con Meterpreter | `ejer3/modules/exploits/linux/misc/irc2_64_nick_bof.rb` | Completada y probada en remoto |
| 4 | Documento técnico del desarrollo | `ejer4/informe_final.md` | Redactado |

La flag del grupo, objetivo de las partes 2 y 3, es:

```text
trabajo{fd9163b098c57555d01748e1c8838224}
```

## El enunciado, en breve

1. **Primera parte.** Crear una aplicación de consola en C con interfaz TUI,
   gestión de usuarios y datos, persistencia en ficheros y operaciones de
   procesamiento. Debe incluir una función `win()` que lea `./flag.txt` y que
   no se llame desde el flujo normal, más una vulnerabilidad de buffer
   overflow explotable para llegar a ella. Si el binario del grupo es de 32
   bits, la aplicación se compila en 64; si es de 64, en 32.
2. **Segunda parte.** Desarrollar un exploit para el binario del grupo que
   redirija la ejecución a `execute_cmd` (que ejecuta `system("/bin/sh")`).
   El exploit recibe IP y puerto como argumentos y debe recuperar la flag.
3. **Tercera parte.** Desarrollar un módulo de Metasploit que explote la
   misma vulnerabilidad, sea compatible con los payloads soportados y se
   verifique con Meterpreter en una instalación estándar.
4. **Cuarta parte.** Documento técnico en Markdown (máximo seis páginas, sin
   imágenes) con problemas, metodología, análisis, decisiones y proceso de
   explotación.

## Estructura del repositorio

```text
ssi/
├── README.md                  este documento
├── trabajoFinal.pdf           enunciado
├── ejer1/
│   ├── README.md              documentación de la Parte 1
│   ├── Makefile               compilación reproducible (32 bits)
│   ├── programa.c             aplicación TUI con la vulnerabilidad
│   ├── gestion_app            binario compilado
│   └── exploit_local.py       exploit ret2win local
├── ejer2/
│   ├── README.md              documentación de la Parte 2
│   ├── exploit.py             ENTREGABLE: exploit remoto
│   ├── irc2.64.bin            binario real del grupo (782832 bytes)
│   ├── exploitotros.py        variante histórica (no usada)
│   └── flag.txt               salida del exploit (se crea al ejecutar)
├── ejer3/
│   ├── README.md              documentación de la Parte 3
│   ├── relay.py               relay TCP para el laboratorio
│   ├── remote_ssi07.rc        recurso de msfconsole
│   └── modules/
│       ├── exploits/linux/misc/irc2_64_nick_bof.rb   ENTREGABLE: módulo
│       └── auxiliary/scanner/ssi/ssi_ejer3_safe_check.rb
├── ejer4/
│   ├── informe_final.md       documento técnico consolidado (Parte 4)
│   └── informe_ejercicio1.md  borrador parcial de la Parte 1
└── venv/                      entorno local de herramientas (no entregable)
```

## Laboratorio y red

Máquinas utilizadas:

- `eim-alu-69224` (`172.18.69.224`): Metasploit y herramientas. **No** tiene
  ruta a `10.6.31.40`.
- Máquina XUBUNTU del laboratorio (el sufijo y la IP cambian en cada sesión;
  en las pruebas aparecieron `XUBUNTU24-0051` y `XUBUNTU24-0035`). Llega a
  `10.6.31.40` y a `172.18.69.224`; su IP se comprueba con `hostname -I`.
- Contenedor del servicio: `172.18.0.2`; publica
  `10.6.31.40:4207 -> 172.18.0.2:42007`. El contenedor **no tiene salida**,
  así que los payloads inversos no pueden conectar con Metasploit.

Para la Parte 2 el exploit se ejecuta directamente desde XUBUNTU. Para la
Parte 3 se usa un relay en XUBUNTU porque Metasploit corre en eim:

```text
eim --14207--> XUBUNTU:relay --4207--> 10.6.31.40:4207 --> contenedor:42007
eim:handler <--42007-- XUBUNTU:relay <--4207-- contenedor:stager
```

## Cómo reproducir

Los comandos suponen que el repositorio está en `~/Escritorio/ssi`; si se copia
a otra ruta, basta con ajustar el `cd` correspondiente.

### Parte 1 (local)

```bash
cd ejer1
make
printf 'flag{prueba_local_ejercicio1}\n' > flag.txt
../venv/bin/python exploit_local.py --binary ./gestion_app
```

Debe aparecer `BUFFER OVERFLOW EXITOSO - FUNCION WIN` y el contenido de
`flag.txt`. Detalles en [`ejer1/README.md`](ejer1/README.md).

### Parte 2 (remoto, desde XUBUNTU)

```bash
cd ~/Escritorio/ssi/ejer2
python3 exploit.py 10.6.31.40 4207
```

El script se validó en local y ejecuta el mismo vector que se confirmó contra
el servicio real en la Parte 3; para repetir la prueba remota se lanza desde
XUBUNTU. Opcionalmente, desde eim a través del relay de XUBUNTU:

```bash
# XUBUNTU
cd ~/Escritorio/ssi/ejer3
python3 relay.py --bind-ip 0.0.0.0 14207:10.6.31.40:4207
# eim
python3 exploit.py <IP_actual_de_XUBUNTU> 14207
```

Detalles, análisis del binario y problemas encontrados en
[`ejer2/README.md`](ejer2/README.md).

### Parte 3 (remoto, Metasploit)

En XUBUNTU:

```bash
cd ~/Escritorio/ssi/ejer3
python3 relay.py --bind-ip 0.0.0.0 14207:10.6.31.40:4207 42007:10.6.31.40:4207
```

En eim, con el módulo instalado en `~/.msf4/modules/`:

```bash
cd <ruta_del_repositorio>/ssi/ejer3
msfconsole -q -r remote_ssi07.rc
```

Al abrirse la sesión:

```text
cat /flags/ssi07_flag.txt
```

El procedimiento completo, la explicación del `EADDRINUSE`, las opciones
`PRE_CMD` y `STAGER_AFTER_CLOSE` y las pruebas locales están en
[`ejer3/README.md`](ejer3/README.md).

### Parte 4

El documento técnico consolidado está en
[`ejer4/informe_final.md`](ejer4/informe_final.md). El archivo
`ejer4/informe_ejercicio1.md` se conserva como borrador parcial de la primera
parte.

## Notas y problemas conocidos

- **IP de XUBUNTU variable**: el rc y los comandos deben ajustarse con
  `hostname -I` en cada sesión. La última prueba se hizo con
  `172.24.48.89`.
- **La Parte 3 deja el servicio caído**: el módulo mata el `socat` del grupo
  para liberar el puerto 42007. `execute.sh` no lo reinicia; hay que
  reiniciar el contenedor para volver a probar. La Parte 2 no tiene este
  problema porque no mata ningún proceso.
- **Caché de módulos de Metasploit**: si `use` falla al arrancar con `-r`,
  ejecutar `reload_all` o borrar `~/.msf4/store`. El auxiliar
  `ssi_ejer3_safe_check.rb` antiguo rompía `reload_all`; la copia del
  repositorio ya está corregida.
- **Ruta de la flag**: el enunciado dice `/flag/flag.txt`, pero el contenedor
  usa `/flags/ssi07_flag.txt`. El exploit de la Parte 2 y el módulo de la
  Parte 3 contemplan ambas rutas.
- **No tocar flags de otros grupos**: el exploit busca primero la flag del
  usuario que ejecuta el servicio (`ssi07`) y solo después ficheros de ese
  mismo usuario en `/flags`.

## Entregables

- [x] Parte 1: `programa.c`, `Makefile`, `gestion_app`, `exploit_local.py`.
- [x] Parte 2: `exploit.py`, validado en local y con el vector confirmado en remoto.
- [x] Parte 3: `irc2_64_nick_bof.rb`, validado con Meterpreter.
- [x] Parte 4: `informe_final.md`.

La flag del grupo, común a las partes 2 y 3, es
`trabajo{fd9163b098c57555d01748e1c8838224}`.
