#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_USERS 100
#define MAX_PLAYERS 100
#define MAX_STR 50

// Colores para la interfaz (Blaugrana)
#define BLAU "\033[1;34m"
#define GRANA "\033[1;31m"
#define GROC "\033[1;33m"
#define RESET "\033[0m"

// ================= ESTRUCTURAS =================
typedef struct {
    char username[MAX_STR];
    char password[MAX_STR];
} User;

typedef struct {
    int id;
    char name[MAX_STR];
    char position[MAX_STR];
    int goals;
    int assists;
    int matches;
} Player;

// ================= DECLARACIONES =================
void clearScreen();
void readString(char *buffer, int length);
void printHeader(const char *title);
void pressEnter();
void win(); // Funcion oculta (CTF)

// Usuarios
bool loginUser(char *loggedInUser);
void registerUser();
bool userExists(const char *username);

// Datos
void loadPlayers(Player *players, int *count);
void savePlayers(Player *players, int count);
void addPlayer(Player *players, int *count);
void listPlayers(Player *players, int count);
void searchPlayer(Player *players, int count);
void editPlayer(Player *players, int count);
void deletePlayer(Player *players, int *count);

// Procesamiento
void statsMenu(Player *players, int count);
void sortPlayersByGoals(Player *players, int count);
void filterByPosition(Player *players, int count);
void showMVP(Player *players, int count);

// Menus
void mainMenu();
void appMenu(char *loggedInUser);

// ================= FUNCION OCULTA (VULNERABILIDAD WIN) =================
void win() {
    clearScreen();
    printf(BLAU "=================================================\n");
    printf(GRANA "   [!] BUFFER OVERFLOW EXITOSO - FUNCION WIN \n");
    printf(BLAU "=================================================\n" RESET);
    
    FILE *f = fopen("./flag/flag.txt", "r");
    if (f) {
        char flag[256];
        if (fgets(flag, sizeof(flag), f) != NULL) {
            printf(GROC "\nBandera capturada:\n%s\n" RESET, flag);
        }
        fclose(f);
    } else {
        printf(GRANA "\nError: No se pudo abrir ./flag.txt\nCrea este archivo en el mismo directorio para ver la flag.\n" RESET);
    }
    exit(0);
}

// ================= UTILIDADES =================
void clearScreen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void readString(char *buffer, int length) {
    fgets(buffer, length, stdin);
    // CORRECCIÓN: Limpiamos tanto \n (Linux/Mac) como \r (Windows)
    buffer[strcspn(buffer, "\r\n")] = 0;
}

void printHeader(const char *title) {
    clearScreen();
    printf(BLAU "=================================================\n");
    printf(GRANA "         FC BARCELONA - %s\n", title);
    printf(BLAU "=================================================\n" RESET);
}

void pressEnter() {
    printf(GROC "\nPresiona ENTER para continuar..." RESET);
    getchar();
}

// ================= GESTION DE USUARIOS =================
bool userExists(const char *username) {
    FILE *file = fopen("users.dat", "rb");
    if (!file) return false;
    User u;
    while (fread(&u, sizeof(User), 1, file)) {
        if (strcmp(u.username, username) == 0) {
            fclose(file);
            return true;
        }
    }
    fclose(file);
    return false;
}

void registerUser() {
    printHeader("REGISTRO DE USUARIO");
    User u;
    // CORRECCIÓN: Inicializamos la memoria a ceros para no guardar basura
    memset(&u, 0, sizeof(User));
    
    printf("Nombre de usuario: ");
    readString(u.username, MAX_STR);
    
    if (userExists(u.username)) {
        printf(GRANA "Error: El usuario ya existe.\n" RESET);
        pressEnter();
        return;
    }
    
    printf("Contrasena: ");
    readString(u.password, MAX_STR);
    
    FILE *file = fopen("users.dat", "ab");
    if (file) {
        fwrite(&u, sizeof(User), 1, file);
        fclose(file);
        printf(GROC "Usuario registrado con exito.\n" RESET);
    } else {
        printf(GRANA "Error al guardar el usuario.\n" RESET);
    }
    pressEnter();
}

