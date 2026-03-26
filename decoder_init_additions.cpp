// ==============================================================================
// DECODER_INIT.CPP ADDITIONS FOR PORSCHE 944
// ==============================================================================
// This is NOT a standalone file.
// Find the switch(configPage4.TrigPattern) block in decoder_init.cpp
// and add the case below alongside all the other decoder cases.
//
// Also add this near the top of decoder_init.cpp with the other includes:
//     #include "decoders/porsche944.h"
// ==============================================================================

    case DECODER_PORSCHE944:
      // -----------------------------------------------------------------------
      // Wire up the 5 function pointers to our Porsche 944 decoder functions
      // These pointers are what Speeduino's main loop actually calls
      // -----------------------------------------------------------------------
      triggerHandler          = triggerPri_Porsche944;    // Crank tooth ISR
      triggerSecondaryHandler = triggerSec_Porsche944;    // Reference pulse ISR
      getRPM                  = getRPM_Porsche944;        // RPM calculator
      getCrankAngle           = getCrankAngle_Porsche944; // Angle calculator
      triggerSetEndTeeth      = triggerSetEndTeeth_Porsche944; // Ignition end teeth

      // -----------------------------------------------------------------------
      // Primary trigger edge (crank speed sensor)
      // VR sensors typically trigger on FALLING edge as the tooth passes
      // This can be flipped in TunerStudio if sync is not achieved
      // -----------------------------------------------------------------------
      if(configPage4.TrigEdge == 0) { primaryTriggerEdge = RISING; }
      else                          { primaryTriggerEdge = FALLING; }

      // -----------------------------------------------------------------------
      // Secondary trigger edge (reference pulse sensor)
      // The 944 reference sensor fires a single pulse once per revolution
      // FALLING edge is the typical active edge for VR reference sensors
      // -----------------------------------------------------------------------
      secondaryTriggerEdge = FALLING;

      // -----------------------------------------------------------------------
      // Run the setup function — initializes tooth counts, filter times, etc.
      // -----------------------------------------------------------------------
      decoder = triggerSetup_Porsche944();
      break;
