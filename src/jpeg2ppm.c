#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "hoffman.h"
#include "JPEG_read.h"
#include "intermediaire.h"
#include "ppm.h"


extern unsigned char octet_actuel;
extern int bits_restants;

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3 || (argc == 3 && strcmp(argv[2], "-o") != 0)) {
        fprintf(stderr, "Usage: %s <fichier.jpeg> [-o]\n", argv[0]);
        return 1;
    }
    
    FILE *f = fopen(argv[1], "rb");   // ouvre le fichier mis en argument
    if (!f) {
        printf("Erreur d'ouverture du fichier JPEG");
        return 1;
    }
    JPEGInfo *jpeginfo = malloc(sizeof(JPEGInfo)); 
    if (jpeginfo==NULL) return 1;
    read_jpeg(f, jpeginfo); // lecture de l'en-tête + stockage dans la structure
    // Recuperation des facteurs d'echantillonnage
    int H_Y  = jpeginfo->frame_info.sampling_factor_h[0]; 
    int V_Y  = jpeginfo->frame_info.sampling_factor_v[0]; 
    int H_Cb = jpeginfo->frame_info.sampling_factor_h[1]; 
    int V_Cb = jpeginfo->frame_info.sampling_factor_v[1];
    
    // Initialisation 
    octet_actuel = 0; // initialise à 0 le nombre d'octets lu dans les données brutes
    bits_restants = 0; // initilise à 0 le nombre de bits lus dans l'octect lu
    int width = jpeginfo->frame_info.width; // récupère la largeur
    int height = jpeginfo->frame_info.height; // récupère la hauteur
    int mcu_width = (width + (H_Y * 8 - 1)) / (H_Y * 8); // calcule le nombre de MCU pour couvrir la largeur
    int mcu_height = (height + (V_Y * 8 - 1)) / (V_Y * 8); // calcule le nombre de MCU pour couvrir la hauteur

    uint32_t *image_RGB = calloc(width * height, sizeof(uint32_t));
    if (image_RGB==NULL){
        return 1;
    } 
    int num_components = jpeginfo->frame_info.num_components; // récupère le nombre de composantes de l'image
    struct ABR *arbres_dc[3];
    struct ABR *arbres_ac[3];

    for (int c = 0; c < num_components; c++) {
        int table_dc[256] = {0};
        int table_ac[256] = {0};

        int DCIndex = jpeginfo->scan_components[c].IHDCINdex;
        int ACIndex = jpeginfo->scan_components[c].IHACIndex;

        construire_table_huffman_complete(&jpeginfo->huffman_dc_tables[DCIndex], table_dc);
        construire_table_huffman_complete(&jpeginfo->huffman_ac_tables[ACIndex], table_ac);

        arbres_dc[c] = to_abr(table_dc);
        arbres_ac[c] = to_abr(table_ac);
    }

    int prev_dc[3] = {0, 0, 0}; // initialise les dc précédents de chaque composante à 0 pour le calcul des futurs dc
    for (int my = 0; my < mcu_height; my++) { // parcours en hauteur
        for (int mx = 0; mx < mcu_width; mx++) { // parcours en largeur
            if (num_components == 1) { // cas avec composante Y seulement
                int c = 0; // c = indice de la composante Y
                int16_t block[64];
                int QIndex  = jpeginfo->frame_info.IQindex[c];

                decoder_bloc(f, jpeginfo, block, &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);

                int16_t mat[8][8];
                uint8_t block_idct_rápido[8][8];
                zigzag_inverse(block, mat);
                idct_rápido(mat, block_idct_rápido);

                for (int i = 0; i < 8; i++) { // place les coefficients RGB dans le bon ordre pour faciliter l'écriture dans le fichier PPM
                    for (int j = 0; j < 8; j++) {
                        int x = mx * 8 + j;
                        int y = my * 8 + i;
                        if (x < width && y < height) { // pour la troncature
                            uint8_t gray = block_idct_rápido[i][j];
                            image_RGB[y * width + x] = (gray << 16) | (gray << 8) | gray; // si juste Y, RGB = YYY
                        }
                    }
                }
            } else {

                if (H_Y == 1 && V_Y == 1 && H_Cb == 1 && V_Cb == 1) {
                    // premier cas : 4:4:4 : Pas de sous-echantillonnage
                    int16_t block[3][64]; // Stocker les coefficients JPEG (decompresses)
                    int16_t mat[3][8][8]; // Remettre les coefficients en forme (zigzag inverse)
                    uint8_t idct_rápido_block[3][8][8]; // Resultat de l idct_rápido : les vrais pixels Y, Cb, Cr

                    for (int c = 0; c < 3; c++) {
                        /*
                        Pour cette composante (Y, Cb ou Cr), quelle table de Huffman DC,
                        Huffman AC et quantification dois-je utiliser ?
                        */
                        int QIndex  = jpeginfo->frame_info.IQindex[c];

                        decoder_bloc(f, jpeginfo, block[c], &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);
                        zigzag_inverse(block[c], mat[c]);
                        idct_rápido(mat[c], idct_rápido_block[c]);
                    }

                    uint32_t rgb_block[8][8];
                    conversion_YCbCr_vers_RGB(idct_rápido_block[0], idct_rápido_block[1], idct_rápido_block[2], rgb_block);

                    for (int i = 0; i < 8; i++) {
                        for (int j = 0; j < 8; j++) {
                            int x = mx * 8 + j;
                            int y = my * 8 + i;
                            if (x < width && y < height) {
                                image_RGB[y * width + x] = rgb_block[i][j];
                            }
                        }
                    }
                
                    
                }
                else if (H_Y == 2 && V_Y == 2 && H_Cb == 1 && V_Cb == 1){
                    /*
                    4:2:0 : Sous-echantillonnage horizontale et verticale 
                    Y est en 2x2 blocs (16x16 pixels)
                    Cb et Cr sont chacun en 1 bloc (8x8)
                    */  

                    int16_t block_Y[4][64];  // 4 blocs 8x8 pour Y
                    int16_t mat_Y[4][8][8];  // 4 matrices 8x8 pour Y (apres zigzag inverse)
                    uint8_t idct_rápido_Y[4][8][8]; // 4 matrices 8x8 pour Y (apres idct_rápido)
                    uint8_t Y_final[16][16]; // Bloc Y combine (16x16 pixels)

                    // pour les blocks Cb et Cr 
                    // declarations pour Cb et Cr , avec idct_rápido et upsampling
                    int16_t block_Cb[64], block_Cr[64];
                    int16_t mat_Cb[8][8], mat_Cr[8][8];
                    uint8_t idct_rápido_Cb[8][8], idct_rápido_Cr[8][8];
                    uint8_t Cb_upsampled[16][16], Cr_upsampled[16][16]; // ici les deux blocks ont la meme taille que Y
                    
                    int c = 0;
                    // ici on applique les memes chose que precedement aux 4 blocks de Y
                    for (int i = 0; i < 4; i++) {
                        int QIndex  = jpeginfo->frame_info.IQindex[0];
                
                        decoder_bloc(f, jpeginfo, block_Y[i], &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);
                        zigzag_inverse(block_Y[i], mat_Y[i]);   
                        idct_rápido(mat_Y[i], idct_rápido_Y[i]);              
                    }

                    // on regroupe les 4 blocks de Y dans une matrice 16*16 
                    for (int i = 0; i < 8; i++) {
                        for (int j = 0; j < 8; j++) {
                            Y_final[i][j]       = idct_rápido_Y[0][i][j];         
                            Y_final[i][j + 8]   = idct_rápido_Y[1][i][j];         
                            Y_final[i + 8][j]   = idct_rápido_Y[2][i][j];         
                            Y_final[i + 8][j + 8] = idct_rápido_Y[3][i][j];       
                        }

                    }
                    // on travaille sur le block Cb 
                    // toujours les meme etapes mais apres on utilise le upsampling pour avoir un block de 16x16 
                    c = 1;
                    int QIndex  = jpeginfo->frame_info.IQindex[1];
            
                    decoder_bloc(f, jpeginfo, block_Cb, &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);
                    zigzag_inverse(block_Cb, mat_Cb);
                    idct_rápido(mat_Cb, idct_rápido_Cb);

                     // on doit ajouter la fonction a intermediaire 
                    upsample_version_naive(idct_rápido_Cb, Cb_upsampled);



                    // meme chose pour le block Cr
                    c = 2;
                    QIndex  = jpeginfo->frame_info.IQindex[2];
            
                    decoder_bloc(f, jpeginfo, block_Cr, &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);
                    zigzag_inverse(block_Cr, mat_Cr);
                    idct_rápido(mat_Cr, idct_rápido_Cr);
                    upsample_version_naive(idct_rápido_Cr, Cr_upsampled);
                    

                    // onversion de chaque pixel de YCbCr vers RGB et ecriture dans image_RGB
                    uint32_t rgb_block[16][16];
                    conversion_YCbCr_vers_RGB_16_16(Y_final, Cb_upsampled, Cr_upsampled, rgb_block); 

                    for (int i = 0; i < 16; i++){
                        for (int j = 0; j < 16; j++){
                            int x = mx * 16 + j;  // Coordonnee x dans l image finale
                            int y = my * 16 + i;  // Coordonnee y dans l image finale

                            if (x < width && y < height) {
                                image_RGB[y * width + x] = rgb_block[i][j];
                            }
                        }
                    }
                }
                else if (H_Y == 2 && V_Y == 1 && H_Cb == 1 && V_Cb == 1){
                    /*
                    4:2:2 : Sous-echantillonnage horizontal  des composantes Cb et Cr 
                    Cb et Cr sont chacun en 1 bloc 8x8
                    Y est en deux blocks 8*8 soit 8x16
                    */
                    // pour les blocks Y
                    int16_t block_Y[2][64]; 
                    int16_t mat_Y[2][8][8];
                    uint8_t idct_rápido_Y[2][8][8];
                    uint8_t Y_final[8][16]; 

                    // pour les blocks Cb
                    int16_t block_Cb[64];
                    int16_t mat_Cb[8][8];
                    uint8_t idct_rápido_Cb[8][8];
                    uint8_t Cb_upsampled[8][16];

                    // pour les blocks Cr
                    int16_t block_Cr[64];
                    int16_t mat_Cr[8][8];
                    uint8_t idct_rápido_Cr[8][8];
                    uint8_t Cr_upsampled[8][16];
                        // traitement des blocks de Y
                    int c = 0;
                    for (int i = 0; i < 2; i++){
                        int QIndex  = jpeginfo->frame_info.IQindex[0];
                        decoder_bloc(f, jpeginfo, block_Y[i], &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);
                        zigzag_inverse(block_Y[i], mat_Y[i]);   
                        idct_rápido(mat_Y[i], idct_rápido_Y[i]);
                    }
                    for (int i = 0; i < 8; i++) {
                        for (int j = 0; j < 8; j++) {
                            Y_final[i][j] = idct_rápido_Y[0][i][j];     
                            Y_final[i][j + 8] = idct_rápido_Y[1][i][j];     
                        }
                    }
                    // traitement de Cb
                    c = 1;
                    int QIndex  = jpeginfo->frame_info.IQindex[1];
                    decoder_bloc(f, jpeginfo, block_Cb, &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);
                    zigzag_inverse(block_Cb, mat_Cb);
                    idct_rápido(mat_Cb, idct_rápido_Cb);
                    upsample_version_horizontale(idct_rápido_Cb, Cb_upsampled);

                    // traitement de Cr
                    c = 2;
                    QIndex  = jpeginfo->frame_info.IQindex[2];
                    decoder_bloc(f, jpeginfo, block_Cr, &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);
                    zigzag_inverse(block_Cr, mat_Cr);
                    idct_rápido(mat_Cr, idct_rápido_Cr);
                    upsample_version_horizontale(idct_rápido_Cr, Cr_upsampled);
                    uint32_t rgb_block[16][16];
                    conversion_YCbCr_vers_RGB_8_16(Y_final, Cb_upsampled, Cr_upsampled, rgb_block);
                    for (int i = 0; i < 8; i++){
                        for (int j = 0; j < 16; j++){
                            int x = mx * 16 + j;
                            int y = my * 8 + i;
                            if (x < width && y < height) {
                                image_RGB[y * width + x] = rgb_block[i][j];
                            }
                        }
                    }
                }
                else if (H_Y == 1 && V_Y == 2 && H_Cb == 1 && V_Cb == 1) {
                    /*
                    Sous-echantillonnage vertical 
                    Y : 2 blocs 8x8 (8x16)
                    Cb/Cr : 1 bloc chacun (8x8)
                    */
                    // 
                    int16_t block_Y[2][64];
                    int16_t mat_Y[2][8][8];
                    uint8_t idct_rápido_Y[2][8][8];
                    uint8_t Y_final[16][8];
                    // 
                    int16_t block_Cb[64];
                    int16_t mat_Cb[8][8];
                    uint8_t idct_rápido_Cb[8][8];
                    uint8_t Cb_upsampled[16][8];
                    // 
                    int16_t block_Cr[64];
                    int16_t mat_Cr[8][8];
                    uint8_t idct_rápido_Cr[8][8];
                    uint8_t Cr_upsampled[16][8];

                    int c = 0;
                    // traitement des blocs de Y
                    for (int i = 0; i < 2; i++) {
                        int QIndex = jpeginfo->frame_info.IQindex[0];
                        decoder_bloc(f, jpeginfo, block_Y[i], &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);
                        zigzag_inverse(block_Y[i], mat_Y[i]);
                        idct_rápido(mat_Y[i], idct_rápido_Y[i]);
                    }
                    // 
                    for (int i = 0; i < 8; i++) {
                        for (int j = 0; j < 8; j++) {
                            Y_final[i][j] = idct_rápido_Y[0][i][j]; 
                            Y_final[i + 8][j] = idct_rápido_Y[1][i][j]; 
                        }
                    }
                    //
                    c = 1;
                    int QIndex = jpeginfo->frame_info.IQindex[1];
                    decoder_bloc(f, jpeginfo, block_Cb, &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);
                    zigzag_inverse(block_Cb, mat_Cb);
                    idct_rápido(mat_Cb, idct_rápido_Cb);
                    upsample_version_verticale(idct_rápido_Cb, Cb_upsampled); 
                    
                    //
                   
                    c = 2;
                    QIndex = jpeginfo->frame_info.IQindex[2];
                    decoder_bloc(f, jpeginfo, block_Cr, &prev_dc[c], arbres_ac[c], arbres_dc[c], QIndex);
                    zigzag_inverse(block_Cr, mat_Cr);
                    idct_rápido(mat_Cr, idct_rápido_Cr);
                    upsample_version_verticale(idct_rápido_Cr, Cr_upsampled);
                   
                    uint32_t rgb_block[16][8];
                    conversion_YCbCr_vers_RGB_16_8(Y_final, Cb_upsampled, Cr_upsampled, rgb_block);
                   
                    for (int i = 0; i < 16; i++) {
                        for (int j = 0; j < 8; j++) {
                            int x = mx * 8 + j;
                            int y = my * 16 + i;
                            if (x < width && y < height) {
                                image_RGB[y * width + x] = rgb_block[i][j];
                            }
                        }   
                    }
                   
                }
            }
        }
    }
    char output[256];
    nom_fichier_destination(argv[1], output);
    if (num_components == 1) {
        strcat(output, ".pgm");
    } else {
        strcat(output, ".ppm");
    }
    ecriture_en_ppm(image_RGB, output, jpeginfo);
    if (argc == 3) {
        char command[256] = "open ";
        strcat(command, output);
        system(command);
    }
    // char command_bis[256] = "open ";
    // strcat(command_bis, argv[1]);
    // system(command_bis);
    fclose(f);
    free(image_RGB);
    for (int i = 0; i < num_components; i++) {
        liberer_abr(arbres_ac[i]);
        liberer_abr(arbres_dc[i]);
    }
    liberer_jpeginfo(jpeginfo);
    return 0;
}



        