bool loginUser(char *loggedInUser) {
    printHeader("INICIO DE SESION");
    char user[MAX_STR], pass[MAX_STR];
    
    // CORRECCIÓN: Inicializamos la memoria a ceros
    memset(user, 0, MAX_STR);
    memset(pass, 0, MAX_STR);
    
    printf("Usuario: ");
    readString(user, MAX_STR);
    printf("Contrasena: ");
    readString(pass, MAX_STR);
    
    FILE *file = fopen("users.dat", "rb");
    if (!file) {
        printf(GRANA "No hay usuarios registrados.\n" RESET);
        pressEnter();
        return false;
    }
    
    User u;
    while (fread(&u, sizeof(User), 1, file)) {
        if (strcmp(u.username, user) == 0 && strcmp(u.password, pass) == 0) {
            strcpy(loggedInUser, user);
            fclose(file);
            printf(GROC "Bienvenido/a, %s!\n" RESET, loggedInUser);
            pressEnter();
            return true;
        }
    }
    fclose(file);
    printf(GRANA "Credenciales incorrectas.\n" RESET);
    pressEnter();
    return false;
}

// ================= GESTION DE FICHEROS =================
void loadPlayers(Player *players, int *count) {
    *count = 0;
    FILE *file = fopen("players.dat", "rb");
    if (file) {
        while (fread(&players[*count], sizeof(Player), 1, file)) {
            (*count)++;
        }
        fclose(file);
    }
}

void savePlayers(Player *players, int count) {
    FILE *file = fopen("players.dat", "wb");
    if (file) {
        fwrite(players, sizeof(Player), count, file);
        fclose(file);
    }
}

// ================= GESTION DE DATOS =================
void addPlayer(Player *players, int *count) {
    printHeader("NUEVO JUGADOR");
    if (*count >= MAX_PLAYERS) {
        printf(GRANA "Base de datos llena.\n" RESET);
        pressEnter();
        return;
    }
    
    Player p;
    memset(&p, 0, sizeof(Player)); // Limpieza de seguridad
    
    printf("ID del jugador: ");
    scanf("%d", &p.id);
    getchar(); // limpiar buffer
    
    for (int i = 0; i < *count; i++) {
        if (players[i].id == p.id) {
            printf(GRANA "El ID ya existe.\n" RESET);
            pressEnter();
            return;
        }
    }
    
    printf("Nombre: ");
    readString(p.name, MAX_STR);
    printf("Posicion: ");
    readString(p.position, MAX_STR);
    printf("Goles: ");
    scanf("%d", &p.goals);
    printf("Asistencias: ");
    scanf("%d", &p.assists);
    printf("Partidos jugados: ");
    scanf("%d", &p.matches);
    getchar(); // limpiar buffer de \n
    
    players[*count] = p;
    (*count)++;
    savePlayers(players, *count);
    printf(GROC "Jugador anadido.\n" RESET);
    pressEnter();
}

void listPlayers(Player *players, int count) {
    printHeader("PLANTILLA FC BARCELONA");
    if (count == 0) {
        printf("No hay jugadores registrados.\n");
    } else {
        printf(GROC "%-5s %-20s %-15s %-6s %-6s %-6s\n" RESET, "ID", "Nombre", "Posicion", "Goles", "Asist.", "Part.");
        printf("------------------------------------------------------------------\n");
        for (int i = 0; i < count; i++) {
            printf("%-5d %-20s %-15s %-6d %-6d %-6d\n", 
                   players[i].id, players[i].name, players[i].position, 
                   players[i].goals, players[i].assists, players[i].matches);
        }
    }
    pressEnter();
}

