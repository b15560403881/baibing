/*
 * STC89C52RC / 51 ?????????(Keil uVision / C51)
 * ??:???????(COM3, 115200, None, 8, 1)????
 * ??:11.0592 MHz(??,?? 115200 ?????)
 * ??:P3.1(TXD) -> USB-TTL ? RXD,P3.0(RXD) -> USB-TTL ? TXD,GND ??
 *
 * ??? Keil ??? STC89C52RC.H,??? #include <REG52.H>,
 * ??????????:sfr T2MOD = 0xC9;
 */
#include <STC89C52RC.H>
#include <stdio.h>

typedef unsigned char  u8;
typedef unsigned int   u16;

static volatile u16 g_ms = 0;

/* T0:1ms ??,???? 1000ms ?? */
void Timer0_Init(void)
{
    TMOD &= 0xF0;          /* ?? T0 ??? */
    TMOD |= 0x01;          /* T0 ??1:16??? */
    TH0 = 0xFC;            /* 11.0592MHz ? 1ms ?? */
    TL0 = 0x66;
    ET0 = 1;               /* ?? T0 ?? */
    TR0 = 1;               /* ?? T0 */
}

/* ?????:Timer2 ???????,115200 8N1 */
void UART_Init(void)
{
    SCON = 0x50;           /* ????1,????(REN=1) */
    PCON &= 0x7F;          /* SMOD=0,?????? */

    T2MOD = 0x00;
    RCAP2H = 0xFF;         /* 115200 @ 11.0592MHz */
    RCAP2L = 0xE8;
    T2CON = 0x34;          /* RCLK=1, TCLK=1, TR2=1:T2 ????????? */

    ES = 1;                /* ?????? */
    EA = 1;                /* ???? */
}

static void Delay_ms(u16 ms)
{
    u16 start = g_ms;
    while ((u16)(g_ms - start) < ms);
}

/* printf ?????? */
char putchar(char ch)
{
    while (!TI);           /* ?????? */
    TI = 0;
    SBUF = ch;
    return ch;
}

/* ????:????????? */
void UART_ISR(void) interrupt 4
{
    if (RI)
    {
        u8 dat = SBUF;
        RI = 0;
        while (!TI);
        TI = 0;
        SBUF = dat;        /* ???????? */
    }
}

/* ???0??:1ms ??? */
void Timer0_ISR(void) interrupt 1
{
    TH0 = 0xFC;
    TL0 = 0x66;
    g_ms++;
}

void main(void)
{
    u16 cnt = 0;

    Timer0_Init();
    UART_Init();

    printf("\r\n=== STC89C52 Serial Demo (Keil C51) ===\r\n");
    printf("Baud:115200  Data:8  Stop:1  Parity:None\r\n");

    while (1)
    {
        /* ? 1000ms ????,????“?????? 1000 ??” */
        printf("Hello from Keil5 C51! Count = %u\r\n", ++cnt);
        Delay_ms(1000);
    }
}
