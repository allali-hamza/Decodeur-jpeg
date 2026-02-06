#include <stdio.h>
#include <stdlib.h>
#include "JPEG_read.h"

uint8_t read_byte(FILE *f) {
    /**
     * @brief Lit un caractère(un octect) dans le flux de données.
     *
     * Cette fonction prend un flux de données en paramètre et retourne le caractère lu.
     *
     * @param f Le flux de données.
     * @return Le caractère (l'octet) lu.
     */
    int c = fgetc(f);
    if (c == EOF) {
        fprintf(stderr, "Fin de fichier.\n");
        exit(EXIT_FAILURE);
    }
    return (uint8_t)c;
}

uint16_t read_word(FILE *f) {
    /**
     * @brief Lit deux caractère(un mot de deux octects) dans le flux de données.
     *
     * Cette fonction prend un flux de données en paramètre et retourne le mot lu.
     * Utilisée notamment pour reconnaître les flags.
     *
     * @param f Le flux de données.
     * @return Le mot lu.
     */
    uint8_t high = read_byte(f);
    uint8_t low  = read_byte(f);
    return (high << 8) | low;
}

void read_jpeg(FILE *f, JPEGInfo *jpeginfo) {
    /**
     * @brief Lit l'en-tête du flux JPEG et stocke toutes les données importantes dans la structure JEPGInfo.
     *
     * Cette fonction prend un flux de données en paramètre et met les informations importantes lues dans la structure.
     *
     * @param f Le flux de données.
     * @param jpeginfo La structure utilisée pour stocker les données de l'en-tête.
     */
    uint16_t marker = read_word(f); // lit les deux premiers octects pour repérer le flag SOI
    if (marker != 0xFFD8) {  // dans le cas où ce n'est pas un fichier JPEG
        fprintf(stderr, "Ce n'est pas un fichier JPEG.\n");
        fclose(f);
        exit(EXIT_FAILURE);
    }

    while (1) {
        marker = read_word(f); // lit par bloc de deux octects jusqu'à trouver les autres flags importants

        if (marker == 0xFFDB) { // si le mot lu est le flag DQT
            read_quantization_tables(f, jpeginfo);
        } else if (marker == 0xFFC4) { // si le mot lu est le flag DHT
            read_huffman_tables(f, jpeginfo);
        } else if (marker == 0xFFC0) { // si le mot lu est le flag SOFx
            read_frame_info(f, jpeginfo);
        } else if (marker == 0xFFDA) { // si le mot lu est le flag SOS
            read_data(f, jpeginfo);
            break;
        }
    }
}

void read_quantization_tables(FILE *f, JPEGInfo *jpeginfo) {
    /**
     * @brief Lit la section DQT à partir de la longueur de section et stocke les infos importantes
     *
     * Cette fonction prend un flux de données en paramètre et met les informations importantes lues dans la structure.
     *
     * @param f Le flux de données.
     * @param jpeginfo La structure utilisée pour stocker les données de l'en-tête.
     */
    uint16_t length = read_word(f); // lit la longueur de la section (0x02)
    uint16_t bytes_read = 2;
    while (bytes_read < length) {
        uint8_t prec_IQi = read_byte(f); // lit la valeur de la précision et l'indice IQ sur 1 octect
        bytes_read++;
        uint8_t IQIndex = prec_IQi & 0x0F; // récupère l'indice IQ 
        QuantTable *qt;
        qt = &jpeginfo->quant_tables[IQIndex]; // prend la QTtable à l'indice IQ
        qt->precision = prec_IQi >> 4; // récupère la précision 
        for (int i = 0; i < 64; i++) { // stocke les coefficients de la QTtable
            qt->data[i] = read_byte(f);
            bytes_read++;
        }
    }
}

