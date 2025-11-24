
#include "sys/alt_stdio.h"         
#include "sys/alt_driver.h"        
#include "alt_types.h"             
#include "altera_avalon_pio_regs.h" 
#include "system.h"                
#include "myfile.h"
#include "myfile.c"              
#include <math.h>                  
#include <sys/alt_alarm.h>         
#include <altera_up_avalon_video_pixel_buffer_dma.h> 

// Global Variables for Rotation
double theta;
double shifted_row, shifted_col;
double original_row, original_col;

alt_up_pixel_buffer_dma_dev *my_pixel_buffer; 

// Function to clear the screen (buffer) using the pixel buffer DMA
void clearScreen() {
    alt_putstr("Clearing Buffer\n");
    alt_up_pixel_buffer_dma_clear_screen(my_pixel_buffer, 0);
    alt_putstr("Buffer Cleared\n");
}

// Function to handle pixel rotation
void pixel_code(int i, int j) {
    shifted_row = i - 240 / 2;
    shifted_col = j - 320 / 2;

    // Calculate original coordinates after rotation
    original_row = round((shifted_row * cos(theta) - shifted_col * sin(theta)) + 240 / 2);
    original_col = round((shifted_row * sin(theta) + shifted_col * cos(theta)) + 320 / 2);

    // Ensure the rotated image is within bounds
    if (original_row >= 0 && original_row < 240 && original_col >= 0 && original_col < 320) {
        alt_up_pixel_buffer_dma_draw(my_pixel_buffer,
            (myimage[(i * 320 * 3 + j * 3 + 2)]) +
            (myimage[(i * 320 * 3 + j * 3 + 1)] << 8) +
            (myimage[(i * 320 * 3 + j * 3 + 0)] << 16),
            original_col, original_row);
    }
}

// Function to rotate and display the image
void frame_function() {
    for (int i = 0; i < 240; i++) {
        for (int j = 0; j < 320; j++) {
            pixel_code(i, j);
        }
    }
}

int main() {
    alt_putstr("CSCE 313 - Project 3\n");

    // Initialize the pixel buffer
    my_pixel_buffer = alt_up_pixel_buffer_dma_open_dev("/dev/dma_buffer");
    if (!my_pixel_buffer) {
        alt_putstr("Error opening pixel buffer\n");
        return 1;
    }

    // Clear the screen initially
    clearScreen();

    alt_u8 mode = 0;
    alt_u8 lastmode = 0x14;
    float scale = 1.0;

    while (1) {
        mode = IORD_ALTERA_AVALON_PIO_DATA(SYSTEM_MODES_BASE);

        // Mode 0: Standard Image
        if (mode == 0x00 && lastmode != 0x00) {
            lastmode = 0x00;
            alt_putstr("Display image at 1.0 scale\n");
            scale = 1.0;
            clearScreen();

            for (int i = 0; i < 320; i++) {
                for (int j = 0; j < 320; j++) {
                    alt_up_pixel_buffer_dma_draw(my_pixel_buffer,
                        (myimage[(i * 320 * 3 + j * 3 + 2)]) +
                        (myimage[(i * 320 * 3 + j * 3 + 1)] << 8) +
                        (myimage[(i * 320 * 3 + j * 3 + 0)] << 16),
                        j * scale, i * scale);
                }
            }
        }

        // Mode 1: Scale 0.5x
        if (mode == 0x01 && lastmode != 0x01) {
            lastmode = 0x01;
            alt_putstr("Display image at 0.5 scale\n");
            scale = 0.5;
            clearScreen();

            for (int i = 0; i < 320; i++) {
                for (int j = 0; j < 320; j++) {
                    alt_up_pixel_buffer_dma_draw(my_pixel_buffer,
                        (myimage[(i * 320 * 3 + j * 3 + 2)]) +
                        (myimage[(i * 320 * 3 + j * 3 + 1)] << 8) +
                        (myimage[(i * 320 * 3 + j * 3 + 0)] << 16),
                        j * scale, i * scale);
                }
            }
        }

        // Mode 2: Scale 2x
        if (mode == 0x02 && lastmode != 0x02) {
            lastmode = 0x02;
            alt_putstr("Display image at 2.0 scale\n");
            scale = 2.0;
            clearScreen();

            for (int i = 0; i < 320; i++) {
                for (int j = 0; j < 320; j++) {
                    alt_up_pixel_buffer_dma_draw(my_pixel_buffer,
                        (myimage[(i * 320 * 3 + j * 3 + 2)]) +
                        (myimage[(i * 320 * 3 + j * 3 + 1)] << 8) +
                        (myimage[(i * 320 * 3 + j * 3 + 0)] << 16),
                        j * scale, i * scale);
                }
            }
        }

        // Mode 3: Rotate Image
        if (mode == 0x03 && lastmode != 0x03) {
            lastmode = 0x03;
            alt_putstr("Rotating Image...\n");

            // Rotate image over four angles (0°, 90°, 180°, 270°)
            for (int t = 0; t > -360; t -= 90) {
                theta = (t * M_PI) / 180;
                clearScreen();
                frame_function();
            }
        }
    }
    return 0;
}