// -> VULNERABILIDAD INTRODUCIDA AQUI <-
void searchPlayer(Player *players, int count) {
    printHeader("BUSCAR JUGADOR");
    
    // Buffer pequeño e inseguro de propósito para la vulnerabilidad
    char query[32]; 
    
    printf("Introduce el nombre o posicion a buscar: ");
    
    // VULNERABILIDAD: gets() no comprueba limites, permitiendo sobrescribir 
    // la direccion de retorno (EIP/RIP) y saltar a la funcion win()
    gets(query); 
    
    bool found = false;
    printf(GROC "\nResultados:\n" RESET);
    for (int i = 0; i < count; i++) {
        if (strstr(players[i].name, query) || strstr(players[i].position, query)) {
            printf("ID: %d | Nombre: %s | Pos: %s | Goles: %d\n", 
                   players[i].id, players[i].name, players[i].position, players[i].goals);
            found = true;
        }
    }
    if (!found) printf(GRANA "No se encontraron coincidencias.\n" RESET);
    pressEnter();
}

void editPlayer(Player *players, int count) {
    printHeader("MODIFICAR JUGADOR");
    int id;
    printf("Introduce el ID del jugador a modificar: ");
    scanf("%d", &id);
    getchar();
    
    for (int i = 0; i < count; i++) {
        if (players[i].id == id) {
            printf("Jugador encontrado: %s\n", players[i].name);
            printf("Nuevo Nombre (o presiona enter para mantener): ");
            char temp[MAX_STR];
            readString(temp, MAX_STR);
            if (strlen(temp) > 0) strcpy(players[i].name, temp);
            
            printf("Nuevos Goles: ");
            scanf("%d", &players[i].goals);
            getchar();
            
            savePlayers(players, count);
            printf(GROC "Jugador actualizado.\n" RESET);
            pressEnter();
            return;
        }
    }
    printf(GRANA "Jugador no encontrado.\n" RESET);
    pressEnter();
}

void deletePlayer(Player *players, int *count) {
    printHeader("ELIMINAR JUGADOR");
    int id;
    printf("Introduce el ID del jugador a eliminar: ");
    scanf("%d", &id);
    getchar();
    
    for (int i = 0; i < *count; i++) {
        if (players[i].id == id) {
            for (int j = i; j < *count - 1; j++) {
                players[j] = players[j + 1];
            }
            (*count)--;
            savePlayers(players, *count);
            printf(GROC "Jugador eliminado.\n" RESET);
            pressEnter();
            return;
        }
    }
    printf(GRANA "Jugador no encontrado.\n" RESET);
    pressEnter();
}

// ================= PROCESAMIENTO E INFORMES =================
void sortPlayersByGoals(Player *players, int count) {
    printHeader("JUGADORES ORDENADOS POR GOLES");
    if (count == 0) { pressEnter(); return; }
    
    Player tempArr[MAX_PLAYERS];
    memcpy(tempArr, players, sizeof(Player) * count);
    
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (tempArr[j].goals < tempArr[j+1].goals) {
                Player t = tempArr[j];
                tempArr[j] = tempArr[j+1];
                tempArr[j+1] = t;
            }
        }
    }
    
    printf(GROC "%-20s %-10s\n" RESET, "Nombre", "Goles");
    for (int i = 0; i < count; i++) {
        printf("%-20s %-10d\n", tempArr[i].name, tempArr[i].goals);
    }
    pressEnter();
}

void filterByPosition(Player *players, int count) {
    printHeader("FILTRAR POR POSICION");
    char pos[MAX_STR];
    printf("Introduce la posicion (ej. Delantero, Medio): ");
    readString(pos, MAX_STR);
    
    printf(GROC "\n--- %sS ---\n" RESET, pos);
    bool found = false;
    for (int i = 0; i < count; i++) {
        if (strcmp(players[i].position, pos) == 0) {
            printf("%s\n", players[i].name);
            found = true;
        }
    }
    if (!found) printf("No se encontraron jugadores.\n");
    pressEnter();
}

