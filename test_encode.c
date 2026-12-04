#include <stdio.h>

#include "encode.h"
#include "types.h"

int main()
{
    EncodeInfo encInfo;

    /* Input files */
    encInfo.src_image_fname = "beautiful.bmp";
    encInfo.secret_fname = "secret.txt";

    /* Output file */
    encInfo.stego_image_fname = "stego_img.bmp";


    /* Perform encoding */
    if (do_encoding(&encInfo) == e_failure)
    {
        printf("ERROR: Encoding failed\n");

        return 1;
    }


    printf("SUCCESS: Encoding completed successfully\n");

    return 0;
}