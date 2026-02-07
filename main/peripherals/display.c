#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "peripherals/display.h"
#include "peripherals/ili9341.h"
#include "peripherals/spi.h"
#include "peripherals/gpio.h"

#define DISPLAY_SPEED_HZ 10000000

#define PIN_CS 8
#define PIN_DC 44
#define PIN_RST 43
#define PIN_BL 6

#define COLUMNS 320
#define ROWS 240


struct display_cmd {
    uint8_t cmd;
    union {
        uint8_t data[16];
        uint8_t* data_ptr;
    };
    size_t data_len;
};

static struct {
    bool initialized;
    uint8_t spi_device_index;
    uint8_t* buffer;
    int buffer_size;
} ctx = {
    .initialized = false,
};

static bool display_write_command(struct display_cmd* command) {
    // if(!ctx.initialized) {
    //     return false;
    // }
    gpio_out_set(PIN_DC, 0);
    size_t buffer_len_bit = 8 * command->data_len;
    if(!spi_write(ctx.spi_device_index, &command->cmd, 8)) {
        return false;
    }
    if(command->data_len > 0) {
        gpio_out_set(PIN_DC, 1);
        if(command->cmd == MEMORY_WRITE) {
            if(!spi_write(ctx.spi_device_index, command->data_ptr, buffer_len_bit)) {
                return false;
            }
        }
        else {
            if(!spi_write(ctx.spi_device_index, command->data, buffer_len_bit)) {
                return false;
            }
        }
    }
    return true;
}

static void display_write_memory_data(uint8_t* data_buffer, int buffer_len) {
    // if(!ctx.initialized) {
    //     return false;
    // }
    uint8_t paralell_lines = 4;
    uint16_t page_addr[] = {0, ROWS};
    uint16_t row = 0;
    uint16_t columns = COLUMNS;
    uint16_t rows = ROWS;
    struct display_cmd column_cmd = {COLUMN_ADDRESS_SET, .data={0,0, (columns)>>8, (columns)&0xFF}, 4};
    struct display_cmd page_cmd = {PAGE_ADDRESS_SET, .data={0, 0, 0, 0}, 4};
    struct display_cmd write_memory_cmd = {MEMORY_WRITE, .data_ptr = data_buffer, 320*2*paralell_lines};
    size_t buffer_offset = 0;
    while(row < rows) {
        buffer_offset = row * (COLUMNS*2);
        if(buffer_offset >= buffer_len) {
            return;
        }
        page_cmd.data[0] = (uint8_t)(row>>8);
        page_cmd.data[1] = (uint8_t)(row&0xFF);
        page_cmd.data[2] = (uint8_t)((row+paralell_lines-1)>>8);
        page_cmd.data[3] = (uint8_t)((row+paralell_lines-1)&0xFF);
        write_memory_cmd.data_ptr = &data_buffer[buffer_offset];
        write_memory_cmd.data_len = columns*2*paralell_lines;

        display_write_command(&column_cmd);
        display_write_command(&page_cmd);
        display_write_command(&write_memory_cmd);
        row+=paralell_lines;
    }
}

DRAM_ATTR static const struct display_cmd init_commands_2[] = {
    /* Power control B, power control = 0, DC_ENA = 1 */
    {0xCF, .data={0x00, 0x83, 0X30}, 3},
    /* Power on sequence control,
     * cp1 keeps 1 frame, 1st frame enable
     * vcl = 0, ddvdh=3, vgh=1, vgl=2
     * DDVDH_ENH=1
     */
    {0xED, .data={0x64, 0x03, 0X12, 0X81}, 4},
    /* Driver timing control A,
     * non-overlap=default +1
     * EQ=default - 1, CR=default
     * pre-charge=default - 1
     */
    {0xE8, .data={0x85, 0x01, 0x79}, 3},
    /* Power control A, Vcore=1.6V, DDVDH=5.6V */
    {0xCB, .data={0x39, 0x2C, 0x00, 0x34, 0x02}, 5},
    /* Pump ratio control, DDVDH=2xVCl */
    {0xF7, .data={0x20}, 1},
    /* Driver timing control, all=0 unit */
    {0xEA, .data={0x00, 0x00}, 2},
    /* Power control 1, GVDD=4.75V */
    {POWER_CONTROL_1, .data={0x26}, 1},
    /* Power control 2, DDVDH=VCl*2, VGH=VCl*7, VGL=-VCl*3 */
    {POWER_CONTROL_2, .data={0x11}, 1},
    /* VCOM control 1, VCOMH=4.025V, VCOML=-0.950V */
    {VCOM_CONTROL_1, .data={0x35, 0x3E}, 2},
    /* VCOM control 2, VCOMH=VMH-2, VCOML=VML-2 */
    {VCOM_CONTROL_2, .data={0xBE}, 1},
    /* Memory access control, MX=MY=0, MV=1, ML=0, BGR=1, MH=0 */
    {MEMORY_ACCESS_CONTROL, .data={0x20}, 1},
    /* Pixel format, 16bits/pixel for RGB/MCU interface */
    {PIXEL_FORMAT_SET, .data={0x55}, 1},
    /* Frame rate control, f=fosc, 70Hz fps */
    {FRAME_CONTROL_IN_NORMAL_MODE, .data={0x00, 0x1B}, 2},
    /* Enable 3G, disabled */
    {0xF2, .data={0x08}, 1},
    /* Gamma set, curve 1 */
    {GAMMA_SET, .data={0x01}, 1},
    /* Positive gamma correction */
    {POSITIVE_GAMMA_CORRECTION, .data={0x1F, 0x1A, 0x18, 0x0A, 0x0F, 0x06, 0x45, 0X87, 0x32, 0x0A, 0x07, 0x02, 0x07, 0x05, 0x00}, 15},
    /* Negative gamma correction */
    {NEGATIVE_GAMMA_CORRECTION, .data={0x00, 0x25, 0x27, 0x05, 0x10, 0x09, 0x3A, 0x78, 0x4D, 0x05, 0x18, 0x0D, 0x38, 0x3A, 0x1F}, 15},
    /* Column address set, SC=0, EC=0xEF */
    {COLUMN_ADDRESS_SET, .data={0x00, 0x00, 0x00, 0xEF}, 4},
    /* Page address set, SP=0, EP=0x013F */
    {PAGE_ADDRESS_SET, .data={0x00, 0x00, 0x01, 0x3f}, 4},
    /* Memory write */
    {MEMORY_WRITE, .data={0}, 0},
    /* Entry mode set, Low vol detect disabled, normal display */
    {ENTRY_MODE_SET, .data={0x07}, 1},
    /* Display function control */
    {DISPLAY_FUNCTION_CONTROL, .data={0x0A, 0x82, 0x27, 0x00}, 4},
    /* Sleep out */
    {SLEEP_OUT, .data={0}, 0x80},
    /* Display on */
    {DISPLAY_ON, .data={0}, 0x80},
    {EOC, .data={0}, 0xff},
};


