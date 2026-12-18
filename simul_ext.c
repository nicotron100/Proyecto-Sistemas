// Estructura del superbloque de un sistema de ficheros EXT2 simplificado
#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<ctype.h>

#define SIZE_BLOQUE 512
#define MAX_INODOS 24
#define MAX_FICHEROS 20
#define MAX_BLOQUES_DATOS 96
#define PRIM_BLOQUE_DATOS 4
#define MAX_BLOQUES_PARTICION MAX_BLOQUES_DATOS+PRIM_BLOQUE_DATOS
  //superbloque + bytemap inodos y bytemap bloques + inodos + directorio
#define MAX_NUMS_BLOQUE_INODO 7
#define LEN_NFICH 17
#define NULL_INODO 0xFFFF
#define NULL_BLOQUE 0xFFFF
#define TAM_PARTICION_BLOQUE 100

#define LONGITUD_COMANDO 100

/* Estructura del superbloque */
typedef struct {
  unsigned int s_inodes_count;          /* inodos de la partición */
  unsigned int s_blocks_count;          /* bloques de la partición */
  unsigned int s_free_blocks_count;     /* bloques libres */
  unsigned int s_free_inodes_count;     /* inodos libres */
  unsigned int s_first_data_block;      /* primer bloque de datos */
  unsigned int s_block_size;        /* tamaño del bloque en bytes */
  unsigned char s_relleno[SIZE_BLOQUE-6*sizeof(unsigned int)]; /* relleno a 0's*/
} EXT_SIMPLE_SUPERBLOCK;

/* Bytemaps, caben en un bloque */
typedef struct {
  unsigned char bmap_bloques[MAX_BLOQUES_PARTICION];
  unsigned char bmap_inodos[MAX_INODOS];  /* inodos 0 y 1 reservados, inodo 2 directorio */
  unsigned char bmap_relleno[SIZE_BLOQUE-(MAX_BLOQUES_PARTICION+MAX_INODOS)*sizeof(char)];
} EXT_BYTE_MAPS;

/* inodo */
typedef struct {
  unsigned int size_fichero;
  unsigned short int i_nbloque[MAX_NUMS_BLOQUE_INODO];
} EXT_SIMPLE_INODE;

/* Lista de inodos, caben en un bloque */
typedef struct {
  EXT_SIMPLE_INODE blq_inodos[MAX_INODOS];
  unsigned char blq_relleno[SIZE_BLOQUE-MAX_INODOS*sizeof(EXT_SIMPLE_INODE)];
} EXT_BLQ_INODOS;

/* Entrada individual del directorio */
typedef struct {
  char dir_nfich[LEN_NFICH];
  unsigned short int dir_inodo;
} EXT_ENTRADA_DIR;

/* Bloque de datos */
typedef struct{
  unsigned char dato[SIZE_BLOQUE]; 	
} EXT_DATOS;

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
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
           char *nombre,  FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

