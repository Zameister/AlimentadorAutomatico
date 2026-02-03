#include <msp430.h>
#include <stdint.h>

#define LCD_ADDR 0x27
#define RTC_ADDR 0x68

// CALIBRAÇÃO
#define SERVO_FECHADO 2400  // Posição que TAMPA o buraco (Máximo)
#define SERVO_ABERTO  2000 // Posição que ABRE um pouquinho

// Protótipos 
void initSystem(void);
void initI2C(void);
void initLCD(void);
void initServo(void);
void initButton(void);
void alimentarPet(void); 
void moverServo(int angulo);
void lcdCommand(uint8_t cmd);
void lcdWrite(uint8_t data, uint8_t mode);
void lcdPrint(const char* str);
void lcdClear(void);
void lcdSetCursor(uint8_t row, uint8_t col);
void lcdPrintNumber(uint8_t num);
void i2cWrite(uint8_t data);
void i2cStart(uint8_t addr, uint8_t rw);
void i2cStop(void);
void i2cWriteByte(uint8_t data);
uint8_t i2cReadByte(uint8_t ack);
void RTC_setTime(uint8_t hour, uint8_t min, uint8_t sec);
void RTC_getTime(uint8_t *hour, uint8_t *min, uint8_t *sec);
uint8_t bcd2dec(uint8_t bcd);
uint8_t dec2bcd(uint8_t dec);

void main(void) {
    uint8_t hour, min, sec;
    
    WDTCTL = WDTPW | WDTHOLD; 
    
    initSystem(); 
    
    // AJUSTE DE HORA
    // RTC_setTime(10, 29, 50); 
    
    lcdClear();
    lcdSetCursor(0, 0);
    lcdPrint("Alimentador Auto");
    __delay_cycles(2000000); 
    
    // Garante que comece FECHADO (2400)
    moverServo(SERVO_FECHADO); 

    while(1) {
        RTC_getTime(&hour, &min, &sec);
        
        // --- HORÁRIOS: 10:30 e 20:00 ---
        if ( ((hour == 10) && (min == 42) && (sec == 0)) || 
             ((hour == 20) && (min == 00) && (sec == 0)) ) {
            alimentarPet();
            __delay_cycles(1000000); 
        }

        // --- BOTÃO MANUAL (P2.1) ---
        if ((P2IN & BIT1) == 0) {
            lcdClear();
            lcdPrint("MODO MANUAL");
            __delay_cycles(500000); 
            alimentarPet();
        }

        // --- ATUALIZA DISPLAY ---
        lcdSetCursor(0, 0);
        lcdPrint("Proxima: 10/20h ");
        
        lcdSetCursor(1, 0);
        lcdPrint("Hora: ");
        lcdPrintNumber(hour);
        lcdPrint(":");
        lcdPrintNumber(min);
        lcdPrint(":");
        lcdPrintNumber(sec);
        lcdPrint("  ");
        
        __delay_cycles(200000); 
    }
}


// FUNÇÃO DE ALIMENTAÇÃO

void alimentarPet(void) {
    lcdClear();
    lcdSetCursor(0, 0);
    lcdPrint("** HORA DO **");
    lcdSetCursor(1, 0);
    lcdPrint("** LANCHE! **");
    
    // Abre a fresta (Vai de 2400 para 2350)
    moverServo(SERVO_ABERTO);
    
    // Tempo caindo ração (2 segundos)
    __delay_cycles(2000000);
    
    // Fecha o buraco (Volta para 2400)
    moverServo(SERVO_FECHADO);
    
    lcdClear();
    lcdSetCursor(0, 0);
    lcdPrint("BOM APETITE!");
    __delay_cycles(1500000); 
    lcdClear();
}

// SETUP 

void initSystem(void) {
    initI2C();
    initLCD();
    initServo();
    initButton();
}

void initButton(void) {
    P2DIR &= ~BIT1; 
    P2REN |= BIT1;  
    P2OUT |= BIT1;  
}

void initServo(void) {
    // P2.0 (Timer 1)
    P2DIR |= BIT0; 
    P2SEL |= BIT0; 
    TA1CCR0 = 20000 - 1;   
    TA1CCTL1 = OUTMOD_7;   
    TA1CCR1 = SERVO_FECHADO; // Começa em 2400       
    TA1CTL = TASSEL_2 + MC_1; 
}

void moverServo(int angulo) {
    TA1CCR1 = angulo;
}


// DRIVERS 

