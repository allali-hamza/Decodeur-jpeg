#include <stdio.h>
#include <stdint.h>
#include <math.h> 

#define PI 3.14159265358979323846

void zigzag_inverse(int16_t input[64], int16_t output[8][8]) {
    /**
     * @brief Effectue la transformation zigzag inverse pour reconstruire une matrice 8x8.
     *
     * Cette fonction prend un tableau linéaire de 64 éléments (ordre zigzag) et le réorganise
     * dans une matrice 8x8 selon l'ordre standard ligne par ligne.
     *
     * @param input   Tableau linéaire de 64 éléments (ordre de codage zigzag JPEG).
     * @param output  Matrice 8x8 de sortie (ordre normal).
     */
    static const uint8_t zigzag[64] = {  // l'ordre des coefficients pendant le zig zag dans l'encodage
         0,  1,  5,  6, 14, 15, 27, 28,
         2,  4,  7, 13, 16, 26, 29, 42,
         3,  8, 12, 17, 25, 30, 41, 43,
         9, 11, 18, 24, 31, 40, 44, 53,
        10, 19, 23, 32, 39, 45, 52, 54,
        20, 22, 33, 38, 46, 51, 55, 60,
        21, 34, 37, 47, 50, 56, 59, 61,
        35, 36, 48, 49, 57, 58, 62, 63
    };

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            int k = zigzag[i * 8 + j];
            output[i][j] = input[k];
        }
    }
}


unsigned char limite(double valeur){
    /**
     * @brief Limite une valeur entre 0 et 255 pour un codage sur 8 bits.
     *
     * @param valeur  Valeur d'entrée à limiter.
     * @return        Valeur comprise entre 0 et 255 (unsigned char).
     */
    if (valeur < 0){
        return 0;
    }
    if (valeur > 255){
        return 255; 
    }
    return (unsigned char)valeur;
}

void idct(int16_t input[8][8], uint8_t output[8][8]){
    /**
     * @brief Applique la Transformée Cosinus Discrète Inverse (IDCT) naïve.
     *
     * Implémentation directe de la formule mathématique de l'IDCT 8x8.
     * Convertit les coefficients fréquentiels en valeurs spatiales.
     *
     * @param input   Matrice 8x8 de coefficients fréquentiels.
     * @param output  Matrice 8x8 de pixels reconstruits (niveaux de gris).
     */
    for (int x = 0; x < 8; x++){
        for (int y = 0; y < 8; y++){
            double somme = 0.0;
            for (int u = 0; u < 8; u++){
                for (int v = 0; v < 8; v++){
                    double Cu = (u == 0) ? 1.0 / sqrt(2.0) : 1.0;
                    double Cv = (v == 0) ? 1.0 / sqrt(2.0) : 1.0;
                    double cosine_x = cos(((2 * x + 1) * u * PI) / 16.0);
                    double cosine_y = cos(((2 * y + 1) * v * PI) / 16.0);
                    somme += Cu * Cv * cosine_x * cosine_y * input[u][v];
                }
            }
            somme = somme * 1/4;
            somme += 128;
 
            output[x][y] = limite(round(somme));
        }
    }

}