int main(){
  char *comando[LONGITUD_COMANDO];
	 char *orden[LONGITUD_COMANDO];
	 char *argumento1[LONGITUD_COMANDO];
	 char *argumento2[LONGITUD_COMANDO];
	 
	 int i,j;
	 unsigned long int m;
     EXT_SIMPLE_SUPERBLOCK ext_superblock;
     EXT_BYTE_MAPS ext_bytemaps;
     EXT_BLQ_INODOS ext_blq_inodos;
     EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
     EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
     EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
     int entradadir;
     int grabardatos;
     FILE *fent;
     
     // Lectura del fichero completo de una sola vez
     //...
     
     fent = fopen("particion.bin","r+b");
     fread(&datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);    

    fseek(fent, 0L, SEEK_SET);
    fread(&ext_superblock, 1, 512, fent);
    fseek(fent, 512L, SEEK_SET);
    fread(&ext_bytemaps, 1, 512, fent);
    fseek(fent, 512L*2, SEEK_SET);
    fread(&ext_blq_inodos, 1, 512, fent);
    fseek(fent, 512L*3, SEEK_SET);
    fread(&directorio, sizeof(EXT_ENTRADA_DIR),20,fent);


    /*
     memcpy(&ext_superblock,(EXT_SIMPLE_SUPERBLOCK *)&datosfich[0], SIZE_BLOQUE);
     memcpy(&directorio,(EXT_ENTRADA_DIR *)&datosfich[3], SIZE_BLOQUE);
     memcpy(&ext_bytemaps,(EXT_BLQ_INODOS *)&datosfich[1], SIZE_BLOQUE);
     memcpy(&ext_blq_inodos,(EXT_BLQ_INODOS *)&datosfich[2], SIZE_BLOQUE);
     memcpy(&memdatos,(EXT_DATOS *)&datosfich[4],MAX_BLOQUES_DATOS*SIZE_BLOQUE);
      */
     
     // Buce de tratamiento de comandos
     for (;;){
		 do {
		 printf (">> ");
		 fflush(stdin);
		 fgets(comando, LONGITUD_COMANDO, stdin);
		 } while (ComprobarComando(comando,orden,argumento1,argumento2) !=0);
	     if (strcmp(orden,"dir")==0) {
            Directorio(&directorio,&ext_blq_inodos);
            continue;
            }
         //...
         // Escritura de metadatos en comandos rename, remove, copy     
         Grabarinodosydirectorio(&directorio,&ext_blq_inodos,fent);
         GrabarByteMaps(&ext_bytemaps,fent);
         GrabarSuperBloque(&ext_superblock,fent);
         if (grabardatos)
           GrabarDatos(&memdatos,fent);
         grabardatos = 0;
         //Si el comando es salir se habrán escrito todos los metadatos
         //faltan los datos y cerrar
         if (strcmp(orden,"salir")==0){
            GrabarDatos(&memdatos,fent);
            fclose(fent);
            return 0;
         }
     }
}
void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps) {
  printf("bloques: ");
  for (int i=0; i<MAX_BLOQUES_PARTICION; i++){
    printf("%d",ext_bytemaps->bmap_bloques[i]);
  }
  printf("\n");
  printf("inodos: ");
  for (int i=0; i<MAX_INODOS; i++){
    printf("%d",ext_bytemaps->bmap_inodos[i]);
  }
  printf("\n");
  printf("relleno: ");
  for (int i=0; i<SIZE_BLOQUE-(MAX_BLOQUES_PARTICION+MAX_INODOS)*sizeof(char); i++){
    printf("%d",ext_bytemaps->bmap_relleno[i]);
  }
  printf("\n");
}
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2) {
  *orden = strtok(strcomando," \n");
  *argumento1 = strtok(NULL," \n");
  *argumento2 = strtok(NULL," \n");
  char *lista[] = {"dir","rename","remove","copy","print","salir"};
  for (int i=0; i<6; i++){
    if (strcmp(orden,lista[i])==0)
      return 0;
  }
  return -1;
}
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup) {
  printf("s_inodes_count: %d\n",psup->s_inodes_count);
  printf("s_blocks_count: %d\n",psup->s_blocks_count);
  printf("s_free_blocks_count: %d\n",psup->s_free_blocks_count);
  printf("s_free_inodes_count: %d\n",psup->s_free_inodes_count);
  printf("s_first_data_block: %d\n",psup->s_first_data_block);
  printf("s_block_size: %d\n",psup->s_block_size);
  printf("relleno: ");
  for (int i=0; i<SIZE_BLOQUE-6*sizeof(unsigned int); i++){
    printf("%d",psup->s_relleno[i]);
  }
  printf("\n");
}
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,char *nombre){
  int num;
  for (int i=0; i<MAX_FICHEROS; i++){
    if (strcmp(directorio[i].dir_nfich,nombre)==0){
      num = directorio[i].dir_inodo;
      if (num >= 0 && num < MAX_INODOS) {
        EXT_SIMPLE_INODE *inodo = &inodos->blq_inodos[num];
        if (inodo->size_fichero > 0) {
          return i; // Inodo válido encontrado
        }
      }
    }
  }

  return -1;
}
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos) {
  for (int i = 0; i < MAX_FICHEROS; i++) {
        if (directorio[i].dir_inodo != NULL_INODO)
            printf("%s\n", directorio[i].dir_nfich);
  }
}
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,char *nombreantiguo, char *nombrenuevo){
  for (int i = 0; i < MAX_FICHEROS; i++) {
        if (strcmp(directorio[i].dir_nfich, nombreantiguo) == 0) {
            strncpy(directorio[i].dir_nfich, nombrenuevo, LEN_NFICH - 1);
            directorio[i].dir_nfich[LEN_NFICH - 1] = '\0'; // Asegurar terminación nula
            return 1; // Renombrado exitoso
        }
    }
    return 0; // Archivo no encontrado
}
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre){
  for (int i = 0; i < MAX_FICHEROS; i++) {
        if (strcmp(directorio[i].dir_nfich, nombre) == 0) {
            unsigned short int inodo_num = directorio[i].dir_inodo;
            if (inodo_num >= 0 && inodo_num < MAX_INODOS) {
                EXT_SIMPLE_INODE *inodo = &inodos->blq_inodos[inodo_num];
                printf("Contenido del archivo '%s':\n", nombre);
                for (int j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
                    unsigned short int bloque_num = inodo->i_nbloque[j];
                    if (bloque_num != NULL_BLOQUE && bloque_num < MAX_BLOQUES_DATOS) {
                        printf("%s", memdatos[bloque_num].dato);
                    }
                }
                printf("\n");
                return 1; // Print exitoso
            }
        }
    }
    return 0; // Archivo no encontrado
  }
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,char *nombre,  FILE *fich) {
  /* EN ESTA FUNCION EL FILE *fich NO SE UTILIZA, HAY QUE VER PARA QUE SE USA, NO TENGO NI IDEA DE PARA QUE NOS LA DAN */
  
  for (int i = 0; i < MAX_FICHEROS; i++) {
        if (strcmp(directorio[i].dir_nfich, nombre) == 0) {
            unsigned short int inodo_num = directorio[i].dir_inodo;
            if (inodo_num >= 0 && inodo_num < MAX_INODOS) {
                EXT_SIMPLE_INODE *inodo = &inodos->blq_inodos[inodo_num];
                // Liberar bloques de datos
                for (int j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
                    unsigned short int bloque_num = inodo->i_nbloque[j];
                    if (bloque_num != NULL_BLOQUE && bloque_num < MAX_BLOQUES_DATOS) {
                        ext_bytemaps->bmap_bloques[bloque_num] = 0; // Marcar bloque como libre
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
                memset(directorio[i].dir_nfich, 0, LEN_NFICH); // Limpiar nombre del archivo

                return 1; // Borrado exitoso
            }
        }
    }
    return 0; // Archivo no encontrado

  }
  int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich) {
    int fichero = BuscaFich(directorio, inodos, nombreorigen);
    if (fichero != -1) {
      // Buscar un inodo libre para el nuevo archivo
        int inodo_libre = -1;
        for (int i = 0; i < MAX_INODOS; i++) {
            if (ext_bytemaps->bmap_inodos[i] == 0) {
                inodo_libre = i;
                break;
            }
        }
        if (inodo_libre == -1) {
            printf("No hay inodos libres disponibles.\n");
            return 0; // No hay inodos libres
        }

        // Buscar una entrada de directorio libre para el nuevo archivo
        int entrada_libre = -1;
        for (int i = 0; i < MAX_FICHEROS; i++) {
            if (directorio[i].dir_inodo == NULL_INODO) {
                entrada_libre = i;
                break;
            }
        }
        if (entrada_libre == -1) {
            printf("No hay entradas de directorio libres disponibles.\n");
            return 0; // No hay entradas de directorio libres
        }

        // Copiar el contenido del archivo original al nuevo archivo
        unsigned short int inodo_origen_num = directorio[fichero].dir_inodo;
        EXT_SIMPLE_INODE *inodo_origen = &inodos->blq_inodos[inodo_origen_num];
        EXT_SIMPLE_INODE *inodo_destino = &inodos->blq_inodos[inodo_libre];

        // Inicializar el nuevo inodo
        inodo_destino->size_fichero = inodo_origen->size_fichero;
        for (int j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
            unsigned short int bloque_num = inodo_origen->i_nbloque[j];
            if (bloque_num != NULL_BLOQUE && bloque_num < MAX_BLOQUES_DATOS) {
                // Buscar un bloque libre para copiar los datos
                int bloque_libre = -1;
                for (int k = 0; k < MAX_BLOQUES_DATOS; k++) {
                    if (ext_bytemaps->bmap_bloques[k] == 0) {
                        bloque_libre = k;
                        break;
                    }
                }
                if (bloque_libre == -1) {
                    printf("No hay bloques de datos libres disponibles.\n");
                    return 0; // No hay bloques de datos libres
                }
            }
        }
    }
    return 0; // Archivo no encontrado
  }


