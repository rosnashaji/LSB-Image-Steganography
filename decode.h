#ifndef DECODE_H
#define DECODE_H
#include <stdio.h>

#include "types.h" // Contains user defined types



typedef struct _DecodeInfo
{
    /* Source Image info */
    char *src_image_fname; // To store the src image name
    FILE *fptr_src_image;  // To store the address of the src image

    /* Secret File Info */
    char *secret_fname;       // To store the secret file name
    FILE *fptr_secret;        // To store the secret file address
    char extn_secret_file[5]; // To store the Secret file extension
    long size_secret_file;    // To store the size of the secret data
    int extn_size;            // To store the size of secret file extension

    /* Stego Image Info */
    char *dest_image_fname; // To store the dest file name
    FILE *fptr_dest_image;  // To store the address of stego image

} DecodeInfo;

/* Decoding function prototype */

/* Read and validate Decode args from argv */
Status1 read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status1 do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p files*/
Status1 open_decode_files(DecodeInfo *decInfo);

/* Store Magic String */
Status1 decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

/*Decode extension size*/
Status1 decode_secret_file_extn_size(DecodeInfo *decInfo);

/* Decode secret file extenstion */
Status1 decode_secret_file_extn(DecodeInfo *decInfo);

/* Decode secret file size */
Status1 decode_secret_file_size(DecodeInfo *decInfo);

/* Decode secret file data*/
Status1 decode_secret_file_data(DecodeInfo *decInfo);

/* Decode a byte from LSB of image data array */
Status1 decode_byte_from_lsb(char *data, char *image_buffer);

// Decode a size from lsb
Status1 decode_size_from_lsb(char *imageBuffer);


#endif
