#include "sys/alt_stdio.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <altera_up_avalon_video_pixel_buffer_dma.h>
#include "alt_types.h"
#include "system.h"
#include <sys/alt_alarm.h>
#include <altera_avalon_performance_counter.h>
#include <altera_avalon_mutex.h>
#include <io.h>

#define IMAGE_WIDTH 320
#define IMAGE_HEIGHT 240
#define PERFORMANCE_COUNTER_0_BASE 0x203040 
#define NUM_CPUS 2 

unsigned char myimage[IMAGE_HEIGHT][IMAGE_WIDTH][3];

// Declare global variables
double theta, cos_theta, sin_theta;
double shifted_row;
double shifted_col;
double original_row, original_col;
alt_up_pixel_buffer_dma_dev *my_pixel_buffer;

// Forward declare functions
void frame_function();
void pixel_code(int i, int j);



int main() {

	void barrier() {
	    volatile alt_u32 *counters = 0x20000;
	    int i, count;
	    alt_mutex_dev *my_mutex;
	    alt_u32 cpuid;

	    cpuid = ALT_CPU_CPU_ID_VALUE; // or __builtin_rdctl(5);
	    my_mutex = altera_avalon_mutex_open("/dev/mutex_0");

	    if (!my_mutex) {
	        alt_printf("error opening mutex");
	        return;
	    }

	    for (i = 0; i < NUM_CPUS; i++) {
	        if (i != cpuid) {
	            altera_avalon_mutex_lock(my_mutex, 1);

	            // Give the counter value from the on-chip memory
	            count = IORD_32DIRECT(&counters[i], 0);
	            count++;

	            // new counter value to the on-chip memory
	            IOWR_32DIRECT(&counters[i], 0, count);

	            altera_avalon_mutex_unlock(my_mutex);
	        }
	    }

	    do {
	        // Processor incremented by other CPU
	        count = IORD_32DIRECT(&counters[cpuid], 0);
	    } while (count != NUM_CPUS - 1);

	    // CPU counter is incremented
	    altera_avalon_mutex_lock(my_mutex, 1);
	    IOWR_32DIRECT(&counters[cpuid], 0, 0);
	    altera_avalon_mutex_unlock(my_mutex);

	    altera_avalon_mutex_close(my_mutex);
	}

    my_pixel_buffer = alt_up_pixel_buffer_dma_open_dev("/dev/dma_buffer");
    if (!my_pixel_buffer) {
        printf("Error opening pixel buffer\n");
        return -1;
    }

    // Clearscreen
    alt_up_pixel_buffer_dma_clear_screen(my_pixel_buffer, 0);

    // Frame time measurement
    int ticks_per_second = alt_ticks_per_second();
    int ticks_start, ticks_end, frame_ticks;
    unsigned long long duration, total_cycles;
    unsigned long long total_pixels = IMAGE_WIDTH * IMAGE_HEIGHT;
    double clock_frequency = 50e6; // Assuming 50 MHz clock
    double execution_time_per_pixel, total_execution_time;

    int number_of_instructions = 100;

    while (1) {
    
        for (int t = 0; t > -360; t -= 45) {
            theta = (t * M_PI) / 180.0f;
            cos_theta = cosf(theta);
            sin_theta = sinf(theta);

            // Frame time and cycle 
            ticks_start = alt_nticks();
            PERF_RESET(PERFORMANCE_COUNTER_0_BASE);
            PERF_START_MEASURING(PERFORMANCE_COUNTER_0_BASE);

            alt_up_pixel_buffer_dma_clear_screen(my_pixel_buffer, 0);
            frame_function();

            PERF_STOP_MEASURING(PERFORMANCE_COUNTER_0_BASE);
            ticks_end = alt_nticks();

            frame_ticks = ticks_end - ticks_start;
            duration = (unsigned long long) frame_ticks / (unsigned long long) ticks_per_second;
            total_cycles = perf_get_total_time((void*)PERFORMANCE_COUNTER_0_BASE);

            printf("Total cycles measured: %llu\n", total_cycles);

            // Check total cycles
            if (total_cycles > 0) {
                // Execution time per pixel calc
                execution_time_per_pixel = (float)total_cycles / clock_frequency;

                // Total execution time for one frame
                total_execution_time = execution_time_per_pixel * total_pixels;

                printf("Rotation angle: %d degrees\n", -t);
                printf("Total frame duration: %llu seconds\n", duration);
                printf("Total performance cycle count for frame: %llu\n", total_cycles);
                printf("Execution time per pixel: %.6f seconds\n", execution_time_per_pixel);
                printf("Total execution time for frame: %.6f seconds\n", total_execution_time);
                printf("Number of instructions executed by pixel_code: %d\n\n", number_of_instructions);
            } else {
                printf("Error: total_cycles is zero, skipping execution time calculation.\n");
            }
        }
    }

    return 0;
}

void frame_function() {
    for (int i = 1; i < IMAGE_HEIGHT; i+=2) {
        for (int j = 0; j < IMAGE_WIDTH; j++) {
            unsigned long long start_cycles, end_cycles, pixel_cycles;

            PERF_RESET(PERFORMANCE_COUNTER_0_BASE);
            PERF_START_MEASURING(PERFORMANCE_COUNTER_0_BASE);
            start_cycles = perf_get_total_time((void*)PERFORMANCE_COUNTER_0_BASE);

            pixel_code(i, j);

            
            end_cycles = perf_get_total_time((void*)PERFORMANCE_COUNTER_0_BASE);
            PERF_STOP_MEASURING(PERFORMANCE_COUNTER_0_BASE);

            pixel_cycles = end_cycles - start_cycles;

        
            if (i == 0 && j == 0) {
                printf("Estimated cycles for pixel_code execution: %llu\n", pixel_cycles);
            }
        }
    }
}

void pixel_code(int i, int j) {
    shifted_row = i - IMAGE_HEIGHT / 2.0f;
    shifted_col = j - IMAGE_WIDTH / 2.0f;

    // Calc original row/column after rotation using cos_theta and sin_theta
    original_row = round((shifted_row * cos_theta - shifted_col * sin_theta) + IMAGE_HEIGHT / 2.0f);
    original_col = round((shifted_row * sin_theta + shifted_col * cos_theta) + IMAGE_WIDTH / 2.0f);

    // Check coordinates are within bounds
    if (original_row >= 0 && original_row < IMAGE_HEIGHT && original_col >= 0 && original_col < IMAGE_WIDTH) {
        // Draw rotated pixel
        alt_up_pixel_buffer_dma_draw(
            my_pixel_buffer,
            (myimage[i][j][2]) +
            (myimage[i][j][1] << 8) +
            (myimage[i][j][0] << 16),
            original_col,
            original_row
        );
    }
}
