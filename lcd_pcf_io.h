#ifndef LCD_PCF_IO_H
#define LCD_PCF_IO_H

#define WRITE 0
#define READ  1

#define REG0  0
#define REG1  1

#define LINE0 0
#define LINE1 1

/**
* @brief Initializes the LCD with boot sequence to set it to 
* 4-bit mode (as PCF8574T only supports 4-bit mode)              
*                                                                   
* @param i2cfd      : Pass the i2c fd                                     
*/
void lcd_pcf_init(int i2c_fd);



/** 
* @brief: Send (write) 8 bits (1 byte) of data to the 
*               module. *
*               Internally, it sends 4 bit data twice as PCF8574T   
*               is 4 bit.                                           
*                                                                   
* @param i2cfd     : Pass the i2c fd 
* @param data_bits : Pass the 8 bit data. 
*                    If register 1, send char,
*                    if register 0, send the instruction as binary
*                    (with leading 0b) or hex
* @param rs        : REG0 to configure
*                    REG1 to send ASCII char (either to DDRAM or
*                    CGRAM configured with REG0)
*/
int  lcd_pcf_send(int i2c_fd, unsigned char data_bits, unsigned char rs);



/**
 * @brief Sets the cursor position. The next sent data is written from 
 *        this position.
 * 
 * @param i2cfd     : Pass the i2c fd 
 * @param pos       : Cursor position - can be between 0x0 and 0x27
 * @param line      : Macro LINE0 for line 1
 *                    Macro LINE1 for line 2
 */
int  set_dd_cursor(int i2c_fd, unsigned char pos, unsigned char line);

#endif