void idct_rápido(int16_t input[8][8], uint8_t output[8][8]){
        /**
     * @brief Implémentation optimisée de la IDCT 8x8 (méthode AN).
     *
     * Cette fonction applique l'algorithme AAN (Arai, Agui, Nakajima) pour la transformée
     * cosinus discrète inverse, réduisant la complexité à 11 multiplications et 29 additions.
     * L'implémentation suit les étapes :
     *   1. Pré-calcul des constantes trigonométriques
     *   2. 4 étapes de traitement des lignes (décomposition en matrices creuses)
     *   3. 4 étapes de traitement des colonnes
     *   4. Reconstruction finale 
     *
     * 
     * @param input   Matrice 8x8 de coefficients DCT (entrée)
     * @param output  Matrice 8x8 de pixels reconstruits (sortie)
     */
    //Pré_calc:
    double A =cos((6*PI)/(16));
    double B =sin((6*PI)/(16));
    double C =cos((3*PI)/(16));
    double D =sin((3*PI)/(16));
    double E =cos((PI)/(16));
    double F =sin((PI)/(16));
    const double Cst = 1.0 / sqrt(2.0);
    const double Cst_bis = 1.0 / 2.0;

    // Stage 4_ligne :
    double vect_4[8][8];
    for (int x = 0; x < 8; x++){
        vect_4[x][0]=input[x][0];
        vect_4[x][1]=input[x][4];
        vect_4[x][2]=input[x][2];
        vect_4[x][3]=input[x][6];
        vect_4[x][4]=Cst_bis*(input[x][1]-input[x][7]);
        vect_4[x][5]=Cst*input[x][3];
        vect_4[x][6]=Cst*input[x][5];
        vect_4[x][7]=Cst_bis*(input[x][7]+input[x][1]);
    }
    // Stage 3_ligne :
    double vect_3[8][8];
    for (int x = 0; x < 8; x++){
        vect_3[x][0]=Cst_bis*(vect_4[x][0]+vect_4[x][1]);
        vect_3[x][1]=Cst_bis*(vect_4[x][0]-vect_4[x][1]);
        vect_3[x][2]=(vect_4[x][2]*Cst*A) - (vect_4[x][3]*Cst*B);
        vect_3[x][3]=(vect_4[x][3]*Cst*A) + (vect_4[x][2]*Cst*B);
        vect_3[x][4]=Cst_bis*(vect_4[x][4]+vect_4[x][6]);
        vect_3[x][5]=Cst_bis*(vect_4[x][7]-vect_4[x][5]);
        vect_3[x][6]=Cst_bis*(vect_4[x][4]-vect_4[x][6]);
        vect_3[x][7]=Cst_bis*(vect_4[x][7]+vect_4[x][5]);
    }
    // Stage 2_ligne :
    double vect_2[8][8];
    for (int x = 0; x < 8; x++){
        vect_2[x][0]=Cst_bis*(vect_3[x][0]+vect_3[x][3]);
        vect_2[x][1]=Cst_bis*(vect_3[x][1]+vect_3[x][2]);
        vect_2[x][2]=Cst_bis*(vect_3[x][1]-vect_3[x][2]);
        vect_2[x][3]=Cst_bis*(vect_3[x][0]-vect_3[x][3]);
        vect_2[x][4]=(vect_3[x][4]*C) - (vect_3[x][7]*D);
        vect_2[x][5]=(vect_3[x][5]*E) - (vect_3[x][6]*F);
        vect_2[x][6]=(vect_3[x][6]*E) + (vect_3[x][5]*F);
        vect_2[x][7]=(vect_3[x][7]*C) + (vect_3[x][4]*D);
    }
    // Stage 1_ligne :
    double vect_1[8][8];
    for (int x = 0; x < 8; x++){
        vect_1[x][0]=Cst_bis*(vect_2[x][0]+vect_2[x][7]);
        vect_1[x][1]=Cst_bis*(vect_2[x][1]+vect_2[x][6]);
        vect_1[x][2]=Cst_bis*(vect_2[x][2]+vect_2[x][5]);
        vect_1[x][3]=Cst_bis*(vect_2[x][3]+vect_2[x][4]);
        vect_1[x][4]=Cst_bis*(vect_2[x][3]-vect_2[x][4]);
        vect_1[x][5]=Cst_bis*(vect_2[x][2]-vect_2[x][5]);
        vect_1[x][6]=Cst_bis*(vect_2[x][1]-vect_2[x][6]);
        vect_1[x][7]=Cst_bis*(vect_2[x][0]-vect_2[x][7]);
    }
    //////////////////////////////////////////////////////
    // Stage 4_colonne :
    double vect_4_bis[8][8];
    for (int y = 0; y < 8; y++){
        vect_4_bis[0][y]=vect_1[0][y];
        vect_4_bis[1][y]=vect_1[4][y];
        vect_4_bis[2][y]=vect_1[2][y];
        vect_4_bis[3][y]=vect_1[6][y];
        vect_4_bis[4][y]=Cst_bis*(vect_1[1][y]-vect_1[7][y]);
        vect_4_bis[5][y]=Cst*vect_1[3][y];
        vect_4_bis[6][y]=Cst*vect_1[5][y];;
        vect_4_bis[7][y]=Cst_bis*(vect_1[7][y]+vect_1[1][y]);
    }
    // Stage 3_colonne :
    double vect_3_bis[8][8];
    for (int y = 0; y < 8; y++){
        vect_3_bis[0][y]=Cst_bis*(vect_4_bis[0][y]+vect_4_bis[1][y]);
        vect_3_bis[1][y]=Cst_bis*(vect_4_bis[0][y]-vect_4_bis[1][y]);
        vect_3_bis[2][y]=(vect_4_bis[2][y]*Cst*A) - (vect_4_bis[3][y]*Cst*B);
        vect_3_bis[3][y]=(vect_4_bis[3][y]*Cst*A) + (vect_4_bis[2][y]*Cst*B);
        vect_3_bis[4][y]=Cst_bis*(vect_4_bis[4][y]+vect_4_bis[6][y]);
        vect_3_bis[5][y]=Cst_bis*(vect_4_bis[7][y]-vect_4_bis[5][y]);
        vect_3_bis[6][y]=Cst_bis*(vect_4_bis[4][y]-vect_4_bis[6][y]);
        vect_3_bis[7][y]=Cst_bis*(vect_4_bis[7][y]+vect_4_bis[5][y]);
    }
    // Stage 2_colonne :
    double vect_2_bis[8][8];
    for (int y = 0; y < 8; y++){
        vect_2_bis[0][y]=Cst_bis*(vect_3_bis[0][y]+vect_3_bis[3][y]);
        vect_2_bis[1][y]=Cst_bis*(vect_3_bis[1][y]+vect_3_bis[2][y]);
        vect_2_bis[2][y]=Cst_bis*(vect_3_bis[1][y]-vect_3_bis[2][y]);
        vect_2_bis[3][y]=Cst_bis*(vect_3_bis[0][y]-vect_3_bis[3][y]);
        vect_2_bis[4][y]=(vect_3_bis[4][y]*C) - (vect_3_bis[7][y]*D);
        vect_2_bis[5][y]=(vect_3_bis[5][y]*E) - (vect_3_bis[6][y]*F);
        vect_2_bis[6][y]=(vect_3_bis[6][y]*E) + (vect_3_bis[5][y]*F);
        vect_2_bis[7][y]=(vect_3_bis[7][y]*C) + (vect_3_bis[4][y]*D);
    }
    // Stage 1_colonne :
    double vect_1_bis[8][8];
    for (int y = 0; y < 8; y++){
        vect_1_bis[0][y]=Cst_bis*(vect_2_bis[0][y]+vect_2_bis[7][y]);
        vect_1_bis[1][y]=Cst_bis*(vect_2_bis[1][y]+vect_2_bis[6][y]);
        vect_1_bis[2][y]=Cst_bis*(vect_2_bis[2][y]+vect_2_bis[5][y]);
        vect_1_bis[3][y]=Cst_bis*(vect_2_bis[3][y]+vect_2_bis[4][y]);
        vect_1_bis[4][y]=Cst_bis*(vect_2_bis[3][y]-vect_2_bis[4][y]);
        vect_1_bis[5][y]=Cst_bis*(vect_2_bis[2][y]-vect_2_bis[5][y]);
        vect_1_bis[6][y]=Cst_bis*(vect_2_bis[1][y]-vect_2_bis[6][y]);
        vect_1_bis[7][y]=Cst_bis*(vect_2_bis[0][y]-vect_2_bis[7][y]);
    }
    // C'étais loooooooooooooooooooooooooooooooooooooooooong voyons voir pour le result final !!
    for (int i = 0; i < 8; i++){
        for (int j = 0; j < 8; j++){
            output[i][j] = (uint8_t)limite(round(8 * vect_1_bis[i][j]+128));
        }
    }
}

