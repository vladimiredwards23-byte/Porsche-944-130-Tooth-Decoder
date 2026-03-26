/*
================================================================================
  SPEEDUINO DECODER — PORSCHE 944 (ALL YEARS)
================================================================================
  Trigger Wheel:  130-tooth crank wheel (flywheel ring gear)
  Primary Sensor: Variable Reluctance (VR) — crank speed
  Secondary Sensor: Variable Reluctance (VR) — reference pulse (TDC marker)

  How it works:
  - The reference sensor fires ONCE per crank revolution at a known position
  - The speed sensor fires 130 times per crank revolution (one per tooth)
  - When the reference pulse fires, we know EXACTLY where the crank is
  - After that, we count teeth to interpolate the angle between ref pulses

  Crank angle math:
  - 360 degrees / 130 teeth = 2.7692...° per tooth (non-integer)
  - To avoid floating point, we use integer ratio math:
      angle = (toothCount * 360) / 130
  - The reference pulse resets our absolute position every revolution

  Based on the Audi 135-tooth decoder architecture by the Speeduino team.
  Adapted for Porsche 944 by [YOUR NAME HERE]
================================================================================
*/

#include "decoders.h"

// ---------------------------------------------------------------------------
//  CONSTANTS
// ---------------------------------------------------------------------------

#define PORSCHE_944_TEETH          130     // Physical teeth on crank wheel
#define PORSCHE_944_DEGREES        360UL   // Degrees in one full revolution
                                           // UL = unsigned long, prevents
                                           // overflow in integer math

// The crank angle at which the reference sensor fires.
// This needs to be confirmed on the actual engine with a timing light.
// A common starting value for the 944 is ~114° BTDC on the compression stroke
// but YOU MUST VERIFY THIS on your specific engine.
// Change this value during tuning to match your actual reference pulse position.
#define PORSCHE_944_REF_ANGLE      114     // *** VERIFY ON YOUR ENGINE ***


// ---------------------------------------------------------------------------
//  triggerSetup_Porsche944()
//  Called ONCE at startup to initialize all decoder variables
// ---------------------------------------------------------------------------
decoder_t triggerSetup_Porsche944(void)
{
    decoder_t decoder;  // The struct that holds all decoder state

    // --- Tooth Geometry ---
    // How many degrees between teeth (stored as integer, ratio applied later)
    // We store numerator/denominator separately since 360/130 is not an integer
    decoder.triggerToothAngle = 2;          // Approximate integer (2.769°)
                                            // getCrankAngle uses full ratio math
                                            // this value used only for filter timing

    // --- Tooth Count ---
    decoder.currentStatus.hasSync = false;  // No sync until ref pulse fires
    toothCurrentCount = 0;                  // Current tooth since last ref pulse
    toothLastToothTime = 0;                 // Timestamp of last tooth
    toothLastMinusOneToothTime = 0;         // Timestamp of tooth before that

    // --- Filter Time ---
    // Minimum time between teeth at maximum RPM — ignores noise/bounce
    // Formula: microseconds per revolution at MAX_RPM / number of teeth
    // MAX_RPM defined in speeduino config (typically 10000-15000)
    decoder.triggerFilterTime = (MICROS_PER_MIN / MAX_RPM) / PORSCHE_944_TEETH;

    // --- Decoder Properties ---
    decoder.secondaryToothCount = 1;        // One reference pulse per revolution
    decoder.decoderHasFixedCrankingTiming = true;  // We can fire at cranking
    decoder.decoderHasSecondaryToothLogger = true; // Log the ref pulse

    return decoder;
}


// ---------------------------------------------------------------------------
//  triggerPri_Porsche944()
//  Called on EVERY crank tooth — 130 times per revolution
//  This is an interrupt service routine (ISR) — keep it fast and simple
// ---------------------------------------------------------------------------
static void triggerPri_Porsche944(void)
{
    // Record the time this tooth arrived
    curTime = micros();
    curGap = curTime - toothLastToothTime;

    // --- Noise Filter ---
    // If teeth are arriving faster than physically possible, ignore it
    // This rejects electrical noise spikes from the VR sensor
    if ( curGap < triggerFilterTime ) { return; }

    // --- Count This Tooth ---
    toothCurrentCount++;

    // Wrap tooth count — should never exceed 130 between ref pulses
    // If it does, we've lost sync
    if (toothCurrentCount > PORSCHE_944_TEETH)
    {
        // We missed the reference pulse — lost sync
        // Reset and wait for the next reference pulse
        currentStatus.hasSync = false;
        toothCurrentCount = 0;
        return;
    }

    // --- Store Tooth Timing ---
    // We keep the last two tooth times for RPM averaging
    toothLastMinusOneToothTime = toothLastToothTime;
    toothLastToothTime = curTime;

    // --- Trigger Scheduler ---
    // Tell Speeduino's ignition/injection scheduler that a tooth arrived
    // It will decide whether to fire anything based on current crank angle
    if (currentStatus.hasSync == true)
    {
        // Only schedule events if we have a valid sync
        triggerToothAngleIsCorrect = true;
        scheduleCoilCharge();    // Check if ignition needs to fire
        scheduleInjection();     // Check if injection needs to fire
    }
}


