#ifndef PPM_H
#define PPM_H

#include <stdint.h>
#include "JPEG_read.h"
void ecriture_en_ppm(uint32_t *image_RGB, const char *nom_du_fichier, JPEGInfo *jpeginfo);
void nom_fichier_destination(const char *chemin, char *output);
void liberer_jpeginfo(JPEGInfo *jpeginfo);
#endif