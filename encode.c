#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    // Find the size of secret file data
    uint size;
    fseek(fptr,0,SEEK_END);     // Move pointer to end of file
    size=ftell(fptr);           // Get file size
    rewind(fptr);               // Move pointer back to beginning
    return size;                // Return secret file size
}


/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */


//Validate command line arguments for encoding
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *p=strstr(argv[2],".bmp");        // Check for .bmp extension
    {
        if(p!=NULL && (strcmp(p,".bmp")==0))
        {
            encInfo->src_image_fname=argv[2];   // Store source image file name
        }
        else
        {
            printf(".bmp extension of source file is invalid\n");
            return e_failure;
        }
    }
    char *q=strstr(argv[3],".");     // Find extension of secret file
    if(q!=NULL)
    {
        if((strcmp(q,".txt")==0) || (strcmp(q,".c")==0) ||(strcmp(q,".sh")==0))
        {
            encInfo->secret_fname=argv[3];     // Store secret file name

            strcpy(encInfo->extn_secret_file, q);     // Store secret file extension

        }
        else
        {
            printf("secret file must be .txt, .c or .sh\n");
            return e_failure;
        }
    }
    else
    {
        printf("Error: Secret file has no extension\n");
        return e_failure;
    }    
    
    if(argv[4]==NULL)     // If destination file not provided
    {
        encInfo->dest_image_fname="default.bmp";    // Use default name
    }
    else
    {
        char *r=strstr(argv[4],".bmp");     // Validate destination file extension
        {
            if(r!=NULL && (strcmp(r,".bmp")==0))
            {
                encInfo->dest_image_fname=argv[4];    // Store destination file name
            }
            else
            {
                printf(".bmp extension of destination file is invalid\n");
                return e_failure;
            }
        }
    }
    return e_success;
}

//Open required files for encoding
Status open_encode_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_dest_image = fopen(encInfo->dest_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_dest_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->dest_image_fname);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

//Check if image has enough capacity to store secret data
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity=get_image_size_for_bmp(encInfo->fptr_src_image);  // Get image capacity
    encInfo->size_secret_file=get_file_size(encInfo->fptr_secret);            // Get secret file size

    if(encInfo->image_capacity > 16+32+32+32+(encInfo->size_secret_file*8))
    {
        return e_success;
    }
    return e_failure;
}

//Copy first 54 bytes (BMP header) from source image to destination image
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    rewind(fptr_src_image);  // Move pointer to beginning
    char image_buffer[54];

    fread(image_buffer,54,1,fptr_src_image);      // Read header
    fwrite(image_buffer,54,1,fptr_dest_image);    // Write header

    if(ftell(fptr_src_image)==54 && ftell(fptr_dest_image)==54)  
    {
        return e_success;
    }
    return e_failure;
}

//Encode magic string
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char image_buffer[8];
    int size=strlen(magic_string);
    for(int i=0;i<size;i++)
    {
        fread(image_buffer,8,1,encInfo->fptr_src_image);   // Read 8 bytes
        encode_byte_to_lsb(magic_string[i],image_buffer);  
        fwrite(image_buffer,8,1,encInfo->fptr_dest_image);  // Write modified bytes  
    }
    if(ftell(encInfo->fptr_src_image) == ftell(encInfo->fptr_dest_image))  // Check if both pointers match
    {
        return e_success;
    }
    return e_failure;
}

//Encode extension size of secret file
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{

    char image_buffer[32];
    fread(image_buffer,32,1,encInfo->fptr_src_image); // Read 32 bytes
    encode_size_to_lsb(size,image_buffer);           // Encode extension size
    fwrite(image_buffer,32,1,encInfo->fptr_dest_image);

    if(ftell(encInfo->fptr_src_image) == ftell(encInfo->fptr_dest_image)) // Check if both pointers match
    {
        return e_success;
    }
    return e_failure;

}

//Encode secret file extension
Status encode_secret_file_extn(const char *file_extn,EncodeInfo *encInfo)
{
    char image_buffer[8];
    int extn_size=strlen(encInfo->extn_secret_file);    // Get length of secret file extension
    for(int i=0;i<extn_size;i++)
    {
        fread(image_buffer,8,1,encInfo->fptr_src_image);  // Read 8 bytes from source image
        encode_byte_to_lsb(file_extn[i],image_buffer);    // Encode extension character into LSB
        fwrite(image_buffer,8,1,encInfo->fptr_dest_image);   // Write modified bytes to destination image
    }
    if(ftell(encInfo->fptr_src_image) == ftell(encInfo->fptr_dest_image))  // Check both file pointers
    {
        return e_success;
    }
    return e_failure;
}

