#ifndef HOFFMAN_H
#define HOFFMAN_H

#include <stdint.h>
#include <stdio.h>
#include "../include/JPEG_read.h"

struct ABR;

extern unsigned char octet_actuel;
extern int bits_restants;

extern struct ABR *cree_un_noeud();
extern void insert_code(struct ABR *racine, int code, int longueur, int val);
extern void liberer_abr(struct ABR* abr);
extern struct ABR *to_abr(const int* table);
extern int lire_bit(FILE *fichier);
extern int lire_bits(FILE *fichier, int nombre_bits);
extern int parcours_abr(FILE *fichier, struct ABR *racine);
extern int convertir_valeur_huffman(int bits, int magnetude);
void construire_table_huffman_complete(HuffmanTable *ht, int *table_huffman_256);
extern void decoder_bloc(FILE *fichier,JPEGInfo *jpeginfo, int16_t *bloc, int *dc_precedent, struct ABR *arbre_ac, struct ABR *arbre_dc, int Q_index);

#endif // HOFFMAN_H
