#include <unistd.h>
#include "lcd_pcf_io.h"

#define SET_DDRAM_ADDR_INSTRUCTION 0b10000000

#define LINE0_START 0x00
#define LINE1_START 0x40

int lcd_pcf_send_4bit(int i2c_fd, unsigned char high_order_db, unsigned char rs);

/*------------------------------------------------------------------------ * 
 * PCF8574T backpack module uses 4-bit mode, LCD pins D0-D3 are not used.  *
 * backpack module wiring:                                                 *
 *                                                                         *
 *  PCF8574T     LCD                                                       *
 *  ========     ======                                                    *
 *     P0        RS                                                        *
 *     P1        RW                                                        *
 *     P2        Enable                                                    *
 *     P3        Led Backlight                                             *
 *     P4        D4                                                        *
 *     P5        D5                                                        *
 *     P6        D6                                                        *
 *     P7        D7                                                        *
 *                                                                         *
 * I2C-byte: D7 D6 D5 D4 BL EN RW RS                                       *
 * ----------------------------------------------------------------------- */


void lcd_pcf_init(int i2c_fd) {

    // 8-bit initialization sequence
    lcd_pcf_send_4bit(i2c_fd, 0b0011, REG0);
    usleep(4100);
    lcd_pcf_send_4bit(i2c_fd, 0b0011, REG0);
    usleep(100);
    lcd_pcf_send_4bit(i2c_fd, 0b0011, REG0);
    usleep(4100);

    // function set - 4-bit mode
    lcd_pcf_send_4bit(i2c_fd, 0b0010, REG0);

    // function set - 4-bit mode (keep), 2-line mode, 5 x 8 pixels
    lcd_pcf_send(i2c_fd, 0b00101000, REG0);

    // Clear display
    lcd_pcf_send(i2c_fd, 0b00000001, REG0);

    // Return home
    lcd_pcf_send(i2c_fd, 0b00000010, REG0);

    // Display ON/OFF control - Display ON, Cursor OFF, Cursor blink OFF
    lcd_pcf_send(i2c_fd, 0b00001100, REG0);

}

int set_dd_cursor(int i2c_fd, unsigned char pos, unsigned char line) {
    
    int data;

    if(pos > 0x27 || line > 1) {
        return -1;
    }

    data = SET_DDRAM_ADDR_INSTRUCTION + line * LINE1_START + pos;

    if(lcd_pcf_send(i2c_fd, data, REG0)) {
        return -1;
    }
    return 0;
}

int lcd_pcf_send(int i2c_fd, unsigned char data_8bit, unsigned char rs) {
    
    unsigned char data_4bit;

    data_4bit = ( data_8bit & (unsigned char)0b11110000 ) >> 4;

    if(lcd_pcf_send_4bit(i2c_fd, data_4bit, rs)) {
        return -1;
    }

    data_4bit = ( data_8bit & (unsigned char)0b00001111 );
    if(lcd_pcf_send_4bit(i2c_fd, data_4bit, rs)){
        return -1;
    }
    return 0;
}

// Internal
int lcd_pcf_send_4bit(int i2c_fd, unsigned char high_order_db, unsigned char rs) {
    
    unsigned char byte = 0;

    if(high_order_db > 0b00001111 || rs > 1)
        return -1;
    
    byte += high_order_db << 4;  // DB7 DB6 BB5 DB4
    byte += rs;                  // register select
    byte += (1 << 3);            // backlight
    byte += (1 << 2);            // enable
    
    write(i2c_fd, &byte, 1);
    usleep(1000);
    
    byte -= (1 << 2);            // disable

    write(i2c_fd, &byte, 1);
    usleep(1000);

    return 0;
}