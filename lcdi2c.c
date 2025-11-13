#include <stdio.h>
#include <stdlib.h>
#include <linux/i2c-dev.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/ioctl.h>

// I2C device and LCD address
#define I2C_DEVICE "/dev/i2c-1"
#define LCD_ADDR 0x27 // Replace with your detected LCD address

// LCD commands
#define LCD_CLEAR_DISPLAY 0x01
#define LCD_RETURN_HOME 0x02
#define LCD_ENTRY_MODE_SET 0x04
#define LCD_DISPLAY_CONTROL 0x08
#define LCD_FUNCTION_SET 0x20
#define LCD_SET_DDRAM_ADDR 0x80

// Flags for display entry mode
#define LCD_ENTRY_LEFT 0x02
#define LCD_ENTRY_SHIFT_DECREMENT 0x00

// Flags for display on/off control
#define LCD_DISPLAY_ON 0x04
#define LCD_CURSOR_OFF 0x00
#define LCD_BLINK_OFF 0x00

// Flags for function set
#define LCD_2LINE 0x08
#define LCD_5x8DOTS 0x00

// Enable bit
#define LCD_ENABLE_BIT 0x04
#define LCD_BACKLIGHT 0x08

int lcd_fd;

// Function to write a nibble to the LCD
void lcd_write_byte(int data) {
    char upper_nibble = (data & 0xF0) | LCD_BACKLIGHT | LCD_ENABLE_BIT;
    char lower_nibble = ((data << 4) & 0xF0) | LCD_BACKLIGHT | LCD_ENABLE_BIT;

    // Write upper nibble
    write(lcd_fd, &upper_nibble, 1);
    usleep(500);
    upper_nibble &= ~LCD_ENABLE_BIT;
    write(lcd_fd, &upper_nibble, 1);

    // Write lower nibble
    write(lcd_fd, &lower_nibble, 1);
    usleep(500);
    lower_nibble &= ~LCD_ENABLE_BIT;
    write(lcd_fd, &lower_nibble, 1);
}

// Function to send a command to the LCD
void lcd_send_command(int command) {
    lcd_write_byte(command & ~LCD_ENABLE_BIT);
}

// Function to send data (characters) to the LCD
void lcd_send_data(int data) {
    lcd_write_byte(data | 0x01);
}

// Initialize the LCD
void lcd_init() {
    // Wait for LCD to power up
    usleep(50000);

    // Set 4-bit mode
    lcd_send_command(0x03);
    usleep(5000);
    lcd_send_command(0x03);
    usleep(150);
    lcd_send_command(0x03);
    lcd_send_command(0x02);

    // Configure LCD
    lcd_send_command(LCD_FUNCTION_SET | LCD_2LINE | LCD_5x8DOTS);
    lcd_send_command(LCD_DISPLAY_CONTROL | LCD_DISPLAY_ON | LCD_CURSOR_OFF | LCD_BLINK_OFF);
    lcd_send_command(LCD_CLEAR_DISPLAY);
    lcd_send_command(LCD_ENTRY_MODE_SET | LCD_ENTRY_LEFT | LCD_ENTRY_SHIFT_DECREMENT);
}

// Function to display a string on the LCD
void lcd_display_string(const char *str) {
    while (*str) {
        lcd_send_data(*str++);
    }
}

// Main function
int main() {
    // Open I2C device
    if ((lcd_fd = open(I2C_DEVICE, O_RDWR)) < 0) {
        perror("Failed to open I2C device");
        return 1;
    }

    // Set I2C slave address
    if (ioctl(lcd_fd, I2C_SLAVE, LCD_ADDR) < 0) {
        perror("Failed to set I2C address");
        close(lcd_fd);
        return 1;
    }

    // Initialize LCD
    lcd_init();

    // Display a message
    lcd_send_command(LCD_CLEAR_DISPLAY);
    lcd_display_string("Hello, BeagleBone!");

    // Set cursor to second line
    lcd_send_command(LCD_SET_DDRAM_ADDR | 0x40);
    lcd_display_string("LCD1602 Display!");

    // Keep the message displayed
    sleep(10);

    // Cleanup
    lcd_send_command(LCD_CLEAR_DISPLAY);
    close(lcd_fd);

    return 0;
}