//Encode secret file size
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char image_buffer[32];
    fread(image_buffer,32,1,encInfo->fptr_src_image);  // Read 32 bytes from source image
    encode_size_to_lsb(file_size,image_buffer);        // Encode file size into LSB
    fwrite(image_buffer,32,1,encInfo->fptr_dest_image);   // Write modified bytes to destination image

    if(ftell(encInfo->fptr_src_image) == ftell(encInfo->fptr_dest_image))  // Verify file pointer positions
    {
        return e_success;
    }
    return e_failure;
}

//Encode secret file data
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    rewind(encInfo->fptr_secret);    // Move pointer to beginning of secret file
    char secret_file_data[encInfo->size_secret_file];   // Buffer to store secret file content
    fread(secret_file_data,encInfo->size_secret_file,1,encInfo->fptr_secret);  // Read secret file data


    char image_buffer[8];
    for(int i=0;i<encInfo->size_secret_file;i++)
    {
        fread(image_buffer,8,1,encInfo->fptr_src_image);   // Read 8 bytes from source image
        encode_byte_to_lsb(secret_file_data[i],image_buffer);  // Encode secret data byte into LSB
        fwrite(image_buffer,8,1,encInfo->fptr_dest_image);  // Write encoded bytes to destination image
    }
    if(ftell(encInfo->fptr_src_image) == ftell(encInfo->fptr_dest_image))  // Check if both pointers match
    {
        return e_success;
    }
    return e_failure;
}

//Copy remaining image data after encoding
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while(fread(&ch, 1, 1, fptr_src) == 1)   // Read remaining bytes
    {
        fwrite(&ch, 1, 1, fptr_dest);       // Write to destination
    }

    if(ftell(fptr_src) == ftell(fptr_dest))  // Check if both pointers match
    {
        return e_success;
    }
    return e_failure;

}

//Encode one byte of data into LSB of image buffer
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    int binary[8];
    for(int i=0;i<8;i++)
    {
        binary[i]=data & 1;                         //Extract LSB
        data>>=1;                                   //Shift data
        image_buffer[i]=image_buffer[i]&0xFE;       //Clear LSB
        image_buffer[i]=image_buffer[i]|binary[i];  //Store bit
    }
    return e_success;
}

//Encode integer size into 32 bits of image
Status encode_size_to_lsb(int size, char *imageBuffer)
{
    int binary[32];
    for(int i = 0; i < 32; i++)
    {
        binary[i] = size & 1;                        // Get LSB bit
        size >>= 1;                                  // Right shift size

        imageBuffer[i] = imageBuffer[i] & 0xFE;      // Clear LSB
        imageBuffer[i] = imageBuffer[i] | binary[i]; // Store bit
    }
    return e_success;
}

//Main encoding process
Status do_encoding(EncodeInfo *encInfo)
{
    printf("<------------Started Encoding------------>\n");
    if(open_encode_files(encInfo)==e_success)
    {
        printf("Open files is a success\n");
    }
    else
        return e_failure;

    if(check_capacity(encInfo)==e_success)
    {
        printf("Check capacity is success\n");
    }
    else
    {
        printf("check capacity is not success\n");
        return e_failure;
    }

    if(copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_dest_image)==e_success)
    {
        printf("Copied Bmp header successfully\n");
    }
    else
    {
        printf("Copied Bmp header is not successful\n");
        return e_failure;
    }

    if(encode_magic_string(MAGIC_STRING,encInfo)==e_success)
    {
        printf("Encoded magic string successfully\n");
    }
    else
    {
        printf("Encoded magic string is not successful\n");
        return e_failure;
    }

    int extn_size=strlen(encInfo->extn_secret_file);

    if(encode_secret_file_extn_size(extn_size,encInfo)==e_success)
    {
        printf("Encoded secret file extension size successfully\n");
    }
    else
    {
        printf("Encoded secret file extension size not successful\n");
        return e_failure;
    }

    if(encode_secret_file_extn(encInfo->extn_secret_file,encInfo)==e_success)
    {
        printf("Encoded secret file extension successfully\n");
    }
    else
    {
        printf("Encoded secret file extension not successful\n");
        return e_failure;
    }

    if(encode_secret_file_size(encInfo->size_secret_file,encInfo)==e_success)
    {
        printf("Encoded secret file size successfully\n");
    }
    else
    {
        printf("Encoded secret file size not successful\n");
        return e_failure;
    }

    if(encode_secret_file_data(encInfo)==e_success)
    {
        printf("Encoded secret file data successfully\n");
    }
    else
    {
        printf("Encoded secret file data not successful\n");
        return e_failure;
    }

    if(copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_dest_image)==e_success)
    {
        printf("Copied remaining data successfully\n");
    }
    else
    {
        printf("Copying remaining data is not successful\n");
    }
    printf("Encoding is Successful\n");
    return e_success;


}
