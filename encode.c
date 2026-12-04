#include <stdio.h>
#include <string.h>

#include "encode.h"
#include "types.h"
#include "common.h"


/* Check operation type */
OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
    {
        return e_encode;
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}


/* Read and validate Encode arguments */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    /* Source image */
    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("ERROR: Source image should be a .bmp file\n");
        return e_failure;
    }

    encInfo->src_image_fname = argv[2];

    /* Secret file */
    encInfo->secret_fname = argv[3];

    /* Stego image */
    if (argv[4] != NULL)
    {
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego_img.bmp";
    }

    return e_success;
}


/* Get image size */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width;
    uint height;

    /* Seek to width */
    fseek(fptr_image, 18, SEEK_SET);

    /* Read width */
    fread(&width, sizeof(int), 1, fptr_image);

    /* Read height */
    fread(&height, sizeof(int), 1, fptr_image);

    printf("width = %u\n", width);
    printf("height = %u\n", height);

    /* 3 bytes per pixel for 24-bit BMP */
    return width * height * 3;
}


/* Get file size */
uint get_file_size(FILE *fptr)
{
    long size;

    fseek(fptr, 0, SEEK_END);

    size = ftell(fptr);

    rewind(fptr);

    return size;
}


/* Open source, secret and stego files */
Status open_files(EncodeInfo *encInfo)
{
    /* Source image */
    encInfo->fptr_src_image =
        fopen(encInfo->src_image_fname, "rb");

    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");

        fprintf(stderr,
                "ERROR: Unable to open file %s\n",
                encInfo->src_image_fname);

        return e_failure;
    }


    /* Secret file */
    encInfo->fptr_secret =
        fopen(encInfo->secret_fname, "rb");

    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");

        fprintf(stderr,
                "ERROR: Unable to open file %s\n",
                encInfo->secret_fname);

        fclose(encInfo->fptr_src_image);

        return e_failure;
    }


    /* Stego image */
    encInfo->fptr_stego_image =
        fopen(encInfo->stego_image_fname, "wb");

    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");

        fprintf(stderr,
                "ERROR: Unable to open file %s\n",
                encInfo->stego_image_fname);

        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);

        return e_failure;
    }

    return e_success;
}


/* Check image capacity */
Status check_capacity(EncodeInfo *encInfo)
{
    uint required_size;

    required_size =
        (strlen(MAGIC_STRING) +
         strlen(encInfo->extn_secret_file) +
         sizeof(long) +
         encInfo->size_secret_file) * 8;

    if (encInfo->image_capacity >= required_size)
    {
        return e_success;
    }
    else
    {
        printf("ERROR: Insufficient image capacity\n");

        return e_failure;
    }
}


/* Copy BMP header */
Status copy_bmp_header(FILE *fptr_src_image,
                       FILE *fptr_dest_image)
{
    char header[54];

    rewind(fptr_src_image);

    if (fread(header, 54, 1, fptr_src_image) != 1)
    {
        return e_failure;
    }

    if (fwrite(header, 54, 1, fptr_dest_image) != 1)
    {
        return e_failure;
    }

    return e_success;
}


/* Encode one byte into LSB of 8 image bytes */
Status encode_byte_to_lsb(char data,
                          char *image_buffer)
{
    int i;

    for (i = 0; i < 8; i++)
    {
        image_buffer[i] =
            (image_buffer[i] & 0xFE) |
            ((data >> (7 - i)) & 1);
    }

    return e_success;
}


/* Encode data into image */
Status encode_data_to_image(char *data,
                            int size,
                            FILE *fptr_src_image,
                            FILE *fptr_stego_image)
{
    char image_buffer[8];

    int i;

    for (i = 0; i < size; i++)
    {
        /* Read 8 image bytes */
        if (fread(image_buffer,
                  8,
                  1,
                  fptr_src_image) != 1)
        {
            return e_failure;
        }

        /* Encode one byte */
        encode_byte_to_lsb(data[i],
                           image_buffer);

        /* Write modified 8 bytes */
        if (fwrite(image_buffer,
                   8,
                   1,
                   fptr_stego_image) != 1)
        {
            return e_failure;
        }
    }

    return e_success;
}


/* Encode Magic String */
Status encode_magic_string(const char *magic_string,
                           EncodeInfo *encInfo)
{
    if (encode_data_to_image(
            (char *)magic_string,
            strlen(magic_string),
            encInfo->fptr_src_image,
            encInfo->fptr_stego_image) == e_success)
    {
        return e_success;
    }

    return e_failure;
}


