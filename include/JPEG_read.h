#ifndef JPEG_READ_H
#define JPEG_READ_H

#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint8_t precision;
    uint8_t data[64];
} QuantTable;

typedef struct {
    uint8_t bits[16];
    uint16_t total_values;
    uint8_t *values;
} HuffmanTable;

typedef struct {
    uint8_t length;
    uint16_t width;
    uint16_t height;
    uint8_t precision;
    uint8_t num_components;
    uint8_t component_id[3];
    uint8_t sampling_factor_h[3];
    uint8_t sampling_factor_v[3];
    uint8_t IQindex[3];
} FrameInfo;

typedef struct {
    uint8_t ICIndex;
    uint8_t IHDCINdex;
    uint8_t IHACIndex;
} ScanComponent;

typedef struct {
    uint8_t length;
    QuantTable quant_tables[4];
    HuffmanTable huffman_dc_tables[4];
    HuffmanTable huffman_ac_tables[4];
    FrameInfo frame_info;
    ScanComponent *scan_components;
    uint8_t Ss;  
    uint8_t Se; 
    uint8_t Ah;  
    uint8_t Al; 
} JPEGInfo;

uint8_t read_byte(FILE *f);
uint16_t read_word(FILE *f);
void read_jpeg(FILE *f, JPEGInfo *jpeginfo);
void read_quantization_tables(FILE *f, JPEGInfo *jpeginfo);
void read_huffman_tables(FILE *f, JPEGInfo *jpeginfo);
void read_frame_info(FILE *f, JPEGInfo *jpeginfo);
void read_data(FILE *f, JPEGInfo *jpeginfo);

#endif