void read_huffman_tables(FILE *f, JPEGInfo *jpeginfo) {
    /**
     * @brief Lit la section DHT à partir de la longueur de section et stocke les infos importantes
     *
     * Cette fonction prend un flux de données en paramètre et met les informations importantes lues dans la structure.
     *
     * @param f Le flux de données.
     * @param jpeginfo La structure utilisée pour stocker les données de l'en-tête.
     */
    uint16_t length = read_word(f); // lit la longueur de la section (0x02)
    uint16_t bytes_read = 2;
    while (bytes_read < length) {
        uint8_t info = read_byte(f); // lit les infos sur 1 octect
        bytes_read++;
        uint8_t unused = (info >> 5) & 0x07; // non-utilisé, doit valoir 0
        uint8_t type = (info >> 4) & 0x01;  // type (0=DC, 1=AC)
        uint8_t index = info & 0x0F;   // indice (0...3, ou erreur)
        if (unused != 0 || index > 3) {
            fprintf(stderr, "Erreur.\n");
            exit(EXIT_FAILURE);
        }
        HuffmanTable *ht;
        if (type == 0) { // si type = 0, alors stocke dans les DC_tables
            ht = &jpeginfo->huffman_dc_tables[index];
        } else { // sinon, alors stocke dans les AC_tables
            ht = &jpeginfo->huffman_ac_tables[index];
        }
        uint16_t total_symbols = 0;
        for (int i = 0; i < 16; i++) { // lit les 16 premiers octects (les nombres de symboles)
            ht->bits[i] = read_byte(f);
            bytes_read++;
            total_symbols += ht->bits[i];
        }
        ht->values = malloc(total_symbols);
        ht->total_values = total_symbols;
        for (int i = 0; i < total_symbols; i++) { // lit le reste des données de la section qui sont la tables
            ht->values[i] = read_byte(f);
            bytes_read++;
        }
    }
}

void read_frame_info(FILE *f, JPEGInfo *jpeginfo) {
    /**
     * @brief Lit la section SOFx à partir de la longueur de section et stocke les infos importantes
     *
     * Cette fonction prend un flux de données en paramètre et met les informations importantes lues dans la structure.
     *
     * @param f Le flux de données.
     * @param jpeginfo La structure utilisée pour stocker les données de l'en-tête.
     */
    uint16_t length = read_word(f); //longueur de la section
    jpeginfo->frame_info.length = length;
    uint8_t precision = read_byte(f); // précision 
    jpeginfo->frame_info.precision = precision;
    jpeginfo->frame_info.height = read_word(f); // hauteur
    jpeginfo->frame_info.width = read_word(f); // largeur
    jpeginfo->frame_info.num_components = read_byte(f); // nombre de composantes (souvent 1 ou 3)

    for (int i = 0; i < jpeginfo->frame_info.num_components; i++) { // pour chaque composante
        jpeginfo->frame_info.component_id[i] = read_byte(f); //identifiant de la composante IC
        uint8_t sampling = read_byte(f); // facteurs d'échantillonage
        jpeginfo->frame_info.sampling_factor_h[i] = sampling >> 4; // horizontal
        jpeginfo->frame_info.sampling_factor_v[i] = sampling & 0x0F; // verticcal
        jpeginfo->frame_info.IQindex[i] = read_byte(f); // indice de la QTable IQ
    }
}

void read_data(FILE *f, JPEGInfo *jpeginfo) {
    /**
     * @brief Lit l'en-tête de la section SOS à partir de la longueur de section et stocke les infos importantes
     *
     * Cette fonction prend un flux de données en paramètre et met les informations importantes lues dans la structure.
     *
     * @param f Le flux de données.
     * @param jpeginfo La structure utilisée pour stocker les données de l'en-tête.
     */
    uint16_t length = read_word(f); // longueur de la section
    jpeginfo->length = length;
    uint8_t num_components = read_byte(f); // nombre de composantes
    jpeginfo->scan_components = malloc(num_components * sizeof(ScanComponent)); // alloue dynamiquement le table de ScanComponent
    for (int i = 0; i < num_components; i++) {
        uint8_t ICIndex = read_byte(f); // identifiant IC de la composante
        uint8_t huff_table = read_byte(f);  // indice de la table de Huffman
        jpeginfo->scan_components[i].ICIndex = ICIndex; 
        jpeginfo->scan_components[i].IHDCINdex = huff_table >> 4; // indice DC
        jpeginfo->scan_components[i].IHACIndex = huff_table & 0x0F; // indice AC
    }
    uint8_t Ss = read_byte(f);
    jpeginfo->Ss = Ss;
    uint8_t Se = read_byte(f);
    jpeginfo->Se = Se;
    uint8_t AhAl = read_byte(f);
    jpeginfo->Ah = AhAl >> 4;
    jpeginfo->Al = AhAl & 0x0F;
}