void YCbCr_vers_RGB(uint8_t Y, uint8_t Cb, uint8_t Cr,  uint8_t *R, uint8_t *G, uint8_t *B){
    /**
     * @brief Convertit des composantes YCbCr en valeurs RGB.
     *
     * Applique la conversion d'espace colorimétrique selon la norme JPEG.
     * Les composantes de sortie sont limitées à [0, 255].
     *
     * @param Y   Composante de luminance.
     * @param Cb  Composante de chrominance bleue.
     * @param Cr  Composante de chrominance rouge.
     * @param R   Pointeur vers la composante rouge résultante.
     * @param G   Pointeur vers la composante verte résultante.
     * @param B   Pointeur vers la composante bleue résultante.
     */
    int r = Y - 0.0009267 * (Cb - 128) + 1.4016868 * (Cr - 128);
    int g = Y - 0.3436954 * (Cb - 128) - 0.7141690 * (Cr - 128);
    int b = Y + 1.7721604 * (Cb - 128) + 0.0009902 * (Cr - 128);
    *R = limite(round(r));
    *G = limite(round(g));
    *B = limite(round(b));
}

void conversion_YCbCr_vers_RGB(uint8_t blockY[8][8], uint8_t blockCb[8][8], uint8_t blockCr[8][8], uint32_t blockRGB[8][8]) {
    /**
     * @brief Convertit des blocs YCbCr en blocs RGB.
     *
     * Cette fonction prend des blocs de 8x8 pixels Y, Cb et Cr et les
     * convertit en un bloc RGB de 8x8 pixels. Chaque pixel RGB est
     * stocké sous forme d'entier 32 bits, avec les composantes R, G et B
     * dans les octets supérieurs.
     *
     * @param blockY  Matrice 8x8 de composantes Y.
     * @param blockCb Matrice 8x8 de composantes Cb.
     * @param blockCr Matrice 8x8 de composantes Cr.
     * @param blockRGB Matrice 8x8 de pixels RGB en sortie.
     */
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            uint8_t R;
            uint8_t G;
            uint8_t B;
            YCbCr_vers_RGB(blockY[i][j], blockCb[i][j], blockCr[i][j], &R, &G, &B);
            blockRGB[i][j] = (R << 16) | (G << 8) | B;
        }
    }
}

