
#ifndef AUTOMATONECONSTS_9274528104
#define AUTOMATONECONSTS_9274528104

#define MCU_RP2350B

#define PIN_PB_MODE    21
#define PIN_PB_QUICK   26
#define PIN_LCD_nRESET  3
#define PIN_LCD_DC      4
#define PIN_LCD_CSn     5
#define PIN_LCD_SCK     6
#define PIN_LCD_TX      7
#define PIN_SDC_RX      8
#define PIN_SDC_CSn     9
#define PIN_SDC_SCK    10
#define PIN_SDC_TX     11
#define PIN_SPEAKER    12
#define PIN_USDS_TRIGL 13
#define PIN_USDS_ECHOL 14
#define PIN_USDS_TRIGR 15
#define PIN_USDS_ECHOR 16

// NO POTS
// #if defined(MCU_RP2350A) || defined(MCU_RP2354A)
// #define POT_OCT_PIN 27
// #define POT_RANGE_PIN 28
// #elif defined(MCU_RP2350B) || defined(MCU_RP2354B)
// #define POT_OCT_PIN 41
// #define POT_RANGE_PIN 42
// #endif

#define NOTE_MIN 48 // C4 (from C0)
#define NOTE_MAX 72 // C6 (from C0)
#define NOTE_BASE 4.031359714f // log2(C0)
#define NOTE_STEP 0.083333333f // log note step
// #define FREQ_MIN 261.625565301f // C4
// #define FREQ_MAX 1046.502261202f // C6
#define USDS_NORM_SELECT_THRESH 0.1f
#define AUTOTUNE_DEFAULT_STATE true

#endif