/* Encode secret file extension */
Status encode_secret_file_extn(const char *file_extn,
                               EncodeInfo *encInfo)
{
    if (encode_data_to_image(
            (char *)file_extn,
            strlen(file_extn),
            encInfo->fptr_src_image,
            encInfo->fptr_stego_image) == e_success)
    {
        return e_success;
    }

    return e_failure;
}


/* Encode secret file size */
Status encode_secret_file_size(long file_size,
                               EncodeInfo *encInfo)
{
    if (encode_data_to_image(
            (char *)&file_size,
            sizeof(long),
            encInfo->fptr_src_image,
            encInfo->fptr_stego_image) == e_success)
    {
        return e_success;
    }

    return e_failure;
}


/* Encode secret file data */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;

    rewind(encInfo->fptr_secret);

    while (fread(&ch,
                 sizeof(char),
                 1,
                 encInfo->fptr_secret) == 1)
    {
        if (encode_data_to_image(
                &ch,
                1,
                encInfo->fptr_src_image,
                encInfo->fptr_stego_image) == e_failure)
        {
            return e_failure;
        }
    }

    return e_success;
}


/* Copy remaining image data */
Status copy_remaining_img_data(FILE *fptr_src,
                               FILE *fptr_dest)
{
    char buffer[1024];

    int bytes_read;

    while ((bytes_read =
            fread(buffer,
                  1,
                  sizeof(buffer),
                  fptr_src)) > 0)
    {
        if (fwrite(buffer,
                   1,
                   bytes_read,
                   fptr_dest) != bytes_read)
        {
            return e_failure;
        }
    }

    return e_success;
}


/* Perform encoding */
Status do_encoding(EncodeInfo *encInfo)
{
    char *dot;


    /* Open files */
    printf("Opening required files...\n");

    if (open_files(encInfo) == e_failure)
    {
        printf("ERROR: Failed to open files\n");

        return e_failure;
    }

    printf("Opened all required files successfully\n");


    /* Get image capacity */
    encInfo->image_capacity =
        get_image_size_for_bmp(
            encInfo->fptr_src_image);

    printf("Image capacity = %u\n",
           encInfo->image_capacity);


    /* Get secret file size */
    encInfo->size_secret_file =
        get_file_size(
            encInfo->fptr_secret);

    printf("Secret file size = %ld\n",
           encInfo->size_secret_file);


    /* Get secret file extension */
    dot = strrchr(encInfo->secret_fname, '.');

    if (dot != NULL)
    {
        strcpy(encInfo->extn_secret_file,
               dot);
    }
    else
    {
        strcpy(encInfo->extn_secret_file,
               "");
    }

    printf("Secret file extension = %s\n",
           encInfo->extn_secret_file);


    /* Check capacity */
    if (check_capacity(encInfo) == e_failure)
    {
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    printf("Capacity check successful\n");


    /* Copy BMP header */
    if (copy_bmp_header(
            encInfo->fptr_src_image,
            encInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Failed to copy BMP header\n");

        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    printf("BMP header copied successfully\n");


    /* Encode magic string */
    printf("Encoding magic string...\n");

    if (encode_magic_string(
            MAGIC_STRING,
            encInfo) == e_failure)
    {
        printf("ERROR: Failed to encode magic string\n");

        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }


    /* Encode secret file extension */
    printf("Encoding secret file extension...\n");

    if (encode_secret_file_extn(
            encInfo->extn_secret_file,
            encInfo) == e_failure)
    {
        printf("ERROR: Failed to encode secret extension\n");

        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }


    /* Encode secret file size */
    printf("Encoding secret file size...\n");

    if (encode_secret_file_size(
            encInfo->size_secret_file,
            encInfo) == e_failure)
    {
        printf("ERROR: Failed to encode secret file size\n");

        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }


    /* Encode secret file data */
    printf("Encoding secret file data...\n");

    if (encode_secret_file_data(encInfo) == e_failure)
    {
        printf("ERROR: Failed to encode secret data\n");

        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }


    /* Copy remaining image data */
    printf("Copying remaining image data...\n");

    if (copy_remaining_img_data(
            encInfo->fptr_src_image,
            encInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Failed to copy remaining image data\n");

        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }


    printf("Encoding completed successfully\n");


    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    return e_success;
}