void upsample_version_naive(uint8_t input[8][8], uint8_t output[16][16]) {
    /**
     * @brief Effectue un suréchantillonnage naïf 1:2.
     *
     * Cette fonction duplique chaque pixel d'une matrice 8x8 en 4 pixels
     * voisins pour doubler la résolution, produisant ainsi une matrice
     * de sortie 16x16.
     *
     * @param input   Matrice 8x8 d'entrée.
     * @param output  Matrice 16x16 de sortie avec les pixels dupliqués.
     */
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            uint8_t valeur_de_la_case = input[i][j];
            output[i * 2][j * 2] = valeur_de_la_case;
            output[i * 2][j * 2 +1] = valeur_de_la_case;
            output[i * 2 + 1][j * 2] = valeur_de_la_case;
            output[i * 2 + 1][j * 2 +1] = valeur_de_la_case;
        }
    }
}

void upsample_version_horizontale(uint8_t input[8][8], uint8_t output[8][16]){
    /**
     * @brief Effectue un suréchantillonnage horizontal.
     *
     * Cette fonction duplique chaque pixel d'une matrice 8x8 en une
     * matrice de sortie 8x16, en doublant la largeur tout en maintenant
     * la hauteur.
     *
     * @param input   Matrice 8x8 d'entrée.
     * @param output  Matrice 8x16 de sortie avec les pixels dupliqués horizontalement.
     */
    for (int i = 0; i < 8; i++){
        for (int j = 0; j < 8; j++){
            uint8_t valeur_de_la_case = input[i][j];
            output[i][j * 2] = valeur_de_la_case;
            output[i][j * 2 + 1] = valeur_de_la_case;
        }
    }
}

