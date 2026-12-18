// Estructura del superbloque de un sistema de ficheros EXT2 simplificado
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIZE_BLOQUE 512
#define MAX_INODOS 24
#define MAX_FICHEROS 20
#define MAX_BLOQUES_DATOS 96
#define PRIM_BLOQUE_DATOS 4
#define MAX_BLOQUES_PARTICION MAX_BLOQUES_DATOS + PRIM_BLOQUE_DATOS
// superbloque + bytemap inodos y bytemap bloques + inodos + directorio
#define MAX_NUMS_BLOQUE_INODO 7
#define LEN_NFICH 17
#define NULL_INODO 0xFFFF
#define NULL_BLOQUE 0xFFFF
#define TAM_PARTICION_BLOQUE 100

#define LONGITUD_COMANDO 100
#define TAM_MAX_FICHERO (MAX_NUMS_BLOQUE_INODO * SIZE_BLOQUE + 1)

/* Estructura del superbloque */
typedef struct {
  unsigned int s_inodes_count;      /* inodos de la partición */
  unsigned int s_blocks_count;      /* bloques de la partición */
  unsigned int s_free_blocks_count; /* bloques libres */
  unsigned int s_free_inodes_count; /* inodos libres */
  unsigned int s_first_data_block;  /* primer bloque de datos */
  unsigned int s_block_size;        /* tamaño del bloque en bytes */
  unsigned char
      s_relleno[SIZE_BLOQUE - 6 * sizeof(unsigned int)]; /* relleno a 0's*/
} EXT_SIMPLE_SUPERBLOCK;

/* Bytemaps, caben en un bloque */
typedef struct {
  unsigned char bmap_bloques[MAX_BLOQUES_PARTICION];
  unsigned char
      bmap_inodos[MAX_INODOS]; /* inodos 0 y 1 reservados, inodo 2 directorio */
  unsigned char
      bmap_relleno[SIZE_BLOQUE -
                   (MAX_BLOQUES_PARTICION + MAX_INODOS) * sizeof(char)];
} EXT_BYTE_MAPS;

/* inodo */
typedef struct {
  unsigned int size_fichero;
  unsigned short int i_nbloque[MAX_NUMS_BLOQUE_INODO];
} EXT_SIMPLE_INODE;

/* Lista de inodos, caben en un bloque */
typedef struct {
  EXT_SIMPLE_INODE blq_inodos[MAX_INODOS];
  unsigned char
      blq_relleno[SIZE_BLOQUE - MAX_INODOS * sizeof(EXT_SIMPLE_INODE)];
} EXT_BLQ_INODOS;

/* Entrada individual del directorio */
typedef struct {
  char dir_nfich[LEN_NFICH];
  unsigned short int dir_inodo;
} EXT_ENTRADA_DIR;

/* Bloque de datos */
typedef struct {
  unsigned char dato[SIZE_BLOQUE];
} EXT_DATOS;

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1,
                     char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre, FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,
           FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio,
                             EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

// --- FUNCIONES AUXILIARES ---

// Extrae palabras de un comando una a una (usa strtok):
// la primera vez pasar la línea, las siguientes NULL. Devuelve 0 si no quedan.
int ObtenerPalabra(char *inicioDeLinea, char *palabra) {
  char *pPalabra = strtok(inicioDeLinea, " \n");

  // No se encontro una palabra
  if (pPalabra == NULL) {
    palabra[0] = '\0';
    return 0;
  }

  strcpy(palabra, pPalabra);
  return 1;
}

// Devuelve la primera entrada libre del directorio, o -1 si está lleno.
int BuscaEntradaLibre(EXT_ENTRADA_DIR *directorio) {

  for (int directorioActual = 0; directorioActual < MAX_FICHEROS;
       directorioActual++) {
    if (directorio[directorioActual].dir_inodo == NULL_INODO) {
      return directorioActual;
    }
  }
  return -1;
}

int BuscaInodoLibre(EXT_BYTE_MAPS *ext_bytemaps) {
  for (int inodoActual = 0; inodoActual < MAX_INODOS; inodoActual++) {
    if (ext_bytemaps->bmap_inodos[inodoActual] == 0) {
      return inodoActual;
    }
  }
  return -1;
}

int BuscaBloqueLibre(EXT_BYTE_MAPS *ext_bytemaps) {
  for (int bloqueActual = PRIM_BLOQUE_DATOS;
       bloqueActual < MAX_BLOQUES_PARTICION; bloqueActual++) {
    if (ext_bytemaps->bmap_bloques[bloqueActual] == 0)
      return bloqueActual;
  }
  return -1;
}

