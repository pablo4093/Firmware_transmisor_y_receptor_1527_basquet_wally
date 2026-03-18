
#include <16F630.h>
// Configuraci髇 del microcontrolador
#FUSES PUT        // usar power-up timer
#FUSES WDT      //  usar watchdog timer
#FUSES NOMCLR     // No usar pin MCLR como reset
#FUSES INTRC_IO   // Usar oscilador interno
#FUSES NOPROTECT  // No proteger la memoria de programa
#FUSES NOBROWNOUT // No detectar voltaje bajo de alimentaci髇
#use delay(internal=4MHz)

#byte T1CON=0x10
#bit TMR1ON=0x10.0
// Salida al transmisor RF 
#define RF_OUT PIN_A4

#define LED PIN_A5

#Define A (input(PIN_A0));
#Define B (input(PIN_A1)*2);
#Define C (input(PIN_A2)*4);
#Define D (input(PIN_A3)*8);

// Constantes para la transmisi贸n
// Nota: El tiempo del pulso no corresponde exactamente a microsegundos debido a limitaciones en la funci贸n delay.
// Se ajust贸 con osciloscopio para asegurar consistencia entre diferentes microcontroladores.
#define PULSETIME 440            // L铆mite inferior: 300 us, superior: 370 us
#define DOUBLEPULSETIME 933      // Doble del pulso base deberia ser 880, pero el centro centro del cero de nuestro receptor es 1400, queda mejor con 933
#define PREAMBLE_PULSETIME 10050 // Duraci贸n del pre谩mbulo en microsegundos, es para pegarle en el centro de mi comparacion.

int8 matriz_accionada=0;
int32 code = 0x00CAAB70;
// Funci贸n para transmitir un bit por RF
void transmit(int8 bit_to_send)
{
  output_high(RF_OUT);
  delay_us(PULSETIME);

  if (bit_to_send == 1)
    output_high(RF_OUT);
  else
    output_low(RF_OUT);

  delay_us(DOUBLEPULSETIME);
  output_low(RF_OUT);
  delay_us(PULSETIME);
}


void enviar_codigo()
{
  
    // Pre谩mbulo
    output_high(LED);
    output_high(RF_OUT);
    delay_us(PULSETIME);
    output_low(RF_OUT);
    delay_us(PREAMBLE_PULSETIME);
    output_low(LED);

    // Enviar bits (versi贸n optimizada)
    for (int8 bit_pos = 0; bit_pos < 24; bit_pos++)
    {
    
      if (bit_test(code,23-bit_pos))
        transmit(1);
      else
        transmit(0);
    }
  
}

// Funci贸n principal del programa
void main(void)
{
   //Configurar los pines de salida
   restart_wdt();
   setup_wdt(WDT_2304MS);
   set_tris_c(0b00010000);
   set_tris_a(0b00000000);
   T1CON=0b00000100;
   TMR1ON=0;
  // Inicializaci贸n del hardware
  output_low(RF_OUT);
  matriz_accionada=A+B+C+D;
 code= make32(0x00,0xCA,(0xA0+matriz_accionada),matriz_accionada);
  
  // Bucle principal del programa
  while (true)
  {
   restart_wdt();
    enviar_codigo();
  }
}