void lcdPrintNumber(uint8_t num) {
    if (num < 10) lcdWrite('0', 0x01);
    uint8_t dezena = num / 10;
    uint8_t unidade = num % 10;
    if(num >= 10) lcdWrite('0' + dezena, 0x01);
    lcdWrite('0' + unidade, 0x01);
}

void lcdClear(void) {
    lcdCommand(0x01);
    __delay_cycles(20000); 
}

void lcdSetCursor(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 0) ? 0x80 : 0xC0;
    lcdCommand(addr + col);
}

void lcdPrint(const char* str) {
    while(*str) { lcdWrite(*str++, 0x01); }
}

void lcdWrite(uint8_t data, uint8_t mode) {
    uint8_t high = data & 0xF0;
    uint8_t low = (data << 4) & 0xF0;
    uint8_t highBits = high | mode | 0x08 | 0x04;
    i2cWrite(highBits);
    highBits &= ~0x04;
    i2cWrite(highBits);
    uint8_t lowBits = low | mode | 0x08 | 0x04;
    i2cWrite(lowBits);
    lowBits &= ~0x04;
    i2cWrite(lowBits);
}
void lcdCommand(uint8_t cmd) { lcdWrite(cmd, 0); }

void initI2C(void) {
    P3SEL |= BIT0 | BIT1; 
    UCB0CTL1 |= UCSWRST;
    UCB0CTL0 = UCMST | UCMODE_3 | UCSYNC;
    UCB0CTL1 = UCSSEL_2 | UCSWRST;
    UCB0BR0 = 10;
    UCB0BR1 = 0;
    UCB0I2CSA = LCD_ADDR;
    UCB0CTL1 &= ~UCSWRST;
}

void i2cWrite(uint8_t data) {
    UCB0I2CSA = LCD_ADDR; 
    while(UCB0CTL1 & UCTXSTP);
    UCB0CTL1 |= UCTR | UCTXSTT;
    while(!(UCB0IFG & UCTXIFG));
    UCB0TXBUF = data;
    while(!(UCB0IFG & UCTXIFG));
    UCB0CTL1 |= UCTXSTP;
    __delay_cycles(1000);
}

void i2cStart(uint8_t addr, uint8_t rw) {
    UCB0I2CSA = addr;
    if(rw == 0) { UCB0CTL1 |= UCTR; } else { UCB0CTL1 &= ~UCTR; }
    while(UCB0CTL1 & UCTXSTP);
    UCB0CTL1 |= UCTXSTT;
    if(rw == 0) { while(!(UCB0IFG & UCTXIFG)); } else { while(UCB0CTL1 & UCTXSTT); }
}

void i2cStop(void) {
    UCB0CTL1 |= UCTXSTP;
    while(UCB0CTL1 & UCTXSTP);
}

void i2cWriteByte(uint8_t data) {
    UCB0TXBUF = data;
    while(!(UCB0IFG & UCTXIFG));
}

uint8_t i2cReadByte(uint8_t ack) {
    if(!ack) { UCB0CTL1 |= UCTXSTP; }
    while(!(UCB0IFG & UCRXIFG));
    return UCB0RXBUF;
}

uint8_t bcd2dec(uint8_t bcd) { return ((bcd >> 4) * 10) + (bcd & 0x0F); }
uint8_t dec2bcd(uint8_t dec) { return ((dec / 10) << 4) | (dec % 10); }

void RTC_setTime(uint8_t hour, uint8_t min, uint8_t sec) {
    i2cStart(RTC_ADDR, 0);
    i2cWriteByte(0x00);
    i2cWriteByte(dec2bcd(sec));
    i2cWriteByte(dec2bcd(min));
    i2cWriteByte(dec2bcd(hour));
    i2cStop();
}

void RTC_getTime(uint8_t *hour, uint8_t *min, uint8_t *sec) {
    i2cStart(RTC_ADDR, 0);
    i2cWriteByte(0x00);
    i2cStop();
    i2cStart(RTC_ADDR, 1);
    *sec = bcd2dec(i2cReadByte(1));
    *min = bcd2dec(i2cReadByte(1));
    *hour = bcd2dec(i2cReadByte(0) & 0x3F);
}

void initLCD(void) {
    __delay_cycles(50000);
    lcdCommand(0x03); __delay_cycles(5000);
    lcdCommand(0x03); __delay_cycles(200);
    lcdCommand(0x03); lcdCommand(0x02);
    lcdCommand(0x28); lcdCommand(0x08);
    lcdCommand(0x01); __delay_cycles(2000);
    lcdCommand(0x06); lcdCommand(0x0C);
}