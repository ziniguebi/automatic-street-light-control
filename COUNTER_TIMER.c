#include <xc.h>

#define _XTAL_FREQ 20000000

/* ================= CONFIGURATION BITS ================= */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON
#pragma config LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF

/* ================= COMMON ANODE 7-SEGMENT TABLE ================= */
unsigned char seg_ca[] = {
    0xC0, // 0
    0xF9, // 1
    0xA4, // 2
    0xB0, // 3
    0x99, // 4
    0x92, // 5
    0x82, // 6
    0xF8, // 7
    0x80, // 8
    0x90  // 9
};

/* ================= PWM FUNCTIONS ================= */
void PWM_Init(void)
{
    TRISCbits.TRISC2 = 0;   // CCP1 output (RC2)
    PR2 = 249;              // ~1 kHz PWM
    CCP1CON = 0x0C;         // PWM mode
    T2CON = 0x04;           // Timer2 ON, prescaler 1
}

void PWM_SetDuty(unsigned int duty)   // 0?1023
{
    if (duty > 1023) duty = 1023;
    CCPR1L = duty >> 2;
    CCP1CON &= 0xCF;
    CCP1CON |= (duty & 0x03) << 4;
}

/* ================= BELL CURVE (PARABOLIC MATH) ================= */
unsigned int compute_brightness(unsigned char hour)
{
    int x;
    long brightness;

    x = hour - 12;                  // center at noon
    brightness = 1023L * (144 - x*x) / 144; // formul mta3 brightness mta3 LED

    if (brightness < 50)            // minimum night light
        brightness = 50;

    return (unsigned int)brightness;
}

/* ================= MAIN ================= */
void main(void)
{
    unsigned char hour = 0;
    unsigned char tens, ones;
    unsigned char t1_count;

    /* PORT CONFIGURATION */
    TRISD = 0x00;   // RD0 to RD6 -> segments
    TRISC = 0x00;   // RC6, RC7 -> digit enable, RC2 -> PWM(RC6 TENS/RC7 ONES)

    PORTD = 0xFF;   // segments OFF (common anode)
    PORTC = 0x00;

    PWM_Init();

    while (1)
    {
        tens = hour / 10;
        ones = hour % 10;

        /* Set lamp brightness for this hour */
        PWM_SetDuty(compute_brightness(hour)); 

        /* -------- Timer1 runs for ~5 seconds -------- */
        t1_count = 0;// conteur mta3 5 secounds 
        T1CON = 0x31;       // diviseur 1/8 timer 1 on
        TMR1H = 0; 
        TMR1L = 0;
        PIR1bits.TMR1IF = 0; // 9olna flag  mta3 interrupt taya7 meloul

        while (t1_count < 47)   // tl tousel 47 = 5 seconds
        {
            /* ---- CONTINUOUS MULTIPLEXING ---- */

            /* LEFT digit = TENS */
            RC6 = 1; RC7 = 0; 
            PORTD = seg_ca[tens];
            __delay_ms(5);

            /* RIGHT digit = ONES */
            RC6 = 0; RC7 = 1;
            PORTD = seg_ca[ones];
            __delay_ms(5);

            if (PIR1bits.TMR1IF)
            {
                PIR1bits.TMR1IF = 0; // chniya PIRlbits
                t1_count++;
            }
        }

        T1CONbits.TMR1ON = 0;

        /* Next hour */
        hour++;
        if (hour > 23)
            hour = 0;
    }
}