int main() {
  char comando[LONGITUD_COMANDO];
  char orden[LONGITUD_COMANDO];
  char argumento1[LONGITUD_COMANDO];
  char argumento2[LONGITUD_COMANDO];

  EXT_SIMPLE_SUPERBLOCK ext_superblock;
  EXT_BYTE_MAPS ext_bytemaps;
  EXT_BLQ_INODOS ext_blq_inodos;
  EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
  EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
  EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
  int grabardatos = 0;
  FILE *fent;

  // Lectura del fichero completo de una sola vez
  //...

  fent = fopen("particion.bin", "r+b");
  if (fent == NULL) {
    printf("El fichero particion.bin no se ha podido abrir.\n");
    return 1;
  }
  fread(&datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);
  fseek(fent, 0, SEEK_SET);
  fread(&ext_superblock, 512, 1, fent);
  fseek(fent, 512L, SEEK_SET);
  fread(&ext_bytemaps, 512, 1, fent);
  fseek(fent, 512L * 2, SEEK_SET);
  fread(&ext_blq_inodos, 512, 1, fent);
  fseek(fent, 512L * 3, SEEK_SET);
  fread(&directorio, sizeof(EXT_ENTRADA_DIR), 20, fent);
  fseek(fent, 512L * 4, SEEK_SET);
  fread(&memdatos, 512 * MAX_BLOQUES_DATOS, 1, fent);

  // Buce de tratamiento de comandos
  for (;;) {
    do {
      printf(">> ");
      fflush(stdout);
      fgets(comando, LONGITUD_COMANDO, stdin);
    } while (ComprobarComando(comando, orden, argumento1, argumento2) != 0);

    if (strcmp(orden, "dir") == 0) {
      Directorio(directorio, &ext_blq_inodos);
      continue;
    } else if (strcmp(orden, "info") == 0) {
      LeeSuperBloque(&ext_superblock);
      continue;
    } else if (strcmp(orden, "bytemaps") == 0) {
      Printbytemaps(&ext_bytemaps);
      continue;
    } else if (strcmp(orden, "imprimir") == 0) {
      Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);
      continue;
    }

    else if (strcmp(orden, "rename") == 0) {
      Renombrar(directorio, &ext_blq_inodos, argumento1, argumento2);
    } else if (strcmp(orden, "remove") == 0) {
      Borrar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock,
             argumento1, fent);
    } else if (strcmp(orden, "copy") == 0) {
      Copiar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock,
             memdatos, argumento1, argumento2, fent);
      grabardatos = 1;
    }

    //...
    // Escritura de metadatos en comandos rename, remove, copy
    Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);
    GrabarByteMaps(&ext_bytemaps, fent);
    GrabarSuperBloque(&ext_superblock, fent);
    if (grabardatos) {
      GrabarDatos(memdatos, fent);
      grabardatos = 0;
    }
    // Si el comando es salir se habrán escrito todos los metadatos
    // faltan los datos y cerrar
    if (strcmp(orden, "salir") == 0) {
      GrabarDatos(memdatos, fent);
      fclose(fent);
      return 0;
    }
  }
}

// --- FUNCS ---
void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps) {
  printf("inodos: ");
  for (int i = 0; i < MAX_INODOS; i++) {
    printf("%d ", ext_bytemaps->bmap_inodos[i]);
  }
  printf("\n");

  printf("Bloques [0-24]: ");
  for (int i = 0; i < 25 && i < MAX_BLOQUES_PARTICION; i++) {
    printf("%d ", ext_bytemaps->bmap_bloques[i]);
  }
  printf("\n");

  printf("relleno: ");
  for (int i = 0;
       i < SIZE_BLOQUE - (MAX_BLOQUES_PARTICION + MAX_INODOS) * sizeof(char);
       i++) {
    printf("%d ", ext_bytemaps->bmap_relleno[i]);
  }
  printf("\n");
}

