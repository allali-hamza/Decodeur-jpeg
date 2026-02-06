#ifndef INTERMEDIAIRE_H
#define INTERMEDIAIRE_H

#include <stdint.h>

void zigzag_inverse(int16_t input[64], int16_t output[8][8]);
unsigned char limite(double valeur);
void idct(int16_t input[8][8], uint8_t output[8][8]);
void conversion_YCbCr_vers_RGB(uint8_t blockY[8][8], uint8_t blockCb[8][8], uint8_t blockCr[8][8], uint32_t blockRGB[8][8]);

void upsample_version_naive(uint8_t input[8][8], uint8_t output[16][16]);
void upsample_version_horizontale(uint8_t input[8][8], uint8_t output[8][16]);
void upsample_version_verticale(uint8_t input[8][8], uint8_t output[16][8]);
void conversion_YCbCr_vers_RGB_16_16(uint8_t Y[16][16], uint8_t Cb[16][16], uint8_t Cr[16][16], uint32_t RGB[16][16]);
void conversion_YCbCr_vers_RGB_8_16(uint8_t Y[8][16], uint8_t Cb[8][16], uint8_t Cr[8][16], uint32_t RGB[8][16] );
void conversion_YCbCr_vers_RGB_16_8(uint8_t Y[16][8], uint8_t Cb[16][8], uint8_t Cr[16][8], uint32_t RGB[16][8]);
void idct_rápido(int16_t input[8][8], uint8_t output[8][8]);
#endif