static const struct display_cmd init_commands_1[]= {
    {PIXEL_FORMAT_SET, .data={0x0, 0x55}, 2},
    {MEMORY_ACCESS_CONTROL, .data={0x28}, 1},
    {NORMAL_DISPLAY_MODE_ON, .data={}, 0},
    {SLEEP_OUT, .data={}, 0},
    {DISPLAY_ON, .data={}, 0},
    {EOC, {}, 0},
};

bool display_init() {
    
    if(ctx.initialized) {
        return true;
    }
    if(!spi_init()) {
        return false;
    }
    if(!spi_add_device(DISPLAY_SPEED_HZ, PIN_CS, &ctx.spi_device_index, NULL, NULL)) {
        return false;
    }
    ctx.buffer = malloc(2 * COLUMNS * ROWS * sizeof(uint8_t*));
    if(ctx.buffer == NULL) {
        printf("no mem\n");
        return false;
    }
    struct display_cmd* init_commands = init_commands_1;
    if(1) {
        init_commands = init_commands_2;
    }
    uint8_t command_index = 0;
    gpio_init(PIN_DC, OUT, NULL);
    gpio_init(PIN_RST, OUT, NULL);
    gpio_init(PIN_BL, OUT, NULL);
    display_reset();
    gpio_out_set(PIN_BL, 1);
    printf("init\n");
    while(init_commands[command_index].cmd != EOC) {
        if(!display_write_command(&init_commands[command_index])) {
            printf("command %02X write fail\n", init_commands[command_index].cmd);
            return false;
        }
        command_index++;
    }
    ctx.initialized = true;
    vTaskDelay(100/portTICK_PERIOD_MS);
    return true;
}

void display_test() {
    static uint8_t ctrl = 0;
    uint16_t colors[] = {0x1F00, 0xE007, 0x00F8};
    uint16_t* pix_buffer;
    size_t buffer_index = 0;
    ctx.buffer_size = ROWS * COLUMNS * 2;
    for(uint16_t row = 0; row < ROWS; row++) {
        for(uint16_t col = 0; col < 2 * COLUMNS; col+=2) {
            buffer_index = row * (2*COLUMNS) + col;
            pix_buffer = (uint16_t*)&ctx.buffer[buffer_index];
            if(row < ROWS>>1) {
                *pix_buffer = 0xFFFF;
            }
            else {
                if(col < (2*COLUMNS/3)) {
                    *pix_buffer = colors[ctrl%3];
                    }
                else if(col < (4*COLUMNS/3)) {
                    *pix_buffer = colors[(ctrl+1)%3];
                }
                else {
                    *pix_buffer = colors[(ctrl+2)%3];

                }
            }
        }
    }
    display_write_memory_data(ctx.buffer, ctx.buffer_size);
    ctrl++;
}

void display_reset() {
    gpio_out_set(PIN_RST, 0);
    vTaskDelay(15/portTICK_PERIOD_MS);
    gpio_out_set(PIN_RST, 1); 
}

void display_background_light(bool enable) {
    gpio_out_set(PIN_BL, (enable ? 1 : 0));
}


bool display_update_frame(uint8_t* frame_buffer, int buffer_len) {
    display_write_memory_data(frame_buffer, buffer_len);
    return true;
}