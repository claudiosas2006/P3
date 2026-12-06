#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#define MEMORIA_TOTAL 2000
#define UNIDAD 100
#define MAX_PARTICIONES 20
#define MAX_PROCESOS 100

struct Particion {
    int inicio;
    int tam;
    int libre;
    char proceso[16];
    int fin;
};

struct Proceso {
    char nombre[16];
    int llegada;
    int memoria;
    int duracion;
};

struct Particion memoria[MAX_PARTICIONES];
int numParticiones;
struct Proceso procesos[MAX_PROCESOS];
int numProcesos;

bool procesoValido(struct Proceso p) {
    bool valido = true;

    if (p.llegada < 0 || p.duracion <= 0 || p.memoria <= 0 || p.memoria > MEMORIA_TOTAL){
        valido = false;
    }
        
    return valido;
}

void ordenarProcesos() {
    int i, j;
    struct Proceso aux;

    for (i = 0; i < numProcesos - 1; i++) {
        for (j = 0; j < numProcesos - 1 - i; j++) {
            if (procesos[j].llegada > procesos[j + 1].llegada) {
                aux = procesos[j];
                procesos[j] = procesos[j + 1];
                procesos[j + 1] = aux;
            }
        }
    }
}

int leerProcesos(char fichero[]) {
    FILE *f;
    struct Proceso p;

    numProcesos = 0;

    f = fopen(fichero, "r");
    
    if (f == NULL) {
        printf("No se puede abrir %s\n", fichero);
    } 
    else {
        while (numProcesos < MAX_PROCESOS &&
               fscanf(f, "%15s %d %d %d", p.nombre, &p.llegada,
                      &p.memoria, &p.duracion) == 4) {
            if (procesoValido(p)) {
                procesos[numProcesos] = p;
                numProcesos++;
            }
        }
        fclose(f);
        
        ordenarProcesos();
    }
    return numProcesos;
}

void iniciarMemoria() {
    numParticiones = 1;
    memoria[0].inicio = 0;
    memoria[0].tam = MEMORIA_TOTAL;
    memoria[0].libre = 1;
}

int redondear(int tam) {
    if (tam % UNIDAD != 0)
        tam = tam + UNIDAD - tam % UNIDAD;
    return tam;
}

void dividirHueco(int pos, int tam) {
    int i;

    if (memoria[pos].tam > tam) {
        for (i = numParticiones; i > pos + 1; i--)
            memoria[i] = memoria[i - 1];

        memoria[pos + 1].inicio = memoria[pos].inicio + tam;
        memoria[pos + 1].tam = memoria[pos].tam - tam;
        memoria[pos + 1].libre = 1;
        memoria[pos].tam = tam;
        numParticiones++;
    }
}

void ocuparHueco(int pos, struct Proceso p, int instante) {
    dividirHueco(pos, redondear(p.memoria));
    memoria[pos].libre = 0;
    strcpy(memoria[pos].proceso, p.nombre);
    memoria[pos].fin = instante + p.duracion;
}

void unirConSiguiente(int pos) {
    int i;

    memoria[pos].tam = memoria[pos].tam + memoria[pos + 1].tam;

    for (i = pos + 1; i < numParticiones - 1; i++){
        memoria[i] = memoria[i + 1];
    }
        
    numParticiones--;
}

void liberarParticion(int pos) {
    memoria[pos].libre = 1;

    if (pos + 1 < numParticiones && memoria[pos + 1].libre == 1){
        unirConSiguiente(pos);
    } 
    
    if (pos > 0 && memoria[pos - 1].libre == 1){
        unirConSiguiente(pos - 1);
    } 
}

int mejorHueco(int tam) {
    int i;
    int elegido = -1;

    for (i = 0; i < numParticiones; i++) {
        if (memoria[i].libre == 1 && memoria[i].tam >= tam) {
            if (elegido == -1 || memoria[i].tam < memoria[elegido].tam)
                elegido = i;
        }
    }
    return elegido;
}

