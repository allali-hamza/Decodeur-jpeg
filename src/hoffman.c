#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "../include/hoffman.h"
#include "../include/JPEG_read.h"


struct code_longueur {
    /*
    * Struct : code_longueur 
    * --------------------
    * un tableau pour stocker :
    * -> val : la valeur du symbole.
    * -> longueur : le nombre de bits du code Huffman.
    * -> code : le code Huffman lui associé.
    * -------------------- 
    */
    int val;
    int longueur;
    int code ;
};

struct ABR{
    /*
    * Struct : code_longueur 
    * --------------------
    * un tableau pour stocker :
    * -> val : la valeur du symbole.
    * -> est_feuille : indique si le noeud est une feuille ou un noeud intermédiaire.
    * -> fils_g : pointeur vers le fils gauche.
    * -> fils_d : pointeur vers le fils droit.
    * -------------------- 
    */
    int Val ;
    int est_feuille;
    struct ABR *fils_g;
    struct ABR *fils_d;
};

struct ABR *cree_un_noeud(){
    /**
     * @brief Crée un nouveau noeud pour un arbre binaire de Huffman.
     * 
     * Cette fonction alloue dynamiquement un noeud vide (non-feuille)
     * avec des pointeurs fils initialisés à NULL. Elle est utilisée pour
     * construire l'arbre de décodage Huffman.
     *
     * @return Un pointeur vers le nœud nouvellement créé.
    */
    struct ABR *res = malloc(sizeof(struct ABR));
    res->est_feuille=0;
    res ->Val=-1;
    res->fils_g = NULL;
    res->fils_d = NULL;
    return res;

}

struct ABR *to_abr(const int* table) {
    /**
     * @brief Construit un arbre binaire de Huffman à partir d'une table de longueurs.
     *
     * Cette fonction construit l’arbre Huffman (ABR) à partir d’une table de 16 + n entiers :
     * - table[0..15] contient le nombre de codes de chaque longueur (de 1 à 16).
     * - table[16..] contient les symboles à associer à ces codes.
     *
     * @param table    Tableau d’entiers représentant les longueurs et les valeurs.
     * @return Un pointeur vers la racine de l’arbre binaire construit.
     */

    // Étape 0 : Compter les symboles --> la somme des longueurs.
    int nb_symboles = 0;
    for (int i = 0; i < 16; i++) {
        nb_symboles += table[i];
    }
    struct code_longueur* code_infos = malloc(sizeof(struct code_longueur) * nb_symboles);
    if (code_infos==NULL) {
        printf("Erreur d'allocation mémoire\n");
        return NULL;
    }

    //Etape 1:
    int symb_index = 0;
    for (int longueur = 1; longueur <= 16; longueur++) {
        int nb_codes = table[longueur - 1];
        for (int j = 0; j < nb_codes; j++) {
            //🔒 Pour etre sure de ne pas déborder :
            if (symb_index >= nb_symboles) {
                printf("Erreur : trop de symboles\n");
                free(code_infos);
                return NULL;
            }
            // -> On stocke en suite dans notre structure code_infos:
            code_infos[symb_index].val = table[16 + symb_index];
            code_infos[symb_index].longueur = longueur;
            symb_index++;
        }
    }

    // Etape 2 :  générer les codes :
    int code =0;
    for (int i = 1; i <= 16; i++){
        for (int j = 0; j < nb_symboles; j++){
            if (code_infos[j].longueur == i){
                code_infos[j].code = code;
                code++;
            }
        }
        code <<= 1;
    }

    // Étape 3 : Insertion des symboles dans l’arbre
    /* racine -> arbre vide */
    struct ABR *racine = cree_un_noeud();
    for (int i = 0; i < nb_symboles; i++) {
        /*On insère simplement les codes dans l'arbre */
        insert_code(racine, code_infos[i].code, code_infos[i].longueur, code_infos[i].val);
    }
    /* Je la vois venir, la segmentation fault ! */
    /*Heuresement, le free est là pour ça !*/
    free(code_infos);
    return racine;
}

