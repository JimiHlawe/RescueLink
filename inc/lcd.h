#ifndef LCD_H
#define LCD_H

// Initialize the LCD
int lcd_init(void);

// Display text on both LCD lines
void lcd_show(const char *line1, const char *line2);

// Release LCD resources
void lcd_close(void);

#endif