void upsample_version_verticale(uint8_t input[8][8], uint8_t output[16][8]) {
    /**
     * @brief Effectue un suréchantillonnage vertical.
     *
     * Cette fonction duplique chaque pixel d'une matrice 8x8 en une
     * matrice de sortie 16x8, en doublant la hauteur tout en maintenant
     * la largeur.
     *
     * @param input   Matrice 8x8 d'entrée.
     * @param output  Matrice 16x8 de sortie avec les pixels dupliqués verticalement.
     */
    for (int i = 0; i < 8; i++) {
    for (int j = 0; j < 8; j++) {
    output[i * 2][j] = input[i][j];
    output[i * 2 + 1][j] = input[i][j];
    }
    }
}

void conversion_YCbCr_vers_RGB_16_16(
    /**
     * @brief Convertit des blocs YCbCr 16x16 en blocs RGB.
     *
     * Cette fonction prend des blocs de 16x16 pixels Y, Cb et Cr et
     * les convertit en un bloc RGB de 16x16 pixels. Chaque pixel RGB
     * est stocké sous forme d'entier 32 bits.
     *
     * @param Y      Matrice 16x16 de composantes Y.
     * @param Cb     Matrice 16x16 de composantes Cb.
     * @param Cr     Matrice 16x16 de composantes Cr.
     * @param RGB    Matrice 16x16 de pixels RGB en sortie.
     */
    uint8_t Y[16][16],
    uint8_t Cb[16][16],
    uint8_t Cr[16][16],
    uint32_t RGB[16][16]
) {
    for (int i = 0; i < 16; i++) {
        for (int j = 0; j < 16; j++) {
            uint8_t R, G, B;
            YCbCr_vers_RGB(Y[i][j], Cb[i][j], Cr[i][j], &R, &G, &B);
            RGB[i][j] = (R << 16) | (G << 8) | B;
        }
    }
}

void conversion_YCbCr_vers_RGB_8_16(
    /**
     * @brief Convertit des blocs YCbCr 8x16 en blocs RGB.
     *
     * Cette fonction prend des blocs de 8x16 pixels Y, Cb et Cr et
     * les convertit en un bloc RGB de 8x16 pixels. Chaque pixel RGB
     * est stocké sous forme d'entier 32 bits.
     *
     * @param Y      Matrice 8x16 de composantes Y.
     * @param Cb     Matrice 8x16 de composantes Cb.
     * @param Cr     Matrice 8x16 de composantes Cr.
     * @param RGB    Matrice 8x16 de pixels RGB en sortie.
     */
    uint8_t Y[8][16],
    uint8_t Cb[8][16],
    uint8_t Cr[8][16],
    uint32_t RGB[8][16] 
) {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 16; j++) {
            uint8_t R, G, B;
            YCbCr_vers_RGB(Y[i][j], Cb[i][j], Cr[i][j], &R, &G, &B);
            RGB[i][j] = (R << 16) | (G << 8) | B;
        }
    }

}

void conversion_YCbCr_vers_RGB_16_8(uint8_t Y[16][8], uint8_t Cb[16][8], uint8_t Cr[16][8], uint32_t RGB[16][8]) {
    /**
     * @brief Convertit des blocs YCbCr 16x8 en blocs RGB.
     *
     * Cette fonction prend des blocs de 16x8 pixels Y, Cb et Cr et
     * les convertit en un bloc RGB de 16x8 pixels. Chaque pixel RGB
     * est stocké sous forme d'entier 32 bits.
     *
     * @param Y      Matrice 16x8 de composantes Y.
     * @param Cb     Matrice 16x8 de composantes Cb.
     * @param Cr     Matrice 16x8 de composantes Cr.
     * @param RGB    Matrice 16x8 de pixels RGB en sortie.
     */
    for (int i = 0; i < 16; i++) {
        for (int j = 0; j < 8; j++) {
            uint8_t R, G, B;
            YCbCr_vers_RGB(Y[i][j], Cb[i][j], Cr[i][j], &R, &G, &B);
            RGB[i][j] = (R << 16) | (G << 8) | B;
        }
    }
}