// ---------------------------------------------------------------------------
//  triggerSec_Porsche944()
//  Called when the REFERENCE sensor fires — once per revolution
//  This is our absolute position anchor — this is where we KNOW where we are
// ---------------------------------------------------------------------------
static void triggerSec_Porsche944(void)
{
    // Record time of reference pulse
    curTime2 = micros();

    // --- Validate Tooth Count ---
    // When the reference pulse fires, we should have counted close to 130 teeth
    // since the last reference pulse. If the count is wildly wrong, something
    // is off (noise, missed teeth, etc.)
    //
    // We allow a small tolerance of +/- 2 teeth to account for minor issues
    if (toothCurrentCount > 0)  // Ignore very first startup
    {
        if ( (toothCurrentCount < (PORSCHE_944_TEETH - 2)) ||
             (toothCurrentCount > (PORSCHE_944_TEETH + 2)) )
        {
            // Tooth count is wrong — don't trust this reference pulse
            // Could be noise on the reference sensor line
            // Reset and try again next revolution
            currentStatus.hasSync = false;
            toothCurrentCount = 0;
            return;
        }
    }

    // --- We Have a Valid Reference Pulse — Reset Position ---
    // This is the heart of the decoder:
    // We now know EXACTLY where the crank is
    toothCurrentCount = 0;              // Reset tooth counter to zero
                                        // tooth 0 = reference pulse position
    currentStatus.hasSync = true;       // We are now synced!
    currentStatus.startRevolutions++;   // Increment revolution counter

    // Store the reference pulse timestamp for RPM calculation
    toothLastSecToothTime = toothLastMinusOneSecToothTime;
    toothLastMinusOneSecToothTime = curTime2;
}


// ---------------------------------------------------------------------------
//  getRPM_Porsche944()
//  Calculate and return current RPM
// ---------------------------------------------------------------------------
static uint16_t getRPM_Porsche944(void)
{
    uint16_t tempRPM = 0;

    if (currentStatus.hasSync == true)
    {
        if (currentStatus.RPM < currentStatus.crankRPM)
        {
            // --- Cranking RPM (low speed) ---
            // At low RPM, use time between reference pulses (full revolutions)
            // This is more stable than tooth-to-tooth timing at low speed
            if (toothLastSecToothTime > 0 && toothLastMinusOneSecToothTime > 0)
            {
                tempRPM = RpmFromPeriod(toothLastSecToothTime -
                                        toothLastMinusOneSecToothTime);
            }
        }
        else
        {
            // --- Running RPM (higher speed) ---
            // At running RPM, use tooth-to-tooth timing — faster response
            // Average over multiple teeth for stability
            tempRPM = stdGetRPM(PORSCHE_944_TEETH);
        }
    }

    return tempRPM;
}


// ---------------------------------------------------------------------------
//  getCrankAngle_Porsche944()
//  Return the current crank angle in degrees (0-719 for 4-stroke)
// ---------------------------------------------------------------------------
static int16_t getCrankAngle_Porsche944(void)
{
    int16_t crankAngle = 0;

    if (currentStatus.hasSync == true)
    {
        // --- Snapshot current tooth count atomically ---
        // We disable interrupts briefly to get a consistent snapshot
        // (a new tooth could arrive mid-calculation otherwise)
        noInterrupts();
        uint16_t tempToothCount = toothCurrentCount;
        unsigned long tempToothTime = toothLastToothTime;
        interrupts();

        // --- Calculate angle since last reference pulse ---
        // angle = (toothCount * 360) / 130
        // Using UL (unsigned long) to prevent integer overflow
        crankAngle = (int16_t)((tempToothCount * PORSCHE_944_DEGREES)
                                / PORSCHE_944_TEETH);

        // --- Add the reference pulse offset ---
        // The reference pulse doesn't fire at 0° — it fires at a known offset
        // Add that offset to get the true crank angle
        crankAngle += PORSCHE_944_REF_ANGLE;

        // --- Wrap to 720° (two revolutions for 4-stroke) ---
        if (crankAngle >= 720) { crankAngle -= 720; }
        if (crankAngle < 0)    { crankAngle += 720; }
    }

    return crankAngle;
}
