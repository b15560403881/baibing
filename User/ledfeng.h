/*
 * STC89C52RC / 8051 serial command demo (Keil C51)
 * Crystal: 11.0592 MHz
 * UART: 115200, 8N1
 * Wiring: P3.1(TXD) -> USB-TTL RXD, P3.0(RXD) -> USB-TTL TXD, GND common
 *
 * Commands (send ASCII characters in serial terminal):
 *   1 : LED toggles every 500ms
 *   2 : LED off
 *   3 : Buzzer on continuously
 *   4 : Buzzer off
 *
 * Default hardware (change to match your board):
 *   LED    = P2^0, active low
 *   BUZZER = P1^5, active low
 * If your board is active high, swap the ON/OFF macros below.
 */
#include <REG52.H>
#include <stdio.h>

typedef unsigned char u8;
typedef unsigned int  u16;

/* ---------- hardware config ---------- */
sbit LED    = P2^0;
sbit BUZZER = P1^5;

#define LED_ON      0
#define LED_OFF     1
#define BUZZER_ON   0
#define BUZZER_OFF  1

/* REG52.H for classic 8052 does not define T2MOD; STC does. */
sfr T2MOD = 0xC9;
/* ------------------------------------- */

static volatile u16 g_ms = 0;
static volatile u8  g_cmd = 0;
static u8  led_blink = 0;
static u16 led_last  = 0;

static u16 Get_ms(void)
{
    u16 t;
    ET0 = 0;
    t = g_ms;
    ET0 = 1;
    return t;
}

/* Timer0: 1ms tick */
void Timer0_Init(void)
{
    TMOD &= 0xF0;
    TMOD |= 0x01;
    TH0 = 0xFC;
    TL0 = 0x66;
    ET0 = 1;
    TR0 = 1;
}

/* UART: Timer2 baud-rate generator, 115200 8N1 */
void UART_Init(void)
{
    SCON = 0x50;        /* mode 1, REN = 1 */
    PCON &= 0x7F;       // SMOD = 0

    T2MOD = 0x00;
    RCAP2H = 0xFF;
    RCAP2L = 0xFD;      // 115200 @ 11.0592MHz, SMOD = 0
    T2CON = 0x34;       // RCLK=1, TCLK=1, TR2=1

    ES = 1;
    EA = 1;
}

static void UART_SendByte(u8 dat)
{
    ES = 0;             // avoid TI flag conflict with putchar
    TI = 0;
    SBUF = dat;
    while (!TI);
    TI = 0;
    ES = 1;
}

char putchar(char ch)
{
    UART_SendByte((u8)ch);
    return ch;
}

void UART_ISR(void) interrupt 4
{
    if (RI)
    {
        RI = 0;
        g_cmd = SBUF;   // process command in main loop
    }
    if (TI)
    {
        TI = 0;
    }
}

void Timer0_ISR(void) interrupt 1
{
    TH0 = 0xFC;
    TL0 = 0x66;
    g_ms++;
}

static void LED_Task(void)
{
    u16 now;

    if (!led_blink) return;

    now = Get_ms();
    if ((u16)(now - led_last) >= 500)
    {
        led_last = now;
        LED = !LED;
    }
}

static void Do_Command(u8 cmd)
{
    switch (cmd)
    {
        case '1':
            led_blink = 1;
            led_last = Get_ms();
            LED = LED_ON;
            printf("\r\n[1] LED blink every 500ms\r\n");
            break;

        case '2':
            led_blink = 0;
            LED = LED_OFF;
            printf("\r\n[2] LED OFF\r\n");
            break;

        case '3':
            BUZZER = BUZZER_ON;
            printf("\r\n[3] BUZZER ON\r\n");
            break;

        case '4':
            BUZZER = BUZZER_OFF;
            printf("\r\n[4] BUZZER OFF\r\n");
            break;

        default:
            printf("\r\nUnknown cmd: %c, use 1/2/3/4\r\n", cmd);
            break;
    }
}

void main(void)
{
    LED = LED_OFF;
    BUZZER = BUZZER_OFF;

    Timer0_Init();
    UART_Init();

    printf("\r\n=== STC89C52 CMD DEMO ===\r\n");
    printf("1:LED 500ms  2:LED off  3:Buzzer on  4:Buzzer off\r\n");

    while (1)
    {
        if (g_cmd)
        {
            u8 cmd = g_cmd;
            g_cmd = 0;
            Do_Command(cmd);
        }

        LED_Task();
    }
}