void showMVP(Player *players, int count) {
    printHeader("ESTADISTICAS - MVP");
    if (count == 0) { pressEnter(); return; }
    
    Player *mvp = &players[0];
    float maxRatio = (players[0].matches > 0) ? (float)players[0].goals / players[0].matches : 0;
    
    for (int i = 1; i < count; i++) {
        float ratio = (players[i].matches > 0) ? (float)players[i].goals / players[i].matches : 0;
        if (ratio > maxRatio) {
            maxRatio = ratio;
            mvp = &players[i];
        }
    }
    
    printf("El jugador mas efectivo es:\n");
    printf(GROC ">> %s <<\n" RESET, mvp->name);
    printf("Ratio de goles por partido: %.2f\n", maxRatio);
    pressEnter();
}

void statsMenu(Player *players, int count) {
    char option[10];
    do {
        printHeader("MENU DE ESTADISTICAS");
        printf("1. Ordenar plantilla por goles (Pichichi)\n");
        printf("2. Filtrar jugadores por posicion\n");
        printf("3. Ver MVP (Mejor ratio goles/partido)\n");
        printf("0. Volver\n");
        printf("Opcion: ");
        readString(option, 10);
        
        if (strcmp(option, "1") == 0) sortPlayersByGoals(players, count);
        else if (strcmp(option, "2") == 0) filterByPosition(players, count);
        else if (strcmp(option, "3") == 0) showMVP(players, count);
        
    } while (strcmp(option, "0") != 0);
}

// ================= MENUS PRINCIPALES =================
void appMenu(char *loggedInUser) {
    Player players[MAX_PLAYERS];
    int count = 0;
    loadPlayers(players, &count);
    
    char option[10];
    do {
        printHeader("MENU PRINCIPAL - GESTION");
        printf(BLAU "Usuario actual: %s\n\n" RESET, loggedInUser);
        printf("1. Listar plantilla\n");
        printf("2. Anadir jugador\n");
        printf("3. Buscar jugador\n");
        printf("4. Modificar jugador\n");
        printf("5. Eliminar jugador\n");
        printf("6. Menu de Estadisticas (Procesamiento)\n");
        printf("0. Cerrar Sesion\n");
        printf("Opcion: ");
        readString(option, 10);
        
        if (strcmp(option, "1") == 0) listPlayers(players, count);
        else if (strcmp(option, "2") == 0) addPlayer(players, &count);
        else if (strcmp(option, "3") == 0) searchPlayer(players, count);
        else if (strcmp(option, "4") == 0) editPlayer(players, count);
        else if (strcmp(option, "5") == 0) deletePlayer(players, &count);
        else if (strcmp(option, "6") == 0) statsMenu(players, count);
        else if (strcmp(option, "0") != 0) {
            printf(GRANA "Opcion invalida.\n" RESET);
            pressEnter();
        }
    } while (strcmp(option, "0") != 0);
}

void mainMenu() {
    char option[10];
    char loggedInUser[MAX_STR];
    
    do {
        clearScreen();
        printf(BLAU "=================================================\n");
        printf(GRANA "              M E S  Q U E  U N  C L U B       \n");
        printf(GROC  "                 FC BARCELONA DB               \n");
        printf(BLAU "=================================================\n" RESET);
        printf("1. Iniciar Sesion\n");
        printf("2. Registrar Nuevo Usuario\n");
        printf("0. Salir\n");
        printf("Opcion: ");
        readString(option, 10);
        
        if (strcmp(option, "1") == 0) {
            if (loginUser(loggedInUser)) {
                appMenu(loggedInUser);
            }
        } else if (strcmp(option, "2") == 0) {
            registerUser();
        } else if (strcmp(option, "0") != 0) {
            printf(GRANA "Opcion invalida.\n" RESET);
            pressEnter();
        }
    } while (strcmp(option, "0") != 0);
    
    printf(GROC "Visca el Barca y Visca Catalunya! Hasta pronto.\n" RESET);
}

int main() {
    mainMenu();
    return 0;
}
