#include<stdio.h>
#include<string.h>
#include "decode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

//Validate decode arguments
Status1 read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    char *p=strstr(argv[2],".bmp");        // Check if source file has .bmp extension
    
    if(p!=NULL && (strcmp(p,".bmp")==0))
    {
        decInfo->src_image_fname=argv[2];     // Store source image name
    }
    else
    {
        printf(".bmp extension of source file is invalid\n");
        return d_failure;
    }
    
    
    if(argv[3]==NULL)   // If output file name not given
    {
        decInfo->dest_image_fname="output";     // Default output file name
    }
    else
    {
        char temp[50];
        strcpy(temp, argv[3]);             // copy because strtok modifies string
        char *token = strtok(temp, ".");   // get name before extension

        if(token != NULL)
        {
            decInfo->dest_image_fname = token;    // Store filename without extension
        }
        else
        {
            decInfo->dest_image_fname = argv[3];
        }
    }
    return d_success;
}

//Open source image file
Status1 open_decode_files(DecodeInfo *decInfo)
{
    // Src Image file
    decInfo->fptr_src_image = fopen(decInfo->src_image_fname, "r");
    // Do Error handling
    if (decInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->src_image_fname);

        return d_failure;
    }
    // No failure return e_success
    return d_success;
}

//Decode and verify magic string
Status1 decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    char image_buffer[8];
    char decoded_string[10];
    int size=strlen(magic_string);
    for(int i=0;i<size;i++)
    {
        fread(image_buffer,8,1,decInfo->fptr_src_image);   // Read 8 bytes from image
        decode_byte_from_lsb(&decoded_string[i],image_buffer);  // Decode character
         
    }
    decoded_string[size]='\0';   // Null terminate string

    if(strcmp(decoded_string,magic_string)!=0)  // Compare decoded string with original magic string
    {
        return d_failure;
    }
    return d_success;   
}

//Decode extension size of secret file
Status1 decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char image_buffer[32];
    fread(image_buffer,32,1,decInfo->fptr_src_image);  // Read 32 bytes
    decInfo->extn_size = decode_size_from_lsb(image_buffer);   // Extract extension size
    return d_success;
}

//Decode secret file extension
Status1 decode_secret_file_extn(DecodeInfo *decInfo)
{
    char image_buffer[8];
    char ch;
    for(int i=0;i<decInfo->extn_size;i++)
    {
        fread(image_buffer,8,1,decInfo->fptr_src_image);  // Read 8 bytes
        decode_byte_from_lsb(&ch,image_buffer);    //Decode character
        decInfo->extn_secret_file[i]=ch;           // Store extension character

    }
    decInfo->extn_secret_file[decInfo->extn_size]='\0';  // Null terminate extension

    char fname[50];
    strcpy(fname,decInfo->dest_image_fname);   // Copy output filename
    strcat(fname,decInfo->extn_secret_file);    // Add extension

    decInfo->fptr_dest_image=fopen(fname,"w");   // Create output file

    if(decInfo->fptr_dest_image==NULL)
        return d_failure;
    return d_success;
}

//Decode secret file size
Status1 decode_secret_file_size(DecodeInfo *decInfo)
{
    char image_buffer[32];
    fread(image_buffer,32,1,decInfo->fptr_src_image);               // Read 32 bytes
    decInfo->size_secret_file=decode_size_from_lsb(image_buffer);   // Extract file size
    return e_success;
}

//Decode secret file data
Status1 decode_secret_file_data(DecodeInfo *decInfo)
{
    
    char image_buffer[8];
    char ch;
    for(int i=0;i<decInfo->size_secret_file;i++)
    {
        fread(image_buffer,8,1,decInfo->fptr_src_image);   // Read encoded data
        decode_byte_from_lsb(&ch,image_buffer);            // Decode character
        fwrite(&ch,1,1,decInfo->fptr_dest_image);          // Write to output file
    }
    
    return d_success;
}

//Decode one byte from LSB of image buffer
Status1 decode_byte_from_lsb(char *data, char *image_buffer)
{
    *data = 0;
    for(int i = 0; i < 8; i++)
    {
        *data = *data | ((image_buffer[i] & 1) << i);    //Extract LSB and reconstruct byte
    }
    return e_success;
}

//Decode 32-bit integer from LSB
Status1 decode_size_from_lsb(char *image_buffer)
{
    int size = 0;
    for(int i = 0; i < 32; i++)
    {
        size = size | ((image_buffer[i] & 1) << i);    // Rebuild integer bit by bit
    }
    return size;
}

//Main decoding process
Status1 do_decoding(DecodeInfo *decInfo)
{
    printf("<------------Started Decoding------------>\n");
    if(open_decode_files(decInfo)==d_success)
    {
        printf("Open files is a success\n");
    }
    else
        return d_failure;

    fseek(decInfo->fptr_src_image,54,SEEK_SET);   // Skip BMP header

    if(decode_magic_string(MAGIC_STRING,decInfo)==d_success)
    {
        printf("decoded magic string successfully\n");
    }
    else
    {
        printf("decoded magic string is not successful\n");
        return d_failure;
    }

    if(decode_secret_file_extn_size(decInfo)==d_success)
    {
        printf("Decoded secret file extension size successfully\n");
    }
    else
    {
        printf("Decoding secret file extension size not successful\n");
        return d_failure;
    }

    if(decode_secret_file_extn(decInfo)==d_success)
    {
        printf("Decoded secret file extension successfully\n");
    }
    else
    {
        printf("Decoding secret file extension not successful\n");
        return d_failure;
    }

    if(decode_secret_file_size(decInfo)==d_success)
    {
        printf("Decoded secret file size successfully\n");
    }
    else
    {
        printf("Decoded secret file size not successful\n");
        return d_failure;
    }

    if(decode_secret_file_data(decInfo)==d_success)
    {
        printf("Decoded secret file data successfully\n");
    }
    else
    {
        printf("Decoded secret file data not successful\n");
        return d_failure;
    }

    printf("Decoding is Successful\n");
    return d_success;


}
