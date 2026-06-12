/*
Name : Rosna Shaji
ID : 25040B-014
Date : 15-03-2026
Description : Project 2:- LSB IMAGE DIGITAL STEGANOGRAPHY
              Functionalities:
              Encoding :- The encoding functionality hides a secret file inside a BMP image using the Least Significant Bit (LSB) technique. 
                          The program reads the source image and embeds the secret file data into the image bytes by modifying the
                          least significant bits. This process creates a stego image that looks the same as the original image but contains
                          the hidden secret data.
              Decoding :- The decoding functionality extracts the hidden secret file from the stego image. The program reads the encoded 
                          bits from the image, reconstructs the original data, and writes it into a new output file with the correct file
                          extension.
*/
#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

// Function prototype to check whether user selected encode or decode
OperationType check_operation_type(char *);

int main(int argc, char *argv[])
{
    // Check if minimum arguments are provided
    if(argc<2)
    {
        printf("Invalid number of arguments\n");
        printf("Encoding: ./a.out -e <.bmp_file> <.text_file> [output file]\nDecoding: ./a.out -d <.bmp_file> [output file]\n");
        return e_failure;
    }
    if(check_operation_type(argv[1])==e_encode)  // Check if user selected encoding
    {
        printf("Selected encoding\n");
        EncodeInfo encInfo;                // Structure to store encoding information

        if(read_and_validate_encode_args(argv,&encInfo)==e_success)   // Validate encoding arguments
        {
            printf("read and validate encode arguments is success\n");
            do_encoding(&encInfo);  // Perform encoding operation
        }
        else
        {
            printf("Invalid encoding arguments\n");
            return e_failure;
        }
    }
    else if(check_operation_type(argv[1])==e_decode)  // Check if user selected decoding
    {
        printf("Selected decoding\n");
        DecodeInfo decInfo;              // Structure to store decoding information

        if(read_and_validate_decode_args(argv,&decInfo) == d_success)      // Validate decoding arguments
        {
            printf("Read and validate decode arguments is success\n");
            do_decoding(&decInfo);    // Perform decoding operation
        }
        else
        {
            printf("Invalid decoding arguments\n");
            return e_failure;
        }
    } 
    else     // If user entered wrong option
    {
        printf("Invalid symbol, Use either -e or -d\n");
        return e_failure;
    }   
    
}

OperationType check_operation_type(char *symbol)  // Function to determine operation type based on command-line argument
{
    if(strcmp(symbol,"-e")==0)      // If user enters "-e", return encode operation
    {
        return e_encode;
    }
    else if(strcmp(symbol,"-d")==0)    // If user enters "-d", return decode operation
    {
        return e_decode;
    }
    return e_unsupported;       // If neither encode nor decode option is given
}