int peorHueco(int tam) {
    int i;
    int elegido = -1;

    for (i = 0; i < numParticiones; i++) {
        if (memoria[i].libre == 1 && memoria[i].tam >= tam) {
            if (elegido == -1 || memoria[i].tam > memoria[elegido].tam)
                elegido = i;
        }
    }
    return elegido;
}

int elegirHueco(int tam, int opcion) {
    int pos;

    if (opcion == 1){
        pos = mejorHueco(tam);
    }
    else{
        pos = peorHueco(tam);
    }
        
    return pos;
}

void escribirEstado(FILE *f, int instante) {
    int i;

    fprintf(f, "%d", instante);
    for (i = 0; i < numParticiones; i++) {
        if (memoria[i].libre == 1){
            fprintf(f, " [%d hueco %d]", memoria[i].inicio, memoria[i].tam);
        }
        else{
            fprintf(f, " [%d %s %d]", memoria[i].inicio, memoria[i].proceso, memoria[i].tam);
        }
    }
    fprintf(f, "\n");
}

void dibujarMemoria() {
    int i, j;

    printf("|");
    for (i = 0; i < numParticiones; i++) {
        for (j = 0; j < memoria[i].tam / UNIDAD; j++) {
            if (memoria[i].libre == 1){
                printf(" -- |");
            }  
            else{
                printf("%-4.4s|", memoria[i].proceso);
            }
        }
    }
    printf("\n");
}

void sacarProcesos(int instante, FILE *f) {
    for (int i = 0; i < numParticiones; i++) {
        if (memoria[i].libre == 0 && memoria[i].fin == instante) {
            printf("\nInstante %d: sale %s\n", instante, memoria[i].proceso);
            liberarParticion(i);
            escribirEstado(f, instante);
            dibujarMemoria();
            i = -1;
        }
    }
}

int meterProcesos(int siguiente, int instante, int opcion, FILE *f) {
    int pos;
    int hayHueco = 1;

    while (hayHueco == 1 && siguiente < numProcesos &&
           procesos[siguiente].llegada <= instante) {
        pos = elegirHueco(redondear(procesos[siguiente].memoria), opcion);
        if (pos == -1) {
            printf("\nInstante %d: %s tiene que esperar\n",
                   instante, procesos[siguiente].nombre);
            hayHueco = 0;
        } 
        else {
            ocuparHueco(pos, procesos[siguiente], instante);
            printf("\nInstante %d: entra %s\n",
                   instante, procesos[siguiente].nombre);
            escribirEstado(f, instante);
            dibujarMemoria();
            siguiente++;
        }
    }
    return siguiente;
}

int memoriaVacia() {
    int vacia = 0;

    if (numParticiones == 1 && memoria[0].libre == 1){
        vacia = 1;
    }
        
    return vacia;
}

void iniciarGestionMemoria(int opcion, char fichero[]) {
    FILE *f;
    int instante = 0;
    int siguiente = 0;

    if (leerProcesos(fichero) > 0) {
        f = fopen("particiones.txt", "w");
        if (f == NULL) {
            printf("No se puede crear particiones.txt\n");
        } 
        else {
            iniciarMemoria();
            
            while (siguiente < numProcesos || memoriaVacia() == 0) {
                sacarProcesos(instante, f);
                siguiente = meterProcesos(siguiente, instante, opcion, f);
                instante++;
            }
            fclose(f);
            printf("\nResultado guardado en particiones.txt\n");
        }
    }
}

int pedirOpcion() {
    int opcion;

    printf("===== GESTOR DE MEMORIA =====\n");
    printf("1. Mejor hueco\n");
    printf("2. Peor hueco\n");
    printf("0. Salir\n");
    printf("Opcion: ");
    if (scanf("%d", &opcion) != 1){
        opcion = 0;
    }
        
    return opcion;
}

int main(int argc, char *argv[]) {
    int opcion;
    int error = 0;

    if (argc != 2) {
        printf("Uso: ./gestormemoria fichero\n");
        error = 1;
    } else {
        do {
            opcion = pedirOpcion();
            if (opcion == 1 || opcion == 2)
                iniciarGestionMemoria(opcion, argv[1]);
            else if (opcion != 0)
                printf("Opcion no valida\n");
        } while (opcion != 0);
    }
    return error;
}