// Separa la línea en orden y argumentos y valida el comando.
// Devuelve 0 si es válido, 1 si no.
int ComprobarComando(char *strcomando, char *orden, char *argumento1,
                     char *argumento2) {
  int contadorPalabrasEncontradas = 0;

  contadorPalabrasEncontradas += ObtenerPalabra(strcomando, orden);
  contadorPalabrasEncontradas += ObtenerPalabra(NULL, argumento1);
  contadorPalabrasEncontradas += ObtenerPalabra(NULL, argumento2);

  if (contadorPalabrasEncontradas == 0) {
    printf("No has introducido ningún comando. Por favor, introduce uno.\n");
    return 1;
  }

  char *comandos[] = {"info",     "bytemaps", "dir",  "rename",
                      "imprimir", "remove",   "copy", "salir"};
  int numPalabrasPorComando[] = {1, 1, 1, 3, 2, 2, 3, 1};
  int numComandos =
      sizeof(numPalabrasPorComando) / sizeof(numPalabrasPorComando[0]);

  // Comprobamos que sea un comando válido
  for (int i = 0; i < numComandos; i++) {
    int coincideNombre = strcmp(orden, comandos[i]) == 0;
    if (!coincideNombre) {
      continue;
    }
    if (contadorPalabrasEncontradas == numPalabrasPorComando[i]) {
      return 0;
    }
    printf("Número incorrecto de argumentos para %s\n", orden);
    return 1;
  }

  printf("Comando desconocido: %s\n", orden);
  return 1;
}

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup) {
  printf("s_inodes_count: %d\n", psup->s_inodes_count);
  printf("s_blocks_count: %d\n", psup->s_blocks_count);
  printf("s_free_blocks_count: %d\n", psup->s_free_blocks_count);
  printf("s_free_inodes_count: %d\n", psup->s_free_inodes_count);
  printf("s_first_data_block: %d\n", psup->s_first_data_block);
  printf("s_block_size: %d\n", psup->s_block_size);
  printf("relleno: ");
  for (int i = 0; i < SIZE_BLOQUE - 6 * sizeof(unsigned int); i++) {
    printf("%d ", psup->s_relleno[i]);
  }
  printf("\n");
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombre) {

  for (int currentDirectory = 0; currentDirectory < MAX_FICHEROS;
       currentDirectory++) {

    int foundDirectory =
        strcmp(directorio[currentDirectory].dir_nfich, nombre) == 0;
    if (foundDirectory) {
      return currentDirectory;
    }
  }

  return -1;
}

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos) {
  for (int i = 0; i < MAX_FICHEROS; i++) {
    if (directorio[i].dir_inodo != NULL_INODO) {
      printf("%s\n", directorio[i].dir_nfich);
    }
  }
}
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombreantiguo, char *nombrenuevo) {

  for (int i = 0; i < MAX_FICHEROS; i++) {
    if (strcmp(directorio[i].dir_nfich, nombreantiguo) == 0) {
      strncpy(directorio[i].dir_nfich, nombrenuevo, LEN_NFICH - 1);
      directorio[i].dir_nfich[LEN_NFICH - 1] =
          '\0'; // Asegurar terminación nula
      return 1; // Renombrado exitoso
    }
  }
  return 0; // Archivo no encontrado
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre) {

  char contenidoFichero[TAM_MAX_FICHERO];

  int posicionDirectorio = BuscaFich(directorio, inodos, nombre);
  if (posicionDirectorio == -1) {
    printf("ERROR: fichero %s no encontrado\n", nombre);
    return 0;
  }
  unsigned short int inodo_num = directorio[posicionDirectorio].dir_inodo;

  if (inodo_num >= MAX_INODOS) {
    printf("ERROR: inodo inválido\n");
    return 0;
  }
  EXT_SIMPLE_INODE *pInodo = &inodos->blq_inodos[inodo_num];
  printf("Contenido del archivo '%s':\n", nombre);

  for (int currentBlockOfInodo = 0; currentBlockOfInodo < MAX_NUMS_BLOQUE_INODO;
       currentBlockOfInodo++) {
    unsigned short int bloque_num = pInodo->i_nbloque[currentBlockOfInodo];

    if (bloque_num != NULL_BLOQUE && bloque_num < MAX_BLOQUES_PARTICION) {
      int posicionEnBuffer = currentBlockOfInodo * SIZE_BLOQUE;

      memcpy(&contenidoFichero[posicionEnBuffer],
             memdatos[bloque_num - PRIM_BLOQUE_DATOS].dato, SIZE_BLOQUE);
    }
  }

  contenidoFichero[pInodo->size_fichero] = '\0';
  printf("%s\n", contenidoFichero);
  printf("\n");
  return 1; // Print exitoso
}

int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre, FILE *fich) {
  /* EN ESTA FUNCION EL FILE *fich NO SE UTILIZA, HAY QUE VER PARA QUE SE USA,
   * NO TENGO NI IDEA DE PARA QUE NOS LA DAN */

  for (int i = 0; i < MAX_FICHEROS; i++) {
    if (strcmp(directorio[i].dir_nfich, nombre) == 0) {
      unsigned short int inodo_num = directorio[i].dir_inodo;
      if (inodo_num >= 0 && inodo_num < MAX_INODOS) {
        EXT_SIMPLE_INODE *inodo = &inodos->blq_inodos[inodo_num];
        // Liberar bloques de datos
        for (int j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
          unsigned short int bloque_num = inodo->i_nbloque[j];
          if (bloque_num != NULL_BLOQUE && bloque_num < MAX_BLOQUES_DATOS) {
            ext_bytemaps->bmap_bloques[bloque_num] =
                0; // Marcar bloque como libre
            ext_superblock->s_free_blocks_count++;
            inodo->i_nbloque[j] = NULL_BLOQUE; // Limpiar referencia al bloque
          }
        }
        // Liberar inodo
        ext_bytemaps->bmap_inodos[inodo_num] = 0; // Marcar inodo como libre
        ext_superblock->s_free_inodes_count++;
        inodo->size_fichero = 0; // Limpiar tamaño del archivo

        // Limpiar entrada del directorio
        directorio[i].dir_inodo = NULL_INODO;
        memset(directorio[i].dir_nfich, 0,
               LEN_NFICH); // Limpiar nombre del archivo

        return 1; // Borrado exitoso
      }
    }
  }
  return 0; // Archivo no encontrado
}

