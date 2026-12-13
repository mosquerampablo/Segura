# Informe técnico — Ejercicio 1

## Objetivo

El ejercicio consistía en crear una aplicación de consola en C con una
vulnerabilidad deliberada de *buffer overflow*. 

## Aplicación desarrollada

El programa `ejer1/programa.c` implementa una interfaz de texto para gestionar
una plantilla de fútbol. Incluye registro e inicio de sesión, consulta de
jugadores, operaciones para añadir, buscar, modificar y eliminar registros, y
un menú de estadísticas con ordenación, filtros y selección del jugador más
efectivo. Los usuarios y los jugadores se guardan en los ficheros locales
`users.dat` y `players.dat`, respectivamente.

## Vulnerabilidad intencional

La función `win` está incluida en el binario, pero no se llama desde el flujo
habitual de la aplicación. Lee `./flag.txt` y muestra su contenido.

La vulnerabilidad se encuentra en la búsqueda de jugadores: `searchPlayer`
utiliza un búfer local de tamaño fijo y una lectura sin comprobación de límites.
Una entrada excesivamente larga puede sobrescribir datos de la pila y alterar
el retorno de la función. El contraste con la utilidad `readString`, que sí
recibe un límite, permitió localizar el problema y mantenerlo circunscrito al
punto elegido para la práctica.

## Prueba local

El archivo `ejer1/exploit_local.py` automatiza la interacción con el programa
local: crea un usuario temporal, inicia sesión y accede a la búsqueda. El
script obtiene el símbolo `win` del binario y comprueba que la salida incluya
el mensaje esperado.

## Problemas y conclusiones

En los apuntes de trabajo se registró un intento de compilación de 32 bits que
falló por la falta de cabeceras de desarrollo multilib. El binario que existe
actualmente es de 32 bits, pero conviene conservar el comando de compilación y
el `Makefile` como parte de los entregables reproducibles.

La práctica muestra por qué las funciones de entrada deben limitar siempre la
cantidad de datos copiados y por qué las pruebas de explotación deben hacerse
solo en un entorno local controlado. La vulnerabilidad es intencional y debe
eliminarse antes de reutilizar esta aplicación fuera del ejercicio.
