#include "ppm.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "JPEG_read.h"

void ecriture_en_ppm(uint32_t *image_RGB, const char *nom_du_fichier, JPEGInfo *jpeginfo) {
    /**
     * @brief Écrit une image RGB en format PPM ou PGM.
     *
     * Cette fonction convertit un tableau d'entiers 32 bits représentant les pixels RGB 
     * en une image binaire PPM ou PGM de type P6.
     *
     * @param image_RGB       Pointeur vers un tableau de pixels RGB (chaque pixel codé sur 32 bits).
     *                        Chaque pixel est sous la forme : 0x00RRGGBB (les 3 octets de poids faibles).
     *
     * @param nom_du_fichier  Nom du fichier.
     *
     * @param jpeginfo        Structure contenant les informations de taille de l’image (largeur, hauteur).
     */
    /*"wb" : write + binary.*/
    FILE *fp = fopen(nom_du_fichier, "wb");
    if (fp == NULL) {
        printf("Erreur lors de l'ouverture du fichier !");
        return;
    }
    fprintf(fp, "P6\n%d %d\n255\n", jpeginfo->frame_info.width, jpeginfo->frame_info.height);
    for (int i = 0; i < jpeginfo->frame_info.width * jpeginfo->frame_info.height; i++) {
        uint8_t r = (image_RGB[i] >> 16) & 0xFF;
        uint8_t g = (image_RGB[i] >> 8) & 0xFF;
        uint8_t b = image_RGB[i] & 0xFF;
        uint8_t rgb[3] = {r, g, b};
        fwrite(rgb, 1, 3, fp);
    }
    fclose(fp);
}

void nom_fichier_destination(const char *chemin, char *output) {
    /**
     * @brief Retourne le nom du fichier sans l'extension .jpeg ou jpg
     *
     * Cette fonction prend deux chaînes en paramètres (l'input et l'output)
     *
     * @param chemin Le nom du fichier avec extension
     * @param output Le nom du fichier sans extension
     */
    /*  On cherche la dernière occurrence du point (.) dans le chemin.
        strrchr retourne un pointeur vers ce dernier point.*/
    const char *last_dot = strrchr(chemin, '.');
    if (last_dot) {
        /*  Si un point est trouvé :
                On calcule la longueur avant le point (len).
                On copie les len premiers caractères de chemin dans output.
                On termine la chaîne avec \0.*/
        size_t len = last_dot - chemin;
        strncpy(output, chemin, len);
        output[len] = '\0';
    } else {  // dans le cas où pas d'extension, jamais utilisé pour les images données
        /* on copie tout chemin dans output */
        strcpy(output, chemin);
    }
}

void liberer_jpeginfo(JPEGInfo *jpeginfo) {
    /**
     * @brief Libère toute la mémoire allouée dynamiquement dans la structure JPEGInfo.
     *
     * Cette fonction parcourt les champs de la structure JPEGInfo et libère correctement :
     * - les tables de Huffman (si besoin),
     * - les tables de quantification,
     * - les données des scans,
     * - et tout autre champ alloué dynamiquement.
     *
     * Elle permet d’éviter les fameuses segmentation fault.
     *
     * @param jpeginfo Pointeur vers la structure JPEGInfo à libérer.
     */
    for (int i = 0; i < 4; i++) {
        if (jpeginfo->huffman_dc_tables[i].values)
            free(jpeginfo->huffman_dc_tables[i].values);
        if (jpeginfo->huffman_ac_tables[i].values)
            free(jpeginfo->huffman_ac_tables[i].values);
    }
    if (jpeginfo->scan_components)
        free(jpeginfo->scan_components);// Bye bye, à plus  !
    free(jpeginfo);
}