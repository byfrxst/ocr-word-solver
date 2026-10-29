#ifndef CHARACTER_IMAGE_H
#define CHARACTER_IMAGE_H

/*
 * Interface between the image module and the neural network
 * (see contrat_d_interface.md, section 2.1).
 * The network can include this header directly.
 */

/* Width and height of the normalized letter images. */
#define CHARACTER_SIZE 16

typedef struct
{
    int width;             /* image width (CHARACTER_SIZE) */
    int height;            /* image height (CHARACTER_SIZE) */
    unsigned char *pixels; /* 1D binary array (0 = background, 1 = ink) */
} CharacterImage;

#endif /* CHARACTER_IMAGE_H */
