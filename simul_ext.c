// Estructura del superbloque de un sistema de ficheros EXT2 simplificado
#include<stdio.h>
#include<string.h>
#include<stdlib.h>

#define SIZE_BLOQUE 512

typedef struct {
unsigned int s_inodes_count; /* inodos de la partición */
unsigned int s_blocks_count; /* bloques de la partición */
unsigned int s_free_blocks_count; /* bloques libres */
unsigned int s_free_inodes_count; /* inodos libres */
unsigned int s_first_data_block; /* primer bloque de datos */
unsigned int s_block_size; /* tamaño del bloque en bytes */
unsigned char s_relleno[SIZE_BLOQUE-6*sizeof(unsigned int)]; /* relleno a
0's*/
} EXT_SIMPLE_SUPERBLOCK;
int main (int argc, char *argv[]) {
    printf("sizeof(EXT_SIMPLE_SUPERBLOCK) = %lu\n", sizeof(EXT_SIMPLE_SUPERBLOCK));
}