void insert_code(struct ABR *racine, int code, int longueur, int val){
    /**
     * @brief Insère un code de Huffman dans un arbre binaire (ABR).
     *
     * Cette fonction construit dynamiquement l’arbre binaire de Huffman en insérant
     * un code binaire de longueur donnée, associé à une valeur (symbole).
     *
     * @param racine     Pointeur vers la racine de l’arbre (modifiée si nécessaire).
     * @param code       Code binaire à insérer.
     * @param longueur   Longueur du code (en bits).
     * @param val        Valeur associée à ce code.
     */
    /* On se positionne sur la racine */
    struct ABR *current = racine;
    for (int i = longueur-1; i >0; i--)
    {
       int bit = (code >> i) & 1;
        if (bit==0)
        {
            if (current->fils_g == NULL){
                current->fils_g = cree_un_noeud();
            }
            current=current->fils_g;
        }
        else{
            if (current->fils_d == NULL){
                current->fils_d = cree_un_noeud();
            }
            current = current->fils_d;
        }
    }
    int et_le_dernier = code & 1;
    struct ABR *ma_feuille = cree_un_noeud();
    ma_feuille->est_feuille = 1;
    ma_feuille->Val = val;
    if ((et_le_dernier == 0 && current->fils_g != NULL) ||(et_le_dernier == 1 && current->fils_d != NULL)) {
        /*
          une collision est détectée !! -> (c'est-à-dire qu'il y a déjà un noeud 
          à l'endroit où on souhaite insérer le nouveau code, à droit OU à gauche)
        */
        printf("Erreur : collision dans l’arbre  (code = %d, longueur = %d, symbole = %d)\n", code, longueur, val);
        liberer_abr(ma_feuille);
        return;
    }
    if (et_le_dernier == 0) {
        current->fils_g = ma_feuille;
    } else {
        current->fils_d = ma_feuille;
    }
}

void liberer_abr(struct ABR* abr) {
    /**
     * @brief Libère récursivement la mémoire allouée pour un arbre binaire de Huffman.
     *
     * Cette fonction parcourt l’arbre binaire (ABR) en post-ordre et libère
     * chaque noeud, évitant ainsi toute fuite de mémoire.
     *
     * @param abr   Pointeur vers la racine de l’arbre à libérer.
     */
    if (abr==NULL) return;
    liberer_abr(abr->fils_g);
    liberer_abr(abr->fils_d);
    free(abr);// Bye bye, petit arbre !
}

/* Variables globales pour gérer la lecture bit à bit dans du ficher */
unsigned char octet_actuel = 0;  /* Stocke l'octet en cours de lecture */
int bits_restants = 0;           /* Stocke le nombre de bits non lus dans octet_actuel */

int lire_bit(FILE *fichier) {
    /**
     * @brief Lit un seul bit depuis un fichier binaire.
     *
     * Cette fonction lit un bit à la fois à partir du fichier, utilisé pour décoder
     * les codes de Huffman bit à bit.
     *
     * @param fichier   Pointeur vers le fichier binaire à lire.
     * @return Le bit lu (0 ou 1), ou -1 en cas d'erreur.
     */
    if (bits_restants == 0) {
        int octet = fgetc(fichier); ;  /* Lit 1 octet (8 bits) */
        if (octet == EOF) {
            printf("Erreur : fin de fichier \n");
            return -1;
        }
        octet_actuel = (unsigned char) octet;
        if (octet_actuel == 0xFF) {
            int suivant = fgetc(fichier);
            if (suivant != 0x00) {
                printf("Erreur : Ce n'est pas un byte stuffing \n");
                exit(EXIT_FAILURE);
                return -1;
            }
            // Sinon, c'est bien un byte stuffing => on garde le 0xFF et on ignore le 0x00
        }
        bits_restants = 8; /* un nouveau octet à lire */
    }
    /* On extrait le bit le plus à gauche comme un trésor caché */
    int bit = (octet_actuel >> (bits_restants - 1)) & 1;
    bits_restants--;  
    return bit;
}


int lire_bits(FILE *fichier, int nombre_bits) {
    /**
     * @brief Lit plusieurs bits consécutifs depuis un fichier et les assemble en un entier.
     *
     * Cette fonction lit `nombre_bits` bits à la suite depuis le fichier et les assemble
     * pour former une valeur entière.
     *
     * @param fichier       Pointeur vers le fichier binaire à lire.
     * @param nombre_bits   Nombre de bits à lire.
     * @return La valeur entière correspondant aux bits lus.
     */
    int val = 0;
    for (int i = 0; i < nombre_bits; i++) {
        /* On décale vers la gauche et on ajoute le nouveau bit avec le OU bit à bit */
        val = (val << 1) | lire_bit(fichier);
    }
    return val;
}

int parcours_abr(FILE *fichier, struct ABR *racine) {
    /**
     * @brief Parcourt l'arbre binaire de Huffman jusqu'à atteindre une feuille.
     *
     * Cette fonction lit les bits un par un dans le fichier et suit le chemin
     * correspondant dans l'arbre binaire (ABR). Elle s'arrête lorsqu'une feuille est atteinte,
     * et retourne la valeur associée à cette feuille.
     *
     * @param fichier   Pointeur vers le fichier binaire à lire.
     * @param racine    Pointeur vers la racine de l’arbre binaire de Huffman.
     * @return La valeur trouvée si le parcours est valide, -1 en cas d'erreur ou de chemin invalide.
     */
    struct ABR *noeud_courant = racine;
    while (noeud_courant != NULL && noeud_courant->est_feuille == 0) {
        int bit = lire_bit(fichier);
        
        if (bit == 0) {
            noeud_courant = noeud_courant->fils_g;
        } else {
            noeud_courant = noeud_courant->fils_d;
        }
    }
    
    if (noeud_courant != NULL) {
        return noeud_courant->Val;
    } else {
        return -1; // Erreur: chemin invalide ou arbre mal parcouru
    }
}

