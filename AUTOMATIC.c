    #include <xc.h>
#include <stdio.h>

#define _XTAL_FREQ 20000000

/* ================= CONFIGURATION BITS ================= */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON
#pragma config LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF

/* ================= LCD CONTROL PINS ================= */
#define RS RB1
#define EN RB2

/* ================= GLOBAL VARIABLES ================= */
volatile unsigned char emergency_flag = 0;

/* ================= FUNCTION PROTOTYPES ================= */
/* LCD */
void LCD_Command(unsigned char cmd);
void LCD_Char(unsigned char data);
void LCD_Init(void);
void LCD_String(const char *str);
void LCD_SetCursor(unsigned char row, unsigned char column);
void LCD_Clear(void);
void LCD_Pulse(void);

/* ADC */
void ADC_Init(void);
unsigned int ADC_Read(unsigned char channel);

/* PWM */
void PWM_Init(void);
void PWM_Set_Value(unsigned int value);

/* ================= INTERRUPT ================= */
void __interrupt() ISR(void)
{
    if (INTCONbits.INTF)
    {
        emergency_flag = !emergency_flag;
        INTCONbits.INTF = 0;
    }
}

/* ================= MAIN ================= */
void main(void)
{
    unsigned int adc_value;
    unsigned int pwm_value;
    unsigned char brightness_perc;
    char lcd_buf[17];

    /* ================= PORT CONFIG ================= */
    TRISB = 0x01;      // RB0 input (INT), others output
    PORTB = 0x00;

    TRISA = 0x01;      // AN0 input
    TRISC = 0x00;      // PWM output

    /* ================= INTERRUPT SETUP ================= */
    OPTION_REGbits.INTEDG = 0;
    INTCONbits.INTF = 0;
    INTCONbits.INTE = 1;
    INTCONbits.GIE  = 1;

    /* ================= INIT ================= */
    LCD_Init();
    LCD_Clear();
    ADC_Init();
    PWM_Init();

    while(1)
    {
        adc_value = ADC_Read(0);
        pwm_value = 1023 - adc_value;
        brightness_perc = ((pwm_value * 100) / 1023);

        if (emergency_flag)
        {
            PWM_Set_Value(0);
        }
        else
        {
            PWM_Set_Value(pwm_value);
        }

        /* -------- LCD LINE 1 -------- */
        LCD_SetCursor(1,1);
        sprintf(lcd_buf, "BRIGHTNESS:%3u%%", brightness_perc+20);
        LCD_String(lcd_buf);

        /* -------- LCD LINE 2 -------- */
        LCD_SetCursor(2,1);

        if (emergency_flag)
        {
            LCD_String("EMERGENCY MODE ");
        }
        else
        {
            if (brightness_perc > 60)
                LCD_String("MORNING        ");
            else if (brightness_perc >= 30)
                LCD_String("EVENING        ");
            else
                LCD_String("NIGHT          ");
        }

        __delay_ms(250);
    }
}

/* ================= ADC ================= */

void ADC_Init(void)
{
    ADCON1 = 0x80;
    ADCON0 = 0x81;
}

unsigned int ADC_Read(unsigned char channel)
{
    ADCON0 &= 0b11000001;
    ADCON0 |= (channel << 3);

    __delay_us(20);
    GO_nDONE = 1;
    while(GO_nDONE);

    return (((unsigned int)ADRESH << 8) | ADRESL);
}

/* ================= PWM ================= */

void PWM_Init(void)
{
    PR2 = 249;
    T2CON = 0x04;
    CCP1CON = 0x0C;
}

void PWM_Set_Value(unsigned int value)
{
    if (value > 1023) value = 1023;

    CCPR1L = value >> 2;
    CCP1CON &= 0xCF;
    CCP1CON |= (value & 0x03) << 4;
}

/* ================= LCD ================= */

void LCD_Pulse(void)
{
    EN = 1;
    __delay_us(40);
    EN = 0;
    __delay_us(40);
}

void LCD_Command(unsigned char cmd)
{
    RS = 0;
    PORTB = (PORTB & 0x0F) | (cmd & 0xF0);
    LCD_Pulse();
    PORTB = (PORTB & 0x0F) | ((cmd << 4) & 0xF0);
    LCD_Pulse();
    __delay_ms(2);
}

void LCD_Char(unsigned char data)
{
    RS = 1;
    PORTB = (PORTB & 0x0F) | (data & 0xF0);
    LCD_Pulse();
    PORTB = (PORTB & 0x0F) | ((data << 4) & 0xF0);
    LCD_Pulse();
    __delay_us(40);
}

void LCD_Init(void)
{
    __delay_ms(20);
    LCD_Command(0x02);
    LCD_Command(0x28);
    LCD_Command(0x0C);
    LCD_Command(0x06);
    LCD_Command(0x01);
    __delay_ms(2);
}

void LCD_String(const char *str)
{
    while(*str)
        LCD_Char(*str++);
}

void LCD_SetCursor(unsigned char row, unsigned char column)
{
    unsigned char address;
    if(row == 1)
        address = 0x80 + (column - 1);
    else
        address = 0xC0 + (column - 1);
    LCD_Command(address);
}

void LCD_Clear(void)
{
    LCD_Command(0x01);
    __delay_ms(2);
}