// --- GUARDADO EN particion.bin ---
// TODO: implementar

void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio,
                             EXT_BLQ_INODOS *inodos, FILE *fich) {
  fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET);
  fwrite(inodos, SIZE_BLOQUE, 1, fich);
  fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET);
  fwrite(directorio, sizeof(EXT_ENTRADA_DIR) * MAX_FICHEROS, 1, fich);
}

void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich) {
  fseek(fich, 1 * SIZE_BLOQUE, SEEK_SET);
  fwrite(ext_bytemaps, SIZE_BLOQUE, 1, fich);
}

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich) {
  fseek(fich, 0 * SIZE_BLOQUE, SEEK_SET);
  fwrite(ext_superblock, SIZE_BLOQUE, 1, fich);
}

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich) {
  fseek(fich, PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET);
  fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich);
}

// --- COPY ---
// TODO: implementar
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,
           FILE *fich) {

  int posisionNombreOrigen = BuscaFich(directorio, inodos, nombreorigen);
  if (posisionNombreOrigen == -1) {
    printf("El fichero que estas intentando clonar no existe\n");
    return 0;
  }
  int posisionNombreDestino = BuscaFich(directorio, inodos, nombredestino);
  if (posisionNombreDestino != -1) {
    printf(
        "No se ha podido clonar, porque ya existe un fichero con ese nombre\n");
    return 0;
  }

  unsigned short int inodoOriginal = directorio[posisionNombreOrigen].dir_inodo;

  if (inodoOriginal >= MAX_INODOS) {
    printf("ERROR: inodo inválido\n");
    return 0;
  }
  int entradaLibre = BuscaEntradaLibre(directorio);
  if (entradaLibre == -1) {
    printf("No hay más espacio libre en el directorio, por lo que el fichero "
           "no se ha podido copiar\n");
    return 0;
  }

  int inodoLibre = BuscaInodoLibre(ext_bytemaps);
  if (inodoLibre == -1) {
    printf("No hay más inodos libres en el mapa de bytes, por lo que el "
           "fichero no se ha podido copiar\n");
    return 0;
  }

  ext_bytemaps->bmap_inodos[inodoLibre] = 1;
  ext_superblock->s_free_inodes_count--;
  EXT_SIMPLE_INODE *pInodoOrigen = &inodos->blq_inodos[inodoOriginal];
  EXT_SIMPLE_INODE *pInodoDestino = &inodos->blq_inodos[inodoLibre];

  pInodoDestino->size_fichero = pInodoOrigen->size_fichero;

  for (int currentBlockOfInodo = 0; currentBlockOfInodo < MAX_NUMS_BLOQUE_INODO;
       currentBlockOfInodo++) {
    pInodoDestino->i_nbloque[currentBlockOfInodo] = NULL_BLOQUE;
  }

  for (int currentBlockOfInodo = 0; currentBlockOfInodo < MAX_NUMS_BLOQUE_INODO;
       currentBlockOfInodo++) {
    unsigned short int numeroDeBloqueOrigen =
        pInodoOrigen->i_nbloque[currentBlockOfInodo];

    if (numeroDeBloqueOrigen != NULL_BLOQUE &&
        numeroDeBloqueOrigen < MAX_BLOQUES_PARTICION) {
      int bloqueLibre = BuscaBloqueLibre(ext_bytemaps);

      if (bloqueLibre == -1) {
        printf("No hay más bloques libres en el mapa de bytes, por lo que el "
               "fichero no se ha podido copiar\n");
        return 0;
      }

      memcpy(memdatos[bloqueLibre - PRIM_BLOQUE_DATOS].dato,
             memdatos[numeroDeBloqueOrigen - PRIM_BLOQUE_DATOS].dato,
             SIZE_BLOQUE);
      ext_bytemaps->bmap_bloques[bloqueLibre] = 1;
      ext_superblock->s_free_blocks_count--;
      pInodoDestino->i_nbloque[currentBlockOfInodo] = bloqueLibre;
    }
  }

  strcpy(directorio[entradaLibre].dir_nfich, nombredestino);
  directorio[entradaLibre].dir_inodo = inodoLibre;
  return 1;
}
