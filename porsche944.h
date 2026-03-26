/*
================================================================================
  SPEEDUINO DECODER HEADER — PORSCHE 944
================================================================================
  This file declares the functions that make up the Porsche 944 decoder.
  It is included by decoders.h so the rest of Speeduino knows these exist.

  Think of this file as a "table of contents" — it lists the functions
  without containing the actual code. The actual code lives in porsche944.cpp

  To register this decoder in Speeduino:
  1. Add this line to decoders.h with the other decoder includes:
       #include "decoders/porsche944.h"

  2. Add the #define to decoders.h with the other decoder numbers:
       #define DECODER_PORSCHE944   XX   // Replace XX with next available number
                                         // Current last known is DECODER_FORD_TFI = 28
                                         // So use 29

  3. Add to decoder_init.cpp in the switch(configPage4.TrigPattern) block:
       case DECODER_PORSCHE944:
         triggerHandler          = triggerPri_Porsche944;
         triggerSecondaryHandler = triggerSec_Porsche944;
         getRPM                  = getRPM_Porsche944;
         getCrankAngle           = getCrankAngle_Porsche944;
         triggerSetEndTeeth      = triggerSetEndTeeth_Porsche944;
         if(configPage4.TrigEdge == 0) { primaryTriggerEdge = RISING; }
         else                          { primaryTriggerEdge = FALLING; }
         secondaryTriggerEdge = FALLING; // Reference pulse fires on falling edge
         decoder = triggerSetup_Porsche944();
         break;

  4. Add to speeduino.ini trigger list:
       #define trigger_Porsche944  = XX  // Same number as step 2

  5. Add to the TrigPattern dropdown in speeduino.ini:
       "Porsche 944"  // In the triggerPattern = bits line
================================================================================
*/

#ifndef DECODER_PORSCHE944_H    // "Include guard" — prevents this file from
#define DECODER_PORSCHE944_H    // being loaded twice if referenced multiple times

// ---------------------------------------------------------------------------
//  Function Declarations
//  These must exactly match the function signatures in porsche944.cpp
// ---------------------------------------------------------------------------

// Called once at startup — initializes all decoder variables
decoder_t triggerSetup_Porsche944(void);

// Called on every crank tooth — 130x per revolution (PRIMARY interrupt)
void triggerPri_Porsche944(void);

// Called on every reference pulse — once per revolution (SECONDARY interrupt)
void triggerSec_Porsche944(void);

// Returns current RPM as an unsigned 16-bit integer
uint16_t getRPM_Porsche944(void);

// Returns current crank angle in degrees (0-719)
int getCrankAngle_Porsche944(void);

// Sets the end teeth for ignition scheduling
void triggerSetEndTeeth_Porsche944(void);

#endif // DECODER_PORSCHE944_H