int convertir_valeur_huffman(int bits, int magnitude) {
    /**
     * @brief Convertit une valeur encodée en Huffman en un entier signé.
     *
     * Cette fonction prend une valeur encodée sur un certain nombre de bits (magnitude),
     * telle que lue dans un flux JPEG après décodage Huffman, et la convertit en 
     * un entier signé en appliquant la règle de codage JPEG (complément à 2 inversé).
     * 
     * @param bits        La valeur brute lue (non signée).
     * @param magnitude   Le nombre de bits utilisés pour encoder la valeur.
     * @return L'entier signé correspondant.
     */
    /* le premier bit est à 1 ->  c'est positif */
    if (bits & (1 << (magnitude - 1))) {
        return bits; 
    } else {
        // Nombre négatif (complément à 2)
        return bits - (1 << magnitude) + 1;
    }
}

void construire_table_huffman_complete(HuffmanTable *ht, int *table_huffman_256) {
    /**
     * @brief Construit une table Huffman complète (longueurs + symboles) à partir d'une structure HuffmanTable.
     *
     * Cette fonction copie les 16 premiers éléments (longueurs de codes de 1 à 16) depuis `ht->bits` 
     * et les 240 suivants depuis `ht->values`, dans un tableau de 256 entiers.
     *
     * @param ht                  Pointeur vers la structure HuffmanTable (contenant bits et valeurs).
     * @param table_huffman_256   Tableau de 256 entiers à remplir : 
     *                            - table[0..15] = longueurs
     *                            - table[16..255] = symboles( de Huffman) associés
     */
    // Copie les 16 bits de longueur
    for (int i = 0; i < 16; i++) {
        table_huffman_256[i] = ht->bits[i];
    }
    // Copie les valeurs ensuite
    for (int i = 0; i < ht->total_values; i++) {
        table_huffman_256[16 + i] = ht->values[i];
    }
    }

void decoder_bloc(FILE *fichier,JPEGInfo *jpeginfo, int16_t *bloc, int *dc_precedent, struct ABR *arbre_ac, struct ABR *arbre_dc, int Q_index) {
    /**
     * @brief Décode un bloc de coefficients JPEG (8x8) à partir du flux binaire.
     *
     * Cette fonction lit les coefficients DC et AC depuis le fichier à l’aide des arbres Huffman fournis,
     * les décode, applique la différence au DC, et stocke les coefficients dans le tableau `bloc`.
     *
     * @param fichier         Pointeur vers le fichier JPEG.
     * @param jpeginfo        Structure contenant les arbres Huffman et quantification.
     * @param bloc            Tableau de 64 entiers pour stocker les coefficients décompressés.
     * @param dc_precedent    Valeur DC du bloc précédent.
     * @param AC_index        Indice de l’arbre Huffman AC à utiliser.
     * @param DC_index        Indice de l’arbre Huffman DC à utiliser.
     * @param Q_index         Indice de la table de quantification à appliquer.
     */
    // Initialisation 
    for (int i = 0; i < 64; i++) {
        bloc[i] = 0;
    }    
    // 1) Décodage DC
    /* On lit bit par bit jusqu’à tomber sur une feuille de l’arbre -> la "magnétude" */
    int magnitude = parcours_abr(fichier, arbre_dc);
    int bits_dc = lire_bits(fichier, magnitude);
    int val_dc = convertir_valeur_huffman(bits_dc, magnitude);
    bloc[0] = *dc_precedent + val_dc;
    *dc_precedent = bloc[0];

    // 2) Décodage AC
    int position = 1;
    // on décode les 63 coef ac
    while (position < 64) {
        /*On lit chaque symbole AC, et on décode son sens */
        int symbole = parcours_abr(fichier, arbre_ac);
        if (symbole == 0x00) { 
            // Fin du bloc
            break;
        }
        if (symbole == 0xF0) { 
            // 16 zéros
            position += 16;
            continue;
        }
        // le codage RLE etant : nb de zeros|| magnitude
        int nb_zeros = symbole >> 4;
        int magnitude = symbole & 0x0F;
        position += nb_zeros;
        if (position >= 64) {
            break;
        }
        int bits_ac = lire_bits(fichier, magnitude);
        int val_ac = convertir_valeur_huffman(bits_ac, magnitude);
        bloc[position] = val_ac;
        position++;
    }
    /* J'en profite pour faire */
    // 3) Quantification
    for (int i = 0; i < 64; i++) {
        bloc[i] = bloc[i] * jpeginfo->quant_tables[Q_index].data[i];
    }
}

