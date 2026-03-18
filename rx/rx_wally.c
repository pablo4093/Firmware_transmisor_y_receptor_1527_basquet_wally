
/*
  Decodificador EV1527
  Identifica protocolo EV1527 mediante una entrada demodulada RF de 433 MHz.
  lo adapto al cartel de basquet que hizo un se駉r ya fallecido
  el cual recibe 4 bits por el puerto A de un 16F877 mas un quinto bit de VT,que sirve para leer el codigo numero(0))
*/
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
// Definici贸n del pin de entrada RF en PA4 (Puerto A, Bit 4), con configuraci贸n activa en bajo.
#define RF_IN PIN_A4
#define VT PIN_A5
#define OUT_A PIN_A0
#define OUT_B PIN_A1
#define OUT_C PIN_A2
#define OUT_D PIN_A3
#define PRELOAD_VALUE_TIMER 0xBDC //t1 4MHz/4 and div by 4 para 250ms
// Constantes para la recepci贸n del c贸digo.
// tiempos en microsegundos*10 porque se cuentan cada 10 us
#define PREAMBLE_LOWER_COMPARISON_LIMIT 300 // centro de preambulos tanto de ev1527 como de 32bit pronext 1400
#define PREAMBLE_UPPER_COMPARISON_LIMIT 1710
#define ZERO_LOWER_COMPARISON_LIMIT 80 // centro de ev1527 132 centro de 32bit pronext 158
#define ZERO_UPPER_COMPARISON_LIMIT 180
#define ONE_LOWER_COMPARISON_LIMIT 25 // centro de ev1527 44 centro de 32bit pronext 53
#define ONE_UPPER_COMPARISON_LIMIT 63
// Constante para mantener el LED encendido durante 200 ms (1920 ciclos a 9600 Hz).
#define LED_ON_200ms 1920
#define START_SUSTAIN_TIMER set_timer1(PRELOAD_VALUE_TIMER);T1CON=1
// Variables para almacenar el c贸digo recibido.
int32 code = 0; // Almacena el c贸digo EV1527 de 24 bits.
// uint32_t code_ant = 1; // Almacena el c贸digo anterior para comparaci贸n.
int8 preamble_detected = 0;     // Indica si se detect贸 el pre谩mbulo.
int16 usec_qty = 0;             // Cantidad de microsegundos medidos en la transmisi贸n.
int8 position = 0;              // Posici贸n actual del bit (0 a 23).
int8 code0, code1, code2, code3;
// en la interrupcion utilizarla para el stay_on del VT
//para sostener una salida valida un tiempo mas de recibido el ultimo paquete
// Funci贸n para medir el tiempo en que la se帽al RF permanece en bajo.
int16 usec_low(void)
{
   int16 usec_count=0;
   //Espera mientras la se帽al RF est茅 en alto.
   while(input(RF_IN)!=0)
   {
   }
   //Mide el tiempo en que la se帽al RF permanece en bajo.
   while(input(RF_IN)==0)
   {
      delay_us(10);
      usec_count++;
      if(usec_count>60000)
      {
         break;//Limita la medici贸n para evitar desbordes.
      }
   }
   return usec_count;
}
#int_TIMER1
void timer1_isr()
{
   //funcion para cerrar la salida y VT porque se cumplio el tiempo
   TMR1ON=0;
   output_low(VT);
   output_low(OUT_D);
   output_low(OUT_C);
   output_low(OUT_B);
   output_low(OUT_A);
}
// Funci贸n principal del programa.
void main(void)
{
   restart_wdt();
   setup_wdt(WDT_2304MS);
   set_tris_c(0b00010000);
   set_tris_a(0b00000000);
   setup_timer_1(T1_INTERNAL|T1_DIV_BY_4);
   TMR1ON=0;
   output_low(VT);
   output_low(OUT_D);
   output_low(OUT_C);
   output_low(OUT_B);
   output_low(OUT_A);
   //Bucle principal.
   while(true)
   {
      
      restart_wdt();
      //Detecci贸n del pre谩mbulo.
      usec_qty=usec_low();
      if(usec_qty>PREAMBLE_LOWER_COMPARISON_LIMIT&&usec_qty<PREAMBLE_UPPER_COMPARISON_LIMIT)
      {
         preamble_detected=1;
         position=0;//Reinicia la posici贸n de bits.
      }
      else
      {
         preamble_detected=0;
      }
      //Recepci贸n del c贸digo.
      if(preamble_detected==1)
      {
         preamble_detected=0;
         while(position<32)
         {
            usec_qty=usec_low();
            if(usec_qty>ZERO_LOWER_COMPARISON_LIMIT&&usec_qty<ZERO_UPPER_COMPARISON_LIMIT)//centro de ev1527 132 centro de 32bit pronext 158
            {
               //code=(code<<1)|0;//Almacena un bit 0.
               bit_clear(code,position);
               position++;
            }
            else if(usec_qty>ONE_LOWER_COMPARISON_LIMIT&&usec_qty<ONE_UPPER_COMPARISON_LIMIT)//centro de ev1527 44 centro de 32bit pronext 53
            {
              // code=(code<<1)|1;//Almacena un bit 1.
               bit_set(code,position);
               position++;
            }
            else if(position==24)
            {
               //seguro es un ev1527
               position=23;
              // code=code&0x00FFFFFF;
               break;
            }
            else
            {
               position=0;//Reinicia la recepci贸n si el tiempo es incorrecto.
               code=0;
               break;
            }
         }
         //Transmisi贸n si el c贸digo coincide dos veces seguidas.
         if(position==32||position==23)
         {
            //resetea y dispara el timer
            //codigo de entrada 0x00CAAB7X->X es el codigo de 0d a 15d
            code0=make8(code,0);
            code1=make8(code,1);
            code2=make8(code,2);
            code3=make8(code,3);
            if(code3==0x00&&code2==0xAA&&code1==0xAB&&code0>=0x70)
            {
               START_SUSTAIN_TIMER;
               output_bit(OUT_D,bit_test(code0,3));
               output_bit(OUT_C,bit_test(code0,2));
               output_bit(OUT_B,bit_test(code0,1));
               output_bit(OUT_A,bit_test(code0,0));
               output_high(VT);
            }
            
            
            position=0;//Reinicia la posici贸n de bits.
            code=0;
         }
      }
   }
}
