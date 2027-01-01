/*
 * -------------------------------------------------------------------
 * CircuitSetup.us Status Indicator Display
 * (C) 2023-2027 Thomas Winischhofer (A10001986)
 * https://github.com/realA10001986/SID
 * https://sid.out-a-ti.me
 * This code was written without the use of artificial intelligence.
 *
 * Main controller
 *
 * -------------------------------------------------------------------
 * License: Modified MIT NON-AI
 * 
 * Permission is hereby granted, free of charge, to any person or entity
 * obtaining copy of this software and associated documentation files 
 * (the "Software"), to deal in the Software without restriction, including 
 * without limitation the rights to use, copy, modify, merge, publish, 
 * distribute, sublicense, and/or sell copies of the Software, and to 
 * permit persons to whom the Software is furnished to do so, subject to 
 * the following conditions:
 *
 * 1. The above copyright notice and this permission notice in its entirety 
 *    shall be included in all copies or substantial portions of the Software.
 *
 * 2. Links inside the Software pointing to the original source must not be
 *    changed or removed.
 *
 * 3. The Software and any modifications made to it may not be used for the
 *    purpose of training or improving machine learning algorithms, including
 *    but not limited to artificial intelligence, natural language processing, 
 *    or data mining. This condition applies to any derivatives, modifications, 
 *    or updates based on the Software code. Any usage of the Software in an 
 *    AI-training dataset is considered a breach of this License.
 *
 * 4. The Software may not be included in any dataset used for training or
 *    improving machine learning algorithms, including but not limited to 
 *    artificial intelligence, natural language processing, or data mining.
 *
 * 5. Any person or organization found to be in violation of these restrictions
 *    will be subject to legal action and may be held liable for any damages
 *    resulting from such use.
 * 
 * 6. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 *    OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF 
 *    MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. 
 *    IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY 
 *    CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, 
 *    TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE 
 *    SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include "sid_global.h"

#include <Arduino.h>
#include <WiFi.h>
#include "input.h"

#include "sid_main.h"
#include "sid_config.h"
#include "sid_wifi.h"
#include "sid_sa.h"
#include "sid_siddly.h"
#include "sid_snake.h"

unsigned long powerupMillis = 0;

// The SID display object
sidDisplay sid(0x74, 0x72);

// The IR-remote object
static IRRemote ir_remote(0, IRREMOTE_PIN);
static uint8_t IRFeedBackPin = IR_FB_PIN;

static int  bootMode    = BOOTM_IGNORE;
bool        showUpdAvail = true;

// The tt button / TCD tt trigger
static SIDButton TTKey = SIDButton(TT_IN_PIN,
    false,    // Button/Trigger is active HIGH
    false,    // Disable internal pull-up resistor
    true      // Enable internal pull-down resistor
);

#define TT_DEBOUNCE    50    // tt button debounce time in ms
#define TT_PRESS_TIME 200    // tt button will register a short press
#define TT_HOLD_TIME 5000    // time in ms holding the tt button will count as a long press
static bool isTTKeyPressed = false;
static bool isTTKeyHeld = false;

bool networkTimeTravel = false;
bool networkReentry    = false;
bool networkAbort      = false;
bool networkAlarm      = false;
uint16_t networkLead   = ETTO_LEAD;
uint16_t networkP1     = 6600;

static bool tcdIsBusy  = false;
int         sidBusy    = 0;

#define SID_IDLE_0    0   // Do not change order
#define SID_IDLE_1    1
#define SID_IDLE_2    2
#define SID_IDLE_3    3
#define SID_IDLE_BL   4   // "backlot mode"
#define SID_IDLE_IDC  5   // text / "identity crisis"

#define SBLF_REPEAT   1
#define SBLF_ISTT     2
#define SBLF_LM       4
#define SBLF_SKIPSHOW 8
#define SBLF_LMTT     16
#define SBLF_NOBL     32
#define SBLF_ANIM     64
#define SBLF_STRICT   128
#define SBLF_BLMD     256
uint16_t              idleMode = 0;
bool                  strictMode = true;
static int            sidBaseLine = 0;
static int            strictBaseLine = 0;
static bool           blWayup = true;
static unsigned long  lastChange = 0;
static unsigned long  idleDelay = 800;
static uint8_t        oldIdleHeight[10] = { 
    19, 19, 19, 19, 19, 19, 19, 19, 19, 19
};

static int            LMIdx, LMY, LMState;
static unsigned long  LMAdvNow, LMDelay;
static unsigned long  lastChange2 = 0;
static unsigned long  idleDelay2 = 800;
static char           LM[] = { 0xa8,0xa8,0xca,0xc9,0xcb,0xc3,0xa8,0xdc,0xc7,0xa8,0xdc,0xc0,0xcd,0xa8,0xce,0xdd,0xdc,0xdd,0xda,0xcd,0xa8,0 }; // Space at beginning for letting pattern grow first
static const char     LMTT[] = { 36, 37, 38, 39, 0 };

#define ID5_STEPS 14
static int id5idx = 0;
static const uint8_t idle5[ID5_STEPS][10] = {
    {  6,  8,  6,  5,  8, 11, 11, 11, 12, 12 }, // 1
    { 10, 10, 10, 11, 11, 11, 11, 11, 12, 12 }, // 2
    { 14, 14, 15, 13, 13, 11, 11, 11, 12, 12 }, // 3
    { 14, 14, 15, 13, 13, 13, 13, 15, 14, 14 }, // 4
    { 14, 14, 15, 13, 13, 15, 16, 19, 16, 17 }, // 5
    { 16, 18, 17, 15, 17, 15, 16, 19, 16, 17 }, // 6
    { 16, 18, 17, 15, 17, 20, 18, 20, 20, 20 }, // 7
    { 19, 20, 20, 17, 19, 20, 18, 20, 20, 20 }, // 8
    { 16, 18, 17, 15, 17, 20, 18, 20, 20, 20 }, // 9
    { 16, 18, 17, 15, 17, 15, 16, 19, 16, 17 }, // 10
    { 14, 14, 15, 13, 13, 15, 16, 19, 16, 17 }, // 11
    { 14, 14, 15, 13, 13, 13, 13, 15, 14, 14 }, // 12
    { 14, 14, 15, 13, 13, 11, 11, 11, 12, 12 }, // 13
    { 10, 10, 10, 11, 11, 11, 11, 11, 12, 12 }  // 14
};

static bool useTCDS     = false;
static bool usingTCDS   = false;
static bool spdIsGPS    = false;
static bool spdIsRoR    = false;
static int16_t tcdSpeed = -1;
static int16_t prevTCDSpeed = -2;
static int16_t oldTCDSpeed  = -2;

static bool useNM = false;
static bool tcdNM = false;
bool        sidNM = false;
static bool useFPO = false;
static bool tcdFPO = false;
static int  FPOSAMode = -1;
static bool bttfnTT = true;
static bool oldSidNM = false;

bool doPrepareTT = false;
bool doWakeup = false;

static bool skipTTAnim = false;

// Time travel status flags etc.
bool                 TTrunning = false;  // TT sequence is running
static bool          extTT = false;      // TT was triggered by TCD
static unsigned long TTstart = 0;
static unsigned long P0duration = ETTO_LEAD;
static unsigned long P1_maxtimeout = 10000;
static bool          TTP0 = false;
static bool          TTP1 = false;
static bool          TTP2 = false;
static unsigned long TTFInt = 0;
static unsigned long TTFDelay = 0;
static unsigned long TTfUpdNow = 0;
static int           TTcnt = 0;
static int           TTClrBar = 0;
static int           TTClrBarInc = 1;
static int           TTBarCnt = 0;
static bool          TTBri = false;
static bool          TTSAStopped = false;
static uint16_t      TTsbFlags = 0;
static int           TTLMIdx = 0;
static bool          TTLMTrigger = false;
static int           TTsidBaseLineIdx = 0;

#define TT_SQF_LN 51
static const uint8_t ttledseqfull[TT_SQF_LN][10] = {
    {  1,  0,  0,  4,  0,  0,  0,  0,  0,  0 },
    {  2,  1,  0,  4,  0,  0,  0,  0,  0,  0 },
    {  3,  2,  0,  5,  0,  0,  0,  0,  0,  0 },
    {  4,  2,  0,  6,  0,  0,  0,  0,  0,  0 },
    {  4,  3,  0,  6,  0,  0,  0,  0,  0,  0 },
    {  4,  3,  0,  7,  0,  0,  0,  0,  0,  0 },
    {  4,  4,  0,  7,  0,  0,  0,  0,  0,  0 },
    {  4,  4,  0,  8,  0,  0,  0,  0,  0,  0 },
    {  4,  5,  0,  9,  0,  0,  0,  0,  0,  0 },
    {  4,  5,  0,  9,  0,  1,  0,  0,  0,  0 }, // 10
    {  5,  5,  0,  9,  0,  1,  0,  0,  0,  0 },
    {  5,  6,  0, 10,  0,  1,  0,  0,  0,  0 },
    {  5,  7,  0, 10,  0,  1,  0,  0,  0,  1 },
    {  5,  8,  0, 10,  0,  1,  0,  0,  0,  2 },
    {  6,  9,  0, 10,  0,  2,  0,  0,  0,  3 },
    {  6,  9,  0, 10,  0,  2,  1,  0,  0,  4 },
    {  6,  9,  0, 10,  0,  3,  1,  0,  0,  5 },
    {  6,  9,  0, 10,  0,  3,  2,  0,  0,  6 },
    {  6,  9,  0, 10,  0,  3,  3,  0,  0,  7 },
    {  6,  9,  0, 10,  0,  3,  4,  0,  0,  8 }, // 20
    {  6,  9,  0, 10,  0,  3,  4,  0,  0,  9 },
    {  7, 10,  0, 10,  0,  3,  4,  0,  0,  9 },
    {  7, 10,  0, 10,  0,  4,  5,  0,  1,  9 },
    {  8, 10,  0, 10,  0,  4,  6,  0,  1,  9 },
    {  8, 10,  0, 10,  0,  4,  7,  0,  2,  9 },
    {  8, 10,  0, 10,  0,  4,  8,  0,  2, 10 },
    {  8, 10,  0, 10,  0,  4,  8,  0,  3, 10 },
    {  8, 10,  0, 10,  0,  4,  9,  0,  3, 10 },
    {  8, 10,  0, 10,  0,  4, 10,  0,  3, 10 },
    {  9, 10,  0, 10,  0,  4, 10,  0,  4, 10 }, // 30
    {  9, 10,  0, 10,  0,  5, 10,  0,  5, 10 },
    {  9, 10,  0, 10,  0,  6, 10,  0,  6, 10 },
    {  9, 10,  0, 10,  0,  7, 10,  0,  7, 10 },
    { 10, 10,  0, 10,  0,  8, 10,  0,  8, 10 },
    { 10, 10,  0, 10,  0,  9, 10,  0,  9, 10 },
    { 10, 10,  1, 10,  0, 10, 10,  0, 10, 10 },
    { 10, 10,  1, 10,  0, 11, 10,  0, 11, 10 },
    { 10, 10,  2, 10,  0, 12, 10,  0, 12, 10 },
    { 11, 10,  2, 10,  0, 12, 10,  0, 13, 10 },
    { 12, 10,  3, 10,  0, 12, 10,  0, 14, 10 }, // 40
    { 13, 10,  3, 10,  0, 12, 10,  0, 15, 10 },
    { 14, 10,  3, 10,  0, 12, 10,  0, 16, 10 },
    { 15, 10,  4, 10,  0, 12, 10,  0, 17, 10 },
    { 16, 10,  4, 10,  0, 12, 10,  0, 18, 10 },
    { 17, 10,  4, 10,  0, 12, 10,  0, 19, 10 },
    { 18, 10,  6, 10,  0, 12, 10,  0, 20, 10 },
    { 19, 10,  6, 10,  0, 12, 10,  0, 20, 10 },
    { 19, 11,  6, 10,  0, 12, 11,  0, 20, 10 },   // 48
    { 20, 15,  7, 10,  0, 12, 15,  0, 20, 10 },   // 51
    { 20, 20, 10, 10,  5, 12, 20,  6, 20, 10 },   // 55-ish
    { 20, 20, 13, 20, 20, 19, 20, 10, 20, 17 }    // 60 - tt
};

#define TT_SQ_LN 29
static const uint8_t ttledseq[TT_SQ_LN][10] = {
//     1   2   3   4   5   6   7   8   9  10
    {  0,  1,  0,  0,  0,  0,  0,  0,  0,  0 },   // 0
    {  1,  2,  0,  2,  0,  0,  1,  0,  1,  1 },   // 1
    {  2,  3,  0,  2,  0,  1,  2,  0,  1,  2 },   // 2
    {  3,  4,  0,  3,  0,  1,  3,  0,  2,  3 },   // 3
    {  4,  5,  0,  3,  0,  1,  4,  0,  2,  4 },   // 4
    {  5,  6,  0,  5,  0,  2,  6,  0,  2,  5 },   // 5
    {  6,  7,  0,  7,  0,  2,  7,  0,  2,  7 },   // 6    bl 6
    {  7,  9,  0,  9,  0,  3,  8,  0,  3,  9 },   // 7    bl 8
    {  8, 10,  0, 10,  0,  4,  9,  0,  3, 10 },   // 8  m bl 10 (26)
    {  8, 10,  0, 10,  0,  5,  9,  0,  4, 10 },   // 9
    {  8, 10,  0, 10,  0,  5,  9,  0,  5, 10 },   // 10
    {  8, 10,  0, 10,  0,  6,  9,  0,  6, 10 },   // 11
    {  8, 10,  0, 10,  0,  8,  9,  0,  7, 10 },   // 12
    {  8, 10,  0, 10,  0, 10,  9,  0,  8, 10 },   // 13
    {  8, 10,  0, 10,  0, 10,  9,  0,  9, 10 },   // 14
    { 10, 10,  1, 10,  0, 10, 10,  0, 10, 10 },   // 15 m bl 10 (36)
    { 10, 10,  1, 10,  0, 10, 10,  0, 10, 10 },   // 16 m bl 10
    { 10, 10,  1, 10,  0, 11, 10,  0, 11, 10 },   // 17 m       (37)
    { 10, 10,  2, 10,  0, 11, 10,  0, 12, 10 },   // 18 
    { 11, 10,  3, 10,  0, 11, 10,  0, 13, 10 },   // 19 
    { 12, 10,  3, 10,  0, 12, 10,  0, 14, 10 },   // 20 
    { 13, 10,  3, 10,  0, 12, 10,  0, 15, 10 },   // 21 m       (41)
    { 14, 10,  4, 10,  0, 12, 10,  0, 16, 10 },   // 22 
    { 15, 10,  4, 10,  0, 12, 10,  0, 17, 10 },   // 23 
    { 16, 10,  4, 10,  0, 12, 10,  0, 18, 10 },   // 24 m       (44)
    { 19, 10,  6, 10,  0, 12, 10,  0, 20, 10 },   // 25 m       (47)
    { 20, 15,  7, 10,  0, 12, 15,  7, 20, 10 },   // 26 m       (n/a)
    { 20, 20, 10, 10,  5, 12, 20, 10, 20, 10 },   // 27 m       (n/a)
    { 20, 20, 13, 20, 20, 19, 20, 10, 20, 17 },   // 28 m       (60)
};
static const uint8_t seqEntry[21] = {
  //  0  1  2  3  4  5  6  7  8  9 10  11  12  13  14  15  16  17  18  19  20      baseline
      0, 1, 2, 3, 4, 5, 6, 6, 7, 7, 8, 15, 18, 19, 20, 21, 21, 22, 22, 23, 24   // index in sequ
};

#define TT_AMP_STEPS 16
static const int TTampFacts[TT_AMP_STEPS] = {
    100, 110, 120, 130, 150,
    170, 200, 250, 300, 400, 
    500, 800, 1000, 1500, 2000, 2000
};

// Durations of tt phases for internal tt
#define P0_DUR          5000    // acceleration phase
#define P1_DUR_TCD      6600    // time tunnel phase (synced; overruled by TCD network commands)
#define P1_DUR          5000    // time tunnel phase (stand-alone)
#define P2_DUR          3000    // re-entry phase

bool         TCDbyWire  = false;
static bool  noETTOLead = false;

static unsigned long brichgnow = 0;
static unsigned long ipachgnow = 0;
static unsigned long irlchgnow = 0;
static unsigned long bmdchgnow = 0;
static unsigned long sachgnow  = 0;
static unsigned long strchgnow = 0;

static unsigned long ssLastActivity = 0;
static unsigned long ssDelay = 0;
static unsigned long ssOrigDelay = 0;
static bool          ssActive = false;
static bool          ssClock = false;
static bool          ssIsClock = false;
static int           ssClkPos = 0;
static uint8_t       ssDateBuf[8];
static bool          ssNMbuf = false;
static bool          ssClockOffinNM = false;

static bool          nmOld = false;
static bool          fpoOld = false;
bool                 FPBUnitIsOn = true;
int                  blockScan = 0;

static bool          restoreToFact = false;

/*
 * Leave first two columns at 0 here, those will be filled
 * by a user-provided ir_keys.txt file on the SD card, and 
 * learned keys respectively.
 */
static uint32_t remote_codes[NUM_IR_KEYS][NUM_REM_TYPES] = {
//    L  Default     (L = Learned)
    { 0, 0x97483bfb },    // 0:  0
    { 0, 0xe318261b },    // 1:  1
    { 0, 0x00511dbb },    // 2:  2
    { 0, 0xee886d7f },    // 3:  3
    { 0, 0x52a3d41f },    // 4:  4
    { 0, 0xd7e84b1b },    // 5:  5
    { 0, 0x20fe4dbb },    // 6:  6
    { 0, 0xf076c13b },    // 7:  7
    { 0, 0xa3c8eddb },    // 8:  8
    { 0, 0xe5cfbd7f },    // 9:  9
    { 0, 0xc101e57b },    // 10: *
    { 0, 0xf0c41643 },    // 11: #
    { 0, 0x3d9ae3f7 },    // 12: arrow up
    { 0, 0x1bc0157b },    // 13: arrow down
    { 0, 0x8c22657b },    // 14: arrow left
    { 0, 0x0449e79f },    // 15: arrow right
    { 0, 0x488f3cbb }     // 16: OK/Enter
};

#define INPUTLEN_MAX 6
static char          inputBuffer[INPUTLEN_MAX + 8];
static char          inputBackup[INPUTLEN_MAX + 8];
static int           inputIndex = 0;
static bool          inputRecord = false;
static unsigned long lastKeyPressed = 0;
static int           maxIRctrls = NUM_REM_TYPES;
static char          lastIRkey = 0;
static unsigned long lastIRnow = 0;
static int           hashTri = 0, hashCnt = 0;

#define IR_FEEDBACK_DUR 300
static bool          irFeedBack = false;
static unsigned long irFeedBackNow = 0;
static unsigned long irFeedBackDur = IR_FEEDBACK_DUR;
static bool          irErrFeedBack = false;
static unsigned long irErrFeedBackNow = 0;
static int           irErrFBState = 0;
bool                 irShowPosFBDisplay = true;
bool                 irShowCmdFBDisplay = true;

bool                 irLocked = false;

bool                 IRLearning = false;
static uint32_t      backupIRcodes[NUM_IR_KEYS];
static int           IRLearnIndex = 0, IRLearnCount = 0;
static unsigned long IRLearnNow;
static unsigned long IRFBLearnNow;
static bool          IRLearnBlink = false;
static const char    IRLearnKeys[] = "0123456789*#\x02\x03\x04\x05\x06";
static bool          triggerIRLN = false;
static unsigned long triggerIRLNNow;

uint32_t             myRemID = 0x56781234;
static bool          remoteAllowed = false;
static bool          remMode = false;
static bool          remHoldKey = false;

static unsigned long pdsNow = 0;
static int16_t       pdsSeg[3] = { 0 };

#define BTTFN_VERSION              1
#define BTTFN_SUP_MC            0x80
#define BTTFN_SUP_ND            0x40
#define BTTFN_SUP_DB            0x20
#define BTTFN_DC_VERSION           1
#define BTTF_PACKET_SIZE          48
#define BTTF_DEFAULT_LOCAL_PORT 1338    // 1339, 1340 for multicast
#define BTTFN_POLL_INT          1000
#define BTTFN_POLL_INT_FAST      800
#define BTTFN_RESPONSE_TO        700
#define BTTFN_KA_OFFSET            3
#define BTTFN_KA_INTERVAL  ((60+BTTFN_KA_OFFSET)*1000)
#define BTTFN_DATA_TO          16200
#define BTTFN_TYPE_ANY     0    // Any, unknown or no device
#define BTTFN_TYPE_FLUX    1    // Flux Capacitor
#define BTTFN_TYPE_SID     2    // SID
#define BTTFN_TYPE_PCG     3    // Dash Gauges
#define BTTFN_TYPE_VSR     4    // VSR
#define BTTFN_TYPE_AUX     5    // Aux (user custom device, Jukebox)
#define BTTFN_TYPE_REMOTE  6    // Futaba remote control
#define BTTFN_NOT_PREPARE  1
#define BTTFN_NOT_TT       2
#define BTTFN_NOT_REENTRY  3
#define BTTFN_NOT_ABORT_TT 4
#define BTTFN_NOT_ALARM    5
#define BTTFN_NOT_REFILL   6
#define BTTFN_NOT_FLUX_CMD 7
#define BTTFN_NOT_SID_CMD  8
#define BTTFN_NOT_PCG_CMD  9
#define BTTFN_NOT_WAKEUP   10
#define BTTFN_NOT_AUX_CMD  11
#define BTTFN_NOT_VSR_CMD  12
#define BTTFN_NOT_SPD      15
#define BTTFN_NOT_INFO     16
#define BTTFN_NOT_PDS      17
#define BTTFN_NOT_DATA     128  // bit only, not value
#define BTTFN_REMCMD_KP_PING    4
#define BTTFN_REMCMD_KP_KEY     5
#define BTTFN_REMCMD_KP_BYE     6
#define BTTFN_REM_MAX_COMMAND   BTTFN_REMCMD_KP_BYE
#define BTTFN_REMCMD_KEEPALIVE 101
#define BTTFN_REMCMD_PS        102
#define BTTFN_REMCMD_DGREFILL  103
#define BTTFN_SSRC_NONE         0
#define BTTFN_SSRC_GPS          1
#define BTTFN_SSRC_ROTENC       2
#define BTTFN_SSRC_REM          3
#define BTTFN_SSRC_P0           4
#define BTTFN_SSRC_P1           5
#define BTTFN_SSRC_P2           6
#define BTTFN_TCDI1_NOREM     0x0001
#define BTTFN_TCDI1_NOREMKP   0x0002
#define BTTFN_TCDI1_EXT       0x0004
#define BTTFN_TCDI1_OFF       0x0008
#define BTTFN_TCDI1_NM        0x0010
#define BTTFN_TCDI2_BUSY      0x0001
#define BTTFN_TCDI2_TIMEINFO  0x8000
#define BTTFN_TS_SG           735
static const uint8_t BTTFUDPHD[4] = { 'B', 'T', 'T', 'F' };
static bool          useBTTFN = false;
static WiFiUDP       bttfUDP;
static UDP*          sidUDP;
static WiFiUDP       bttfMcUDP;
static UDP*          sidMcUDP;
static byte          BTTFUDPBuf[BTTF_PACKET_SIZE];
static byte          BTTFUDPTBuf[BTTF_PACKET_SIZE];
static unsigned long BTTFNUpdateNow = 0;
static unsigned long bttfnSIDPollInt = BTTFN_POLL_INT;
static unsigned long BTTFNTSRQAge = 0;
static unsigned long BTTFNLastCmdSent = 0;
static bool          BTTFNPacketDue = false;
static bool          BTTFNWiFiUp = false;
static uint8_t       BTTFNfailCount = 0;
static uint32_t      BTTFUDPID    = 0;
static unsigned long lastBTTFNpacket = 0;
static unsigned long lastBTTFNKA = 0;
static unsigned long bttfnLastNotData = 0;
static unsigned long BTTFNstartPolling = 0;
static bool          BTTFNBootTO = false;
static bool          haveTCDIP = false;
static IPAddress     bttfnTcdIP;
static uint32_t      bttfnTCDSeqCnt = 0;
static uint32_t      bttfnTCDDataSeqCnt = 0;
static uint32_t      bttfnSessionID = 0;
int                  bttfnHaveTCDSSID = 0;
char                 TCDSSID[8] = { 0 };
uint8_t              TCDpwMarker = 0;
static uint8_t       bttfnReqStatus = 0x53; // Request capabilities, status, speed, date/time
static bool          TCDSupportsRemKP = false;
static bool          TCDSupportsNOTData = false;
static bool          TCDSupportsSSID = false;
static bool          TCDhasTS = false;
static bool          bttfnDataNotEnabled = false;
static bool          BTTFNstopGrowInt = false;
static uint32_t      tcdHostNameHash = 0;
static byte          BTTFMCBuf[BTTF_PACKET_SIZE];
static IPAddress     bttfnMcIP(224, 0, 0, 224);
static uint32_t      bttfnSeqCnt[BTTFN_REM_MAX_COMMAND+1] = { 1 };

enum {
    BTTFN_KP_KS_PRESSED,
    BTTFN_KP_KS_HOLD,
};

static int      iCmdIdx = 0;
static int      oCmdIdx = 0;
static uint32_t commandQueue[16] = { 0 };

static uint8_t  bttfnDateBuf[8] = { 0xff };
static unsigned long bttfnDateNow = 0;

#ifdef ESP32
/*  "warning: taking address of packed member of 'struct <anonymous>' may 
 *  result in an unaligned pointer value"
 *  "GCC will issue this warning when accessing an unaligned member of 
 *  a packed struct due to the incurred penalty of unaligned memory 
 *  access. However, all ESP chips (on both Xtensa and RISC-V 
 *  architectures) allow for unaligned memory access and incur no extra 
 *  penalty."
 *  https://docs.espressif.com/projects/esp-idf/en/v5.1/esp32s3/migration-guides/release-5.x/5.0/gcc.html
 */
#define GET32(a,b)    *((uint32_t *)((a) + (b)))
#define SET32(a,b,c)  *((uint32_t *)((a) + (b))) = c
#else
#define GET32(a,b)          \
    (((a)[b])            |  \
    (((a)[(b)+1]) << 8)  |  \
    (((a)[(b)+2]) << 16) |  \
    (((a)[(b)+3]) << 24))   
#define SET32(a,b,c)                        \
    (a)[b]       = ((uint32_t)(c)) & 0xff;  \
    ((a)[(b)+1]) = ((uint32_t)(c)) >> 8;    \
    ((a)[(b)+2]) = ((uint32_t)(c)) >> 16;   \
    ((a)[(b)+3]) = ((uint32_t)(c)) >> 24; 
#endif 

// Forward declarations ------

static void startIRLearn();
static void endIRLearn(bool restore);
static void handleIRinput();
static void handleIRKey(int command);
static void handleRemoteCommand();
static void clearInpBuf();
static int  execute(bool isIR, bool injected);
static void startIRfeedback();
static void endIRfeedback();

static void showBaseLine(int variation = 20, uint16_t flags = 0);
static bool showIdle(bool freezeBaseLine = false);
static void play_startup();
static void show_ts();
static void timeTravel(bool TCDtriggered, uint16_t P0Dur = P0_DUR, uint16_t P1Dur = 0);

static void fadeOut();
static void showChar(const char text);
static void fadeOutChar();

static void span_start();
static void span_stop();
static void siddly_start();
static void siddly_stop();
static void snake_start();
static void snake_stop();

static void inc_bri();
static void dec_bri();

static void showDialogSegments(int16_t *s);

static void ttkeyScan();
static void TTKeyPressed();
static void TTKeyHeld();

static void ssStart();
static void ssEnd();
static void ssRestartTimer();
static void ssUpdateClock();

static void setTTOUT(uint8_t stat);

static bool bttfn_connected();
static bool bttfn_trigger_tt();
static bool bttfn_send_command(uint8_t cmd, uint8_t p1, uint8_t p2, uint8_t p3 = 0, uint8_t p4 = 0, uint8_t p5 = 0);
static void bttfn_setup();
static void bttfn_loop_quick();

void main_boot()
{
    // Reset TT-OUT
    pinMode(TT_OUT_PIN, OUTPUT);
    digitalWrite(TT_OUT_PIN, LOW);
    
    // Boot display, keep it dark
    sid.begin();
}

void main_setup()
{
    char *s = LM;
    
    Serial.println("Status Indicator Display version " SID_VERSION " " SID_VERSION_EXTRA);

    // Load settings
    loadBrightness();
    loadIdlePat();                    // load idle pattern
    loadStrict();                     // load strictMode
    updateConfigPortalStrictValue();  // Update current CP value
    loadIRLock();
    loadSASettings();
    updateConfigPortalSAValues();
    loadPosIRFB();
    loadIRCFB();
    updateConfigPortalIRFBValues();

    // Other options
    bootMode = loadBootMode();
    ssDelay = ssOrigDelay = atoi(settings.ssTimer) * 60 * 1000;
    useTCDS = evalBool(settings.useTCDS);
    useNM = evalBool(settings.useNM);
    useFPO = evalBool(settings.useFPO);
    bttfnTT = true; //evalBool(settings.bttfnTT);
    ssClock = evalBool(settings.ssClock);
    ssClockOffinNM = evalBool(settings.ssClockOffNM);

    skipTTAnim = evalBool(settings.skipTTAnim);

    if(evalBool(settings.disDIR))
        maxIRctrls--;
    
    // Determine if Time Circuits Display is connected
    // by wire and is source of GPIO tt trigger
    TCDbyWire = evalBool(settings.TCDpresent);
    noETTOLead = evalBool(settings.noETTOLead);

    for(int i = 0; i < BTTFN_REM_MAX_COMMAND+1; i++) {
        bttfnSeqCnt[i] = 1;
    }

    // Init IR feedback LED
    pinMode(IRFeedBackPin, OUTPUT);
    digitalWrite(IRFeedBackPin, LOW);

    // Set up TT button / TCD trigger
    TTKey.attachPress(TTKeyPressed);
    if(!TCDbyWire) {
        // If we are in fact a physical button, we need
        // reasonable values for debounce and press
        TTKey.setTiming(TT_DEBOUNCE, TT_PRESS_TIME, TT_HOLD_TIME);
        TTKey.attachLongPressStart(TTKeyHeld);
    } else {
        // If the TCD is connected, we can go more to the edge
        TTKey.setTiming(5, 50, 100000);
        // Long press ignored when TCD is connected
        // IRLearning by TT button only possible if "TCD connected by wire" unset.
    }
    
    if(showUpdAvail && updateAvailable()) {
        //sid.clearBuf();   // already clear at this point
        //sid.clearDisplayDirect();
        sid.specialSig(SID_SS_UPDAVAIL);
        sid.show();
        delay(1000);
        sid.specialSig(SID_SS_STOP);
        sid.clearBuf();
        sid.clearDisplayDirect();
        delay(300);
    }

    #ifdef SID_DBG
    Serial.println("Booting IR Receiver");
    #endif
    ir_remote.begin();

    memset(bttfnDateBuf, 0xff, sizeof(bttfnDateBuf));

    // Set busy to avoid premature bttfn messages
    sidBusy++;

    // Initialize BTTF network
    bttfn_setup();
    bttfn_loop();

    // Other inits
    idleDelay2 = 800 + ((int)(esp_random() % 200) - 100);

    for( ; *s; ++s) *s ^= (SBLF_SKIPSHOW + SBLF_STRICT);

    // If "Follow TCD fake power" is set,
    // stay silent and dark

    if(useBTTFN && useFPO && (WiFi.status() == WL_CONNECTED)) {
      
        FPBUnitIsOn = false;
        tcdFPO = fpoOld = true;

        sid.off();

        // Light up IR feedback for 500ms
        blockScan++;
        startIRfeedback();
        mydelay(500, false);
        endIRfeedback();
        blockScan--;

        Serial.println("Waiting for TCD fake power on");
    
    } else {

        // Otherwise boot:
        FPBUnitIsOn = true;

        // Play startup sequence
        play_startup();
        
        ssRestartTimer();

        if(bootMode == BOOTM_SA) {
            bootMode = BOOTM_IGNORE;
            span_start();
        }
        
    }

    #ifdef SID_DBG
    Serial.println("main_setup() done");
    #endif

    // Unset busy
    sidBusy--;

    // Delete previous IR input, start fresh
    ir_remote.resume();  
}

void main_loop()
{
    unsigned long now = millis();

    // Reset polling interval; will be overruled in showIdle if applicable
    bttfnSIDPollInt = BTTFN_POLL_INT;

    // Follow TCD fake power
    if(useFPO && (tcdFPO != fpoOld)) {
        if((fpoOld = tcdFPO)) {
            // Power off:
            FPBUnitIsOn = false;
            
            if(TTrunning) {
                TTrunning = false;
                // Reset to idle
                sa_setAmpFact(100);
                sid.setBrightness(255);
                // ...
            }
            setTTOUT(LOW);

            if(irFeedBack || irErrFeedBack) {
                endIRfeedback();
                irFeedBack = irErrFeedBack = false;
            }
            
            if(IRLearning) {
                endIRLearn(true); // Turns LEDs on
            }
            triggerIRLN = false;
            
            // Display OFF
            sid.off();

            // Backup last mode (idle or sa)
            FPOSAMode = saActive ? 1 : 0;

            // Specials off
            span_stop();
            siddly_stop();
            snake_stop();

            flushDelayedSave();
            
            // anything else?
            
        } else {
            // Power on: 
            FPBUnitIsOn = true;
            
            // Display ON, idle
            sid.clearDisplayDirect();
            lastChange = 0;
            sid.setBrightness(255);
            sid.on();

            // Play startup sequence
            play_startup();

            ssRestartTimer();
            ssActive = ssIsClock = false;

            sidBaseLine = strictBaseLine = 0;
            LMState = LMIdx = id5idx = 0;

            networkTimeTravel = false;
            doPrepareTT = false;
            doWakeup = false;

            ir_remote.loop();

            // anything else?

            // Restore sa mode if active before FPO
            if(bootMode == BOOTM_SA || (FPOSAMode > 0)) {
                span_start();
                bootMode = BOOTM_IGNORE;
            }
 
        }
    }

    // Discard (incomplete) input from IR after 30 seconds of inactivity
    if(now - lastKeyPressed >= 30*1000) {
        clearInpBuf();
    }

    // Eval flags set in handle_tcd_notification
    if(doPrepareTT) {
        doPrepareTT = false;
        if(FPBUnitIsOn && !IRLearning && !TTrunning) {
            prepareTT();
        }
    }
    if(doWakeup) {
        doWakeup = false;
        if(FPBUnitIsOn && !IRLearning && !TTrunning) {
            wakeup();
        }
    }

    // IR feedback
    if(irErrFeedBack && (now - irErrFeedBackNow > 250)) {
        irErrFeedBackNow = now;
        irErrFBState++;
        if(irErrFBState > 3) {
            irErrFeedBack = false;
            endIRfeedback();
        } else {
            (irErrFBState & 0x01) ? endIRfeedback() : startIRfeedback();
            irErrFeedBack = true;  // startIR clears it, so set it again
        }
    }
    if(irFeedBack && (now - irFeedBackNow > irFeedBackDur)) {
        endIRfeedback();
        irFeedBack = false;
    }

    if(IRLearning) {
        ssRestartTimer();
        if(now - IRFBLearnNow > 200) {
            IRLearnBlink = !IRLearnBlink;
            IRLearnBlink ? endIRfeedback() : startIRfeedback();
            IRFBLearnNow = now;
        }
        if(now - IRLearnNow > 20000) {
            endIRLearn(true);
            #ifdef SID_DBG
            Serial.println("main_loop: IR learning timed out");
            #endif
        }
    }

    // IR Remote loop
    if(FPBUnitIsOn) {
        if(ir_remote.loop()) {
            handleIRinput();
        }
        if(!IRLearning) {
            handleRemoteCommand();
        }
    }

    // Spectrum analyzer / Siddly / Snake loops
    if(FPBUnitIsOn && !TTrunning) {
        //unsigned long now2 = millis();
        sa_loop();
        //now2 = millis() - now2;
        //if(now2 > 0) Serial.printf("%d\n", now2);
        si_loop();
        sn_loop();
    }
    
    // IR learning triggered by IR?
    // (Timed delay for showing command entry feedback for a bit)
    if(triggerIRLN && (now - triggerIRLNNow > 1000)) {
        triggerIRLN = false;
        if(!TTrunning) {
            isTTKeyHeld = true;
        }
    }

    // TT button evaluation
    ttkeyScan();
    if(isTTKeyHeld) {
        isTTKeyHeld = isTTKeyPressed = false;
        if(FPBUnitIsOn && !TTrunning) {
            if(!IRLearning) {
                ssEnd();
                span_stop();
                siddly_stop();
                snake_stop();
                startIRLearn();
                #ifdef SID_DBG
                Serial.println("main_loop: IR learning started");
                #endif
            }
        }
    } else if(isTTKeyPressed) {
        isTTKeyPressed = false;
        if(FPBUnitIsOn && !TTrunning) {
            if(!TCDbyWire && ssActive) {
                // First button press when ss is active only deactivates SS
                ssEnd();
            } else if(IRLearning) {
                endIRLearn(true);
                #ifdef SID_DBG
                Serial.println("main_loop: IR learning aborted");
                #endif
            } else {
                if(TCDbyWire) {
                    ssEnd();
                }
                if(TCDbyWire || !bttfnTT || !bttfn_trigger_tt()) {
                    // P0 parm ignored for stand-alone TT
                    timeTravel(TCDbyWire, noETTOLead ? 0 : ETTO_LEAD);
                }
            }
        }
    }

    // Check for BTTFN/MQTT-induced TT
    if(networkTimeTravel) {
        networkTimeTravel = false;
        if(FPBUnitIsOn && !TTrunning) {
            if(!networkAbort) {
                ssEnd();
                timeTravel(true, networkLead, networkP1);
            }
        }
    }

    now = millis();
    
    if(TTrunning) {

        if(extTT) {

            // ***********************************************************************************
            // TT triggered by TCD (BTTFN, GPIO or MQTT) *****************************************
            // ***********************************************************************************

            if(TTP0) {   // Acceleration - runs for ETTO_LEAD ms by default

                if(!networkAbort && (now - TTstart < P0duration)) {

                    if(!TTFDelay || (now - TTfUpdNow >= TTFDelay)) {

                        if(TTFDelay) {
                            TTFDelay = 0;
                            TTfUpdNow = now;
                        } else if(TTFInt && (now - TTfUpdNow >= TTFInt)) {                         
                            if(saActive) {
                                if(TTcnt > 0) {
                                    TTcnt--;
                                    sa_setAmpFact(TTampFacts[TT_AMP_STEPS - 1 - TTcnt]);
                                }
                            } else {
                                if(TTcnt > 0) {
                                    TTcnt--;
                                    if(TTsbFlags & SBLF_STRICT) {
                                        TTsidBaseLineIdx = TT_SQF_LN - 1 - TTcnt;
                                        for(int i = 0, j; i < 10; i++) {
                                            j = ttledseqfull[TT_SQF_LN - 1 - TTcnt][i];
                                            if((TTsbFlags & SBLF_BLMD) && (j < oldIdleHeight[i])) j = oldIdleHeight[i];
                                            sid.drawBarWithHeight(i, j);
                                        }
                                    } else {
                                        TTsidBaseLineIdx = TT_SQ_LN - 1 - TTcnt;
                                        for(int i = 0, j; i < 10; i++) {
                                            j = ttledseq[TT_SQ_LN - 1 - TTcnt][i];
                                            if((TTsbFlags & SBLF_BLMD) && (j < oldIdleHeight[i])) j = oldIdleHeight[i];
                                            else if((TTsbFlags & SBLF_LMTT) && (j < 9)) j = 9;
                                            sid.drawBarWithHeight(i, j);
                                        }
                                    }
                                    sid.show();
                                }
                            }
                            TTfUpdNow = now;
                        }

                        if(saActive) {
                            sa_loop();
                        }

                    } else {

                        if(saActive) {
                            sa_loop();                            
                        } else {
                            showIdle(true);
                        }

                    }

                } else {

                    if(!networkAbort) {

                        setTTOUT(HIGH);
                      
                        if(TTstart == TTfUpdNow) {
                            // If we have missed P0, set last step of sequence at least
                            // Do this also in sa mode and if strict (pattern is same)
                            for(int i = 0; i < 10; i++) {
                                sid.drawBarWithHeight(i, ttledseq[TT_SQ_LN - 1][i]);
                            }
                            sid.show();
                        }
    
                        if(saActive) {
                            sa_deactivate();
                            TTSAStopped = true;
                        }

                        strictBaseLine = TT_SQF_LN - 1;
                        sidBaseLine = 19;

                    } else {

                        // determine baseline at time of abort
                        if(TTsbFlags & SBLF_STRICT) {
                            strictBaseLine = TTsidBaseLineIdx;
                        } else {
                            sidBaseLine = TTsidBaseLineIdx;
                        }

                    }

                    TTP0 = false;
                    TTP1 = true;
                    
                    TTstart = TTfUpdNow = now;
                    TTFInt = 1000 + ((int)(esp_random() % 200) - 100);

                    TTClrBar = TTBarCnt = 0;
                    TTClrBarInc = 1;
                    TTBri = false;

                    TTLMIdx = 0;
                    TTLMTrigger = false;

                }
            }
            if(TTP1) {   // Peak/"time tunnel" - ends with pin going LOW or MQTT "REENTRY" (or a long timeout)

                if(((!TCDbyWire && !networkReentry && !networkAbort) || 
                    (TCDbyWire && digitalRead(TT_IN_PIN)))               &&
                   (millis() - TTstart <  P1_maxtimeout) ) {
                    
                    if(TTFInt && (now - TTfUpdNow >= TTFInt)) {
                        if(TTLMTrigger) {
                            TTLMIdx++;
                            if(!LMTT[TTLMIdx]) TTLMIdx = 0;
                        }
                        showBaseLine(80, TTsbFlags | SBLF_ISTT);
                        TTfUpdNow = now;
                        if(TTsbFlags & SBLF_LMTT) {
                            TTLMTrigger = true;
                            TTFInt = 130;
                        } else {
                            TTFInt = 100 + ((int)(esp_random() % 100) - 50);
                        }
                    }
                    
                } else {

                    TTP1 = false;
                    TTP2 = true;

                    setTTOUT(LOW);

                    sid.setBrightness(255);

                    TTFInt = 50;
                    TTfUpdNow = now;
                    
                }
            }
            if(TTP2) {   // Reentry - up to us

                // Idle mode: Let showIdle take care of calming us down
                // SA mode: reduce ampFactor gradually

                if(TTSAStopped) {
                    sa_activate(false, 500);
                    TTSAStopped = false;
                }
                if(saActive && sa_setAmpFact(-1) > 100) {
                    if(now - TTfUpdNow >= TTFInt) {
                        TTcnt++;
                        if(TTcnt <= TT_AMP_STEPS) {
                            sa_setAmpFact(TTampFacts[TT_AMP_STEPS - 1 - TTcnt]);
                        }
                        TTfUpdNow = now;
                        TTFInt = 400 + ((int)(esp_random() % 100) - 50);
                    }
                    sa_loop();
                } else {
                    TTP2 = false;
                    TTrunning = false;
                    ssRestartTimer();
                    sa_setAmpFact(100);
                    LMState = LMIdx = 0;
                    id5idx = 8;
                }

            }
          
        } else {

            // ****************************************************************************
            // TT triggered by button (if TCD not connected), MQTT or IR ******************
            // ****************************************************************************
          
            if(TTP0) {   // Acceleration - runs for P0_DUR ms

                if(now - TTstart < P0_DUR) {

                    if(!TTFDelay || (now - TTfUpdNow >= TTFDelay)) {

                        TTFDelay = 0;
                        if(TTFInt && (now - TTfUpdNow >= TTFInt)) {
                            if(saActive) {
                                if(TTcnt > 0) {
                                    TTcnt--;
                                    sa_setAmpFact(TTampFacts[TT_AMP_STEPS - 1 - TTcnt]);
                                }
                            } else {
                                if(TTcnt > 0) {
                                    TTcnt--;
                                    if(TTsbFlags & SBLF_STRICT) {
                                        for(int i = 0, j; i < 10; i++) {
                                            j = ttledseqfull[TT_SQF_LN - 1 - TTcnt][i];
                                            if((TTsbFlags & SBLF_BLMD) && (j < oldIdleHeight[i])) j = oldIdleHeight[i];
                                            sid.drawBarWithHeight(i, j);
                                        }
                                        
                                    } else {
                                        for(int i = 0, j; i < 10; i++) {
                                            j = ttledseq[TT_SQ_LN - 1 - TTcnt][i];
                                            if((TTsbFlags & SBLF_BLMD) && (j < oldIdleHeight[i])) j = oldIdleHeight[i];
                                            else if((TTsbFlags & SBLF_LMTT) && (j < 9)) j = 9;
                                            sid.drawBarWithHeight(i, j);
                                        }
                                    }
                                    sid.show();
                                }
                            }
                            TTfUpdNow = now;
                        }
                        
                        if(saActive) {
                            sa_loop();
                        }

                    } else {
                        
                        if(saActive) {
                            sa_loop();
                        } else {
                            showIdle(true);
                        }

                    }

                } else {

                    if(saActive) {
                        sa_deactivate();
                        TTSAStopped = true;
                    }

                    setTTOUT(HIGH);

                    TTP0 = false;
                    TTP1 = true;
                    sidBaseLine = 19;
                    strictBaseLine = TT_SQF_LN - 1;
                    TTstart = TTfUpdNow = now;
                    TTFInt = 1000 + ((int)(esp_random() % 200) - 100);

                    TTClrBar = TTBarCnt = 0;
                    TTClrBarInc = 1;
                    TTBri = false;

                    TTLMIdx = 0;
                    TTLMTrigger = false;
                    
                }
            }
            
            if(TTP1) {   // Peak/"time tunnel" - runs for P1_DUR ms

                if(now - TTstart < P1_DUR) {
                    
                    if(TTFInt && (now - TTfUpdNow >= TTFInt)) {
                        if(TTLMTrigger) {
                            TTLMIdx++;
                            if(!LMTT[TTLMIdx]) TTLMIdx = 0;
                        }
                        showBaseLine(80, TTsbFlags | SBLF_ISTT);
                        TTfUpdNow = now;
                        if(TTsbFlags & SBLF_LMTT) {
                            TTLMTrigger = true;
                            TTFInt = 130;
                        } else {
                            TTFInt = 100 + ((int)(esp_random() % 100) - 50);
                        }
                    }
                    
                } else {

                    TTP1 = false;
                    TTP2 = true;

                    setTTOUT(LOW);

                    sid.setBrightness(255);

                    TTFInt = 50;
                    TTfUpdNow = now;
                    
                }
            }
            
            if(TTP2) {   // Reentry - up to us

                // Idle mode: Let showIdle take care of calming us down
                // SA mode: reduce ampFactor gradually

                if(TTSAStopped) {
                    sa_activate(false, 500);
                    TTSAStopped = false;
                }
                if(saActive && sa_setAmpFact(-1) > 100) {
                    if(now - TTfUpdNow >= TTFInt) {
                        TTcnt++;
                        if(TTcnt <= TT_AMP_STEPS) {
                            sa_setAmpFact(TTampFacts[TT_AMP_STEPS - 1 - TTcnt]);
                        }
                        TTfUpdNow = now;
                        TTFInt = 400 + ((int)(esp_random() % 100) - 50);
                    }
                    sa_loop();
                } else {
                    TTP2 = false;
                    TTrunning = false;
                    ssRestartTimer();
                    sa_setAmpFact(100);
                    LMState = LMIdx = 0;
                    id5idx = 8;
                }

            }

        }

    } else if(!siActive && !snActive && !saActive) {    // No TT currently

        if(!IRLearning) {

            if(networkAlarm || mqttDisp || hashTri) {
            
                ssEnd();
                
                if(!FPBUnitIsOn) {
                    sid.on();
                }

                if(networkAlarm) {
                    // play alarm sequence
                    showWordSequence("ALARM", 4);
                    networkAlarm = false;
                #ifdef HAVE_MQTT
                } else if(mqttDisp) {
                    showWordSequence(mqttMsg, 4);
                    mqttDisp = 0;
                #endif
                } else {
                    hashTri = hashCnt = 0;
                    show_ts();
                }
                
                if(!FPBUnitIsOn) {
                    sid.off();
                }
              
            } else {

                // Wake up on RotEnc/Remote speed changes; on GPS only if old speed was <=0
                if(tcdSpeed != oldTCDSpeed) {
                    if(FPBUnitIsOn && tcdSpeed >= 0) {
                        if((spdIsGPS && oldTCDSpeed <= 0) || spdIsRoR) {
                            wakeup();
                        }
                    }
                    oldTCDSpeed = tcdSpeed;
                }
    
                now = millis();
    
                // "Screen saver"
                if(FPBUnitIsOn) {
                    if(!ssActive && ssDelay && (now - ssLastActivity > ssDelay)) {
                        ssStart();
                    }
                }
              
                // Default idle sequence
                if(FPBUnitIsOn) {
                    if(ssActive && ssClock) {
                        ssUpdateClock();
                    } else {
                        if(!showIdle()) {
                            // If showIdle did nothing due to waiting,
                            // redraw once if a special signal was triggered
                            if(sid.specialTrigger()) {
                                sid.show();
                            }
                        }
                    }
                }
            }

        }
        
    } else if(saActive) {

        // Disable SA when entering night mode
        if(sidNM != oldSidNM) {
            if(sidNM) {
                span_stop();
            }
            oldSidNM = sidNM;
        }

    }

    // Follow TCD night mode
    if(useNM && (tcdNM != nmOld)) {
        if(tcdNM) {
            // NM on: Set Screen Saver timeout to 10 seconds
            ssDelay = 10 * 1000;
            sidNM = true;
        } else {
            // NM off: End Screen Saver; reset timeout to old value
            ssEnd();  // Doesn't do anything if fake power is off
            ssDelay = ssOrigDelay;
            sidNM = false;
        }
        nmOld = tcdNM;
    }

    now = millis();

    // If network is interrupted, return to stand-alone
    if(useBTTFN) {
        if( !bttfnDataNotEnabled &&
            ((lastBTTFNpacket && (now - lastBTTFNpacket > 30*1000)) ||
             (!BTTFNBootTO && !lastBTTFNpacket && (now - powerupMillis > 60*1000))) ) {
            tcdNM = false;
            tcdFPO = false;
            remoteAllowed = remMode = remHoldKey = false;
            tcdSpeed = -1;
            lastBTTFNpacket = 0;
            BTTFNstartPolling = millis();
            BTTFNstopGrowInt = false;
            BTTFNBootTO = true;
            pdsNow = 0;
        }
    }

    if(!TTrunning) {
        if(brichgnow && (now - brichgnow > 10000)) {
            // Save brightness 10 seconds after last change
            brichgnow = 0;
            saveBrightness();
        } else if(ipachgnow && (now - ipachgnow > 10000)) {
            // Save idle pattern 10 seconds after last change
            ipachgnow = 0;
            saveIdlePat();
        } else if(irlchgnow && (now - irlchgnow > 10000)) {
            // Save irlock 10 seconds after last change
            irlchgnow = 0;
            saveIRLock();
        } else if(bmdchgnow && (now - bmdchgnow > 10000)) {
            // Save boot mode 10 seconds after last change
            bmdchgnow = 0;
            saveBootMode();
        } else if(sachgnow && (now - sachgnow > 10000)) {
            sachgnow = 0;
            saveSASettings();
        } else if(strchgnow && (now - strchgnow > 10000)) {
            strchgnow = 0;
            saveStrict();
        }
    }

    if(pdsNow) {
        pdsNow = 0;
        if(!TTrunning && FPBUnitIsOn && !IRLearning) {
            if(pdsSeg[0]) {
                bool saa;
                if((saa = saActive)) {
                    span_stop();
                }
                if(!siActive && !snActive) {
                    ssEnd();
                    showDialogSegments(pdsSeg);
                }
                if(saa) {
                    span_start();
                }
            }
        }
    }
}

void flushDelayedSave()
{
    if(brichgnow) {
        brichgnow = 0;
        saveBrightness();
    }

    if(ipachgnow) {
        ipachgnow = 0;
        saveIdlePat();
    }

    if(irlchgnow) {
        irlchgnow = 0;
        saveIRLock();
    }

    if(bmdchgnow) {
        bmdchgnow = 0;
        saveBootMode();
    }

    if(sachgnow) {
        sachgnow = 0;
        saveSASettings();
    }
    
    if(strchgnow) {
        strchgnow = 0;
        saveStrict();
    }
}

static void showBaseLine(int variation, uint16_t flags)
{
    static const int mods[21][10] = {
        { 130, 90, 10,  80,  10, 110, 100,  15, 120,  90 }, // g 0
        { 130, 90, 10,  80,  10, 110, 100,  15, 100,  90 }, // g 1
        { 130, 90, 20,  80,  15, 110, 100,  15, 120, 100 }, // g 2
        { 110,100, 70,  80,  30,  50, 100,  15, 100, 110 }, // g 3
        { 110,110, 40,  90,  30,  50, 100,  15,  80, 100 }, // g 4
        { 110,110, 30, 120,  30,  50, 110,  15,  50, 100 }, // g 5
        { 100,100, 20, 120,  10,  50, 110,  20,  40, 110 }, // g 6
        { 110,120, 15, 110,  20,  40, 110,  18,  40, 100 }, // g 7
        { 100,100, 15, 110,  20,  50, 100,  15,  50,  90 }, // g 8
        {  90,110,  0, 100,  20,  50, 100,  15,  60, 100 }, // g 9
        {  90,100, 10, 100,  10,  60,  90,  15,  40, 100 }, // g 10
        {  90,100, 10, 100,  10,  90,  90,  15, 110, 100 }, // g 11
        {  90, 90, 20,  90,  15, 100, 100,  50, 100,  90 }, // g 12
        {  90, 90, 20,  90,  15, 100, 100,  50, 100,  90 }, // y 13
        {  90, 80, 10,  80,  15,  90,  80,  50, 100,  80 }, // y 14
        {  90, 80, 10,  80,  15,  90,  80,  50, 100,  80 }, // y 15
        {  90, 80, 10,  80,  15,  90,  80,  50, 100,  80 }, // y 16
        {  90, 70, 20,  70,  15,  70,  70,  40, 100,  70 }, // y 17
        {  90, 70, 20,  70,  15,  70,  70,  40,  90,  70 }, // y 18
        {  90, 60, 25,  60,  15,  80,  60,  40,  90,  60 }, // r 19
        {  90, 90, 70, 100,  90, 110,  90,  60,  95,  80 }  // extra for TT
    };
    static const uint8_t maxTTHeight[10] = {
        19, 19, 12, 19, 19, 18, 19,  9, 19, 16
    };

    int bh, a = sidBaseLine, b;
    int vc = (flags & SBLF_ISTT) ? 0 : variation / 2;

    if(!(flags & SBLF_NOBL)) {
          
        if(a < 0) a = 0;
        if(a > 19) a = 19;

        b = (flags & SBLF_ISTT) ? 20 : a;
    
        if(flags & SBLF_REPEAT) {
            // (Never set in strict mode)
            for(int i = 0; i < 10; i++) {
                sid.drawBar(i, 0, oldIdleHeight[i]);
            }
        } else {
            if(!(flags & SBLF_STRICT)) {
                for(int i = 0; i < 10; i++) {
                    bh = a * (mods[b][i] + ((int)(esp_random() % variation)-vc)) / 100;
                    if(bh < 0) bh = 0;
                    if(bh > 19) bh = 19;
                    if((flags & SBLF_LM) && bh < 9) {
                        bh = 9 + (int)(esp_random() % 4);
                    }
                    if(!(flags & SBLF_ISTT) && abs(bh - oldIdleHeight[i]) > 5) {
                        bh = (oldIdleHeight[i] + bh) / 2;
                    }
                    if(flags & SBLF_ISTT) {
                        if(bh > maxTTHeight[i] || (!(flags & SBLF_ANIM))) bh = maxTTHeight[i];
                    }
                    sid.drawBar(i, 0, bh);
                    oldIdleHeight[i] = bh;
                }
            } else {
                for(int i = 0; i < 10; i++) {
                    bh = ttledseqfull[strictBaseLine][i];
                    if(flags & SBLF_ISTT) {
                        if(bh > maxTTHeight[i] + 1 || (!(flags & SBLF_ANIM))) bh = maxTTHeight[i] + 1;
                    }
                    sid.drawBarWithHeight(i, bh);
                    if(bh > 0) bh--;
                    oldIdleHeight[i] = bh;
                }
            }
        }
    
        if(flags & SBLF_ISTT) {
            if(flags & SBLF_ANIM) {
                if(TTClrBarInc && !(flags & SBLF_LMTT)) {
                    sid.clearBar(TTClrBar);
                    TTClrBar += TTClrBarInc;
                    if(TTClrBar >= 10) {
                        TTClrBar = 9;
                        TTClrBarInc = -1;
                    }
                    if(TTClrBar < 0 && TTClrBarInc < 0) {
                        TTClrBarInc = 1;
                        TTClrBar = 0;
                        TTBarCnt++;
                        if(TTBarCnt > 0) TTBri = true;
                    }
                }
                if(TTBri || (flags & SBLF_LMTT)) {
                    int temp1 = sid.getBrightness(), temp2 = 3;
                    if(temp1 >= 4) temp1 -= 2;
                    else { temp1 = 2; temp2 = 0; }
                    sid.setBrightnessDirect((esp_random() % temp1) + temp2);
                }
            }
            if(flags & SBLF_LMTT) {
                if(LMTT[TTLMIdx]) {
                    sid.drawLetterMask(LMTT[TTLMIdx], 1, 11);
                }
            }
        } 

    }

    if(!(flags & SBLF_SKIPSHOW)) {
        sid.show();
    }

    #ifdef SID_DBG
    //Serial.printf("baseline %d, strict %d\n", sidBaseLine, strictBaseLine);
    #endif
}

static bool showIdle(bool freezeBaseLine)
{
    unsigned long now = millis();
    int oldBaseLine = sidBaseLine;
    int oldSBaseLine = strictBaseLine;
    int variation = 20;
    uint16_t sblFlags = 0;

    idleDelay2 = 800 + ((int)(esp_random() % 200) - 100);

    // Speed only overrules patterns 0-3, not the others
    if((idleMode <= SID_IDLE_3) && useTCDS && (tcdSpeed >= 0)) {

        if(!bttfnTCDSeqCnt) {
            bttfnSIDPollInt = BTTFN_POLL_INT_FAST;
        }

        usingTCDS = true;
       
        if(!strictMode) {
            if(now - lastChange < 500)
                return false;

            if(!freezeBaseLine) {
                sidBaseLine = (max(10, (int)tcdSpeed) * 20 / 88) - 1;
                if(sidBaseLine > 19) sidBaseLine = 19;
                if(abs(oldBaseLine - sidBaseLine) > 3) {
                    sidBaseLine = (sidBaseLine + oldBaseLine) / 2;
                }
            }
            
        } else {
          
            if((tcdSpeed == prevTCDSpeed) && (now - lastChange < 500))
                return false;
            
            if(!freezeBaseLine) {
                strictBaseLine = tcdSpeed * 100 / (88 * 100 / (TT_SQF_LN - 1));
                if(tcdSpeed == prevTCDSpeed) {
                    if(strictBaseLine < 5) {
                        strictBaseLine += (esp_random() % 5);
                    } else if(strictBaseLine > TT_SQF_LN - 4) {
                        // no modify
                    } else {
                        strictBaseLine += (((esp_random() % 5)) - 2);
                    }
                    if(strictBaseLine < 0) strictBaseLine = 0;
                    if(strictBaseLine > TT_SQF_LN-2) strictBaseLine = TT_SQF_LN-2;
                }
                if(strictBaseLine > TT_SQF_LN-1) strictBaseLine = TT_SQF_LN-1;
                if(abs(oldSBaseLine - strictBaseLine) > 3) {
                    strictBaseLine = (strictBaseLine + oldSBaseLine) / 2;
                }
            }
            sblFlags |= SBLF_STRICT;

        }
        
        lastChange = now;
        prevTCDSpeed = tcdSpeed;

    } else if(idleMode == SID_IDLE_BL) {     // "backlot mode"

        if(now - lastChange < idleDelay)
            return false;
          
        lastChange = now;

        idleDelay = 90;

        for(int i = 0; i < 10; i++) {
            sid.drawBarWithHeight(i, idle5[id5idx][i]);
            oldIdleHeight[i] = idle5[id5idx][i];
        }
        id5idx++;
        if(id5idx >= ID5_STEPS) id5idx = 0;

        sidBaseLine = strictBaseLine = 0;
        sblFlags |= SBLF_NOBL;

    } else {
        
        if(now - lastChange < idleDelay)
            return false;
          
        lastChange = now;

        if(strictMode) {
            if(idleMode != SID_IDLE_IDC) {
                sblFlags |= SBLF_STRICT;
            }
        }

        switch(idleMode) {
        case SID_IDLE_1:     // higher peaks, tempo as 0
            idleDelay = 800 + ((int)(esp_random() % 200) - 100);
            if(!strictMode) {
                if(!freezeBaseLine) {
                    if(sidBaseLine > 16) {
                        sidBaseLine -= (((esp_random() % 3)) + 1);
                    } else if(sidBaseLine > 12) {
                        sidBaseLine -= (((esp_random() % 3)) + 1);
                    } else if(sidBaseLine < 3) {
                        sidBaseLine += (((esp_random() % 3)) + 2);
                    } else {
                        sidBaseLine += (((esp_random() % 5)) - 1);
                    }
                    variation = 40;
                }
            } else {
                if(!freezeBaseLine) {
                    if(strictBaseLine > 40) {
                        strictBaseLine -= (((esp_random() % 5)) + 1);
                        blWayup = false;
                    } else if(strictBaseLine < 10) {
                        strictBaseLine += (((esp_random() % 5)) + 2);
                        blWayup = true;
                    } else {
                        strictBaseLine += (((esp_random() % 7)) - (blWayup ? 2 : 4));
                    }
                } else {
                    if((esp_random() % 5) >= 2) {
                        strictBaseLine ^= 0x01;   // toggle bit 0, nothing more
                    }
                }
            }
            break;
        case SID_IDLE_2:       // Same as 0, but faster
            idleDelay = 300 + ((int)(esp_random() % 200) - 100);
            if(!strictMode) {
                if(!freezeBaseLine) {
                    if(sidBaseLine > 14) {
                        sidBaseLine -= (((esp_random() % 3)) + 1);
                    } else if(sidBaseLine > 8) {
                        sidBaseLine -= (((esp_random() % 5)) + 1);
                    } else if(sidBaseLine < 3) {
                        sidBaseLine += (((esp_random() % 3)) + 2);
                    } else {
                        sidBaseLine += (((esp_random() % 4)) - 1);
                    }
                }
            } else {
                if(!freezeBaseLine) {
                    if(strictBaseLine > 30) {
                        strictBaseLine -= (((esp_random() % 3)) + 1);
                        blWayup = false;
                    } else if(strictBaseLine < 10) {
                        strictBaseLine += (((esp_random() % 3)) + 2);
                        blWayup = true;
                    } else {
                        strictBaseLine += (((esp_random() % 7)) - (blWayup ? 2 : 4));
                    }
                } else {
                    if((esp_random() % 5) >= 2) {
                        strictBaseLine ^= 0x01;   // toggle bit 0, nothing more
                    }
                }
            }
            break;
        case SID_IDLE_3:     // higher peaks, faster
            idleDelay = 300 + ((int)(esp_random() % 200) - 100);
            if(!strictMode) {
                if(!freezeBaseLine) {
                    if(sidBaseLine > 16) {
                        sidBaseLine -= (((esp_random() % 3)) + 1);
                    } else if(sidBaseLine > 12) {
                        sidBaseLine -= (((esp_random() % 3)) + 1);
                    } else if(sidBaseLine < 3) {
                        sidBaseLine += (((esp_random() % 3)) + 2);
                    } else {
                        sidBaseLine += (((esp_random() % 5)) - 1);
                    }
                    variation = 40;
                }
            } else {
                if(!freezeBaseLine) {
                    if(strictBaseLine > 40) {
                        strictBaseLine -= (((esp_random() % 5)) + 1);
                        blWayup = false;
                    } else if(strictBaseLine < 10) {
                        strictBaseLine += (((esp_random() % 5)) + 2);
                        blWayup = true;
                    } else {
                        strictBaseLine += (((esp_random() % 7)) - (blWayup ? 2 : 4));
                    }
                } else {
                    if((esp_random() % 5) >= 2) {
                        strictBaseLine ^= 0x01;   // toggle bit 0, nothing more
                    }
                }
            }
            break;
        case SID_IDLE_IDC:   // with masked text & "identity crisis" tt seq
            idleDelay = 80;
            sblFlags |= (SBLF_LM|SBLF_SKIPSHOW);
            if(now - lastChange2 < idleDelay2) {
                sblFlags |= SBLF_REPEAT;
            } else {
                if(!freezeBaseLine) {
                    if(sidBaseLine > 18) {
                        sidBaseLine -= (((esp_random() % 3)) + 1);
                    } else if(sidBaseLine < 3) {
                        sidBaseLine += (((esp_random() % 3)) + 2);
                    } else {
                        sidBaseLine += (((esp_random() % 5)) - 1);
                    }
                    variation = 40;
                }
                lastChange2 = now;
                idleDelay2 = 800 + ((int)(esp_random() % 200) - 100);
            }
            break;
        default:
            idleDelay = 800 + ((int)(esp_random() % 200) - 100);
            if(!strictMode) {
                if(!freezeBaseLine) {
                    if(sidBaseLine > 14) {
                        sidBaseLine -= (((esp_random() % 3)) + 1);
                    } else if(sidBaseLine > 8) {
                        sidBaseLine -= (((esp_random() % 5)) + 1);
                    } else if(sidBaseLine < 3) {
                        sidBaseLine += (((esp_random() % 3)) + 2);
                    } else {
                        sidBaseLine += (((esp_random() % 4)) - 1);
                    }
                }
            } else {
                if(!freezeBaseLine) {
                    if(strictBaseLine > 30) {
                        strictBaseLine -= (((esp_random() % 3)) + 1);
                        blWayup = false;
                    } else if(strictBaseLine < 10) {
                        strictBaseLine += (((esp_random() % 3)) + 2);
                        blWayup = true;
                    } else {
                        strictBaseLine += (((esp_random() % 7)) - (blWayup ? 2 : 4));
                    }
                } else {
                    if((esp_random() % 5) >= 2) {
                        strictBaseLine ^= 0x01;   // toggle bit 0, nothing more
                    }
                }
            }
            break;
        }
        
        if(!freezeBaseLine) {
            if(usingTCDS) {
                // Smoothen
                if(!(sblFlags & SBLF_STRICT)) {
                    if(abs(oldBaseLine - sidBaseLine) > 3) {
                        sidBaseLine = (sidBaseLine + oldBaseLine) / 2;
                    }
                } else {
                    if(abs(oldSBaseLine - strictBaseLine) > 7) {
                        strictBaseLine = (strictBaseLine + oldSBaseLine) / 2;
                    }
                }
                usingTCDS = false;
            }
        }
    }

    if(sidBaseLine < 0) sidBaseLine = 0;
    else if(sidBaseLine > 19) sidBaseLine = 19;
    if(strictBaseLine < 0) strictBaseLine = 0;
    else if(strictBaseLine > TT_SQF_LN-1) strictBaseLine = TT_SQF_LN-1;
    
    showBaseLine(variation, sblFlags);

    if(sblFlags & SBLF_LM) {
        switch(LMState) {
        case 0:
            if(!LM[LMIdx]) LMIdx = 0;
            LMAdvNow = millis();
            LMDelay = (LM[LMIdx] == '.') ? 400 : 1000;
            LMState++;
            LMY = 11;
            break;
        case 1:
        case 2:
            sid.drawLetterMask(LM[LMIdx], 1, LMY);
            if(millis() - LMAdvNow > LMDelay) {
                LMAdvNow = millis();
                if(LMState == 1) {
                    LMState++;
                    LMDelay = 50;
                } else {
                    LMY--;
                    if(LM[LMIdx] == ' ' || LMY < -8) {
                        LMState = 0;
                        LMIdx++;
                    }
                }
            }
            break;
        }
    }

    if(sblFlags & SBLF_SKIPSHOW) {
        sid.show();
    }

    return true;
}

/*
 * Time travel
 * 
 */

static void timeTravel(bool TCDtriggered, uint16_t P0Dur, uint16_t P1Dur)
{
    if(TTrunning || IRLearning)
        return;

    bool initScreen = siActive || snActive;

    siddly_stop();
    snake_stop();

    flushDelayedSave();

    setTTOUT(LOW);

    if(initScreen) {
        lastChange = 0;
        showIdle();
    }
        
    TTrunning = true;
    TTstart = TTfUpdNow = millis();
    TTP0 = true;   // phase 0
    TTP1 = TTP2 = false;
    TTSAStopped = false;
    TTsbFlags = skipTTAnim ? 0 : SBLF_ANIM;
    TTLMIdx = 0;

    // P1Dur, even if coming from TCD, is not used for timing, 
    // but only to calculate steps and for a max timeout
    if(!P1Dur) {
        P1Dur = TCDtriggered ? P1_DUR_TCD : P1_DUR;
    }
    P1_maxtimeout = P1Dur + 3000;
    
    #ifdef SID_DBG
    Serial.printf("TT: baseLine %d, entry %d\n", sidBaseLine, seqEntry[sidBaseLine]);
    #endif

    if(saActive) {
        TTcnt = TT_AMP_STEPS;
    } else if(usingTCDS) {
        if(strictMode) TTsbFlags |= SBLF_STRICT;
        if(TTsbFlags & SBLF_STRICT) {
            TTcnt = TT_SQF_LN - strictBaseLine;
        } else {
            TTcnt = TT_SQ_LN - seqEntry[sidBaseLine];
        }
    } else {
        if(idleMode == SID_IDLE_BL) TTsbFlags |= SBLF_BLMD;
        if(idleMode == SID_IDLE_IDC) {
            TTsbFlags |= SBLF_LMTT;
        } else if(strictMode) {
            TTsbFlags |= SBLF_STRICT;   // yes, even when idleMode == SID_IDLE_BL
        }
        if(TTsbFlags & SBLF_STRICT) {
            TTcnt = TT_SQF_LN - strictBaseLine;
        } else {
            TTcnt = TT_SQ_LN - seqEntry[sidBaseLine];
        }
    }
    TTsidBaseLineIdx = sidBaseLine;
    
    if((extTT = TCDtriggered)) {    
        // TCD-triggered TT (BTTFN, MQTT-pub, GPIO) (synced with TCD)
        P0duration = P0Dur;
        #ifdef SID_DBG
        Serial.printf("P0 duration is %d\n", P0duration);
        #endif
        if(TTcnt > 0) {
            if(P0duration > 2500) {
                TTFDelay = P0duration - 2500;
            } else {
                TTFDelay = 0;
            }
            TTFInt = (P0duration - TTFDelay) / (TTcnt + 1);
            if(TTFInt > 0 && TTFInt < 65) {
                if((TTcnt + 1) * 65 <= P0duration) {
                    TTFInt = 65;
                    TTFDelay = P0duration - (TTFInt * (TTcnt + 1));
                }
            }
        } else {
            TTFInt = 0;
            TTFDelay = 0;
        }
    } else {              
        // button/IR/MQTT-cmd triggered TT (stand-alone)
        TTFDelay = 2500;
        if(TTcnt > 0) {
            TTFInt = (P0_DUR - TTFDelay) / (TTcnt + 1);
            if(TTFInt > 0 && TTFInt < 65) {
                if((TTcnt + 1) * 65 <= P0_DUR) {
                    TTFInt = 65;
                    TTFDelay = P0_DUR - (TTFInt * (TTcnt + 1));
                }
            }
        } else {
            TTFInt = 0;
        }
    }
    
    #ifdef SID_DBG
    Serial.printf("TTFDelay %d  TTFInt %d  TTcnt %d\n", TTFDelay, TTFInt, TTcnt);
    #endif
}

static void global_timetravel()
{
    if(TTrunning || IRLearning) return;

    if(!bttfnTT || !bttfn_trigger_tt()) {
        timeTravel(false);
    }
}

static void play_startup()
{
    static const uint8_t q[10] = {
        27, 26, 20, 27, 20, 25, 28, 20, 25, 28
    };
    static const uint8_t qs[10] = {
        24, 20, 20, 28, 20, 20, 20, 20, 20, 20
    };
    static const uint8_t q4[10] = {
        20, 20, 20, 20, 20, 27, 27, 27, 27, 27
    };
    uint8_t w[10];
    uint8_t oldBri = sid.getBrightness();

    if(!evalBool(settings.playStartup))
        return;

    blockScan++;
    // Not long enough to justify sidBusy

    sid.clearBuf();
    sid.clearDisplayDirect();

    sid.setBrightnessDirect(0);

    // Growing line
    for(int i = 0; i < 5; i++) {
        sid.drawDot(4 - i, 10);
        sid.drawDot(5 + i, 10);
        sid.show();
        if(oldBri >= (i + 1) * 2) sid.setBrightnessDirect((i + 1) * 2);
        mydelay(20 - (i*2), false);
    }

    if(oldBri >= 12) sid.setBrightnessDirect(12);
    
    mydelay(50, false);
    
    sid.setBrightness(255);

    // Fill from center
    for(int i = 0; i < 10; i++) {
        for(int j = 0; j < 10; j++) {
            sid.drawBar(j, 10 - i, 10 + i);
        }
        sid.show();
        mydelay(30 - (i*2), false);
    }
    
    for(int i = 0; i < 10; i++) {
        oldIdleHeight[i] = 0;
    }
    
    // Shrink like idle pattern
    if(idleMode == SID_IDLE_BL) {
        memcpy(w, q4, sizeof(w));
    } else if(strictMode && idleMode != SID_IDLE_IDC) {
        memcpy(w, qs, sizeof(w));
    } else {
        memcpy(w, q, sizeof(w));
    }
    for(int i = 0; i < 28/2; i++) {
        for(int j = 0; j < 10; j++) {
            sid.drawBarWithHeight(j, w[j]);
            if(w[j] >= 2) w[j] -= 2;
        }
        sid.show();
        mydelay(30 + (i*5), false);
    }

    blockScan--;
}

static void show_ts()
{
    #define LOBRI 3
    #define HIBRI 15
    static const uint16_t ts_ct[7] { 
        060, 0x078, 1023, 0x34b, 01513, 843, 0x34b
    };
    static const uint16_t ts[4][15] = {
      { 1023, 8, 8, 8, 16, 16, 8, 8, 16, 32, 16, 16, 32, 64, 32 },
      { 1023, 80, 32, 64, 64, 32, 16, 16, 32, 64, 48, 8, 16, 32, 32 },
      { 1023, 392, 112, 16, 8, 16, 8, 8, 4, 8, 16, 32, 32, 16, 16 },
      { 1023, 1023, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
    };
    static const uint8_t tss[][2] = {
      { 0, 200 },  { 0,  50 },  { 1,  35 }, { 0, 100 },  { 1,  20 },
      { 0,  30 },  { 1,  30 },  { 0,  80 }, { 1,  20 },  { 0,  10 },
      { 1,  40 },  { 0, 100 },  { 2, 250 }, { 0,  50 },  { 2, 250 },
      { 0, 250 },  { 3,   0 },  { 0, 200 }, { 0,   0 }
    };
    uint8_t pf[10 * 20];
    const uint16_t *tsp;
    unsigned long now;
    int i = 0, mn;
    uint8_t bri;
    bool x;
    
    blockScan++;
    sidBusy++;

    if(TCDhasTS) {
        bttfn_send_command(BTTFN_REMCMD_PS, 1, (uint8_t)(BTTFN_TS_SG & 0xff), (uint8_t)(BTTFN_TS_SG >> 8));
    }

    memset((void *)pf, 0, (10*20));
    for(int j = 13; j < 20; j++) {
        for(int k = 0, l = j * 10; k < 10; k++) {
            pf[l + (9-k)] = (ts_ct[j - 13] >> k) & 1;
        }
    }
    sid.drawFieldAndShow((uint8_t *)pf);
    sid.setBrightnessDirect(LOBRI);

    while(tss[i][0] || tss[i][1]) {
        switch(tss[i][0]) {
        case 1:
        case 2:
            now = millis();
            x = true;
            do {
                if(x) {
                    uint16_t t;
                    tsp = (tss[i][0] == 2) ? &ts[esp_random() % 3][0] : &ts[3][0];
                    for(int j = 0; j < 15; j++) {
                        t = (j >= 13) ? ts_ct[j - 13] : 0; 
                        for(int k = 0, l = j * 10; k < 10; k++) {
                            pf[l + (9-k)] = ((tsp[j] | t) >> k) & 1;
                        }
                    }
                    bri = HIBRI;
                    mn = 10;
                } else {
                    memset((void *)pf, 0, (10*15));
                    for(int j = 13; j < 15; j++) {
                        for(int k = 0, l = j * 10; k < 10; k++) {
                            pf[l + (9-k)] = (ts_ct[j - 13] >> k) & 1;
                        }
                    }
                    bri = LOBRI;
                    mn = 30;
                }
                x = !x;
                sid.drawFieldAndShow((uint8_t *)pf);
                sid.setBrightnessDirect(bri);
                mydelay(mn + (esp_random() % 6) * 10, false);
            } while(!x || (millis() - now < tss[i][1] * 10));
            break;
        case 3:
            for(int i = LOBRI; i >= 0 ; i--) {
                sid.setBrightnessDirect(i);
                mydelay(20, false);
            }
            sid.clearDisplayDirect();
            break;
        default:
            mydelay(tss[i][1] * 10, false);
            break;
        }

        i++;
    }

    sid.setBrightness(255);
    
    blockScan--;
    sidBusy--;

    ir_remote.loop();

    #undef LOBRI
    #undef HIBRI
}

void setIdleMode(int idleNo)
{
    uint16_t temp = idleMode;
    
    idleMode = idleNo;
    if(temp != idleMode) {
        if(idleMode == SID_IDLE_IDC) {
            LMState = LMIdx = 0;
            setIp5Unl();
        } else if(idleMode == SID_IDLE_BL) {
            id5idx = 0;
        }
    }
    ipachgnow = millisNonZero();
    storeIdlePat();
}

static void chgStrict()
{
    storeStrict();
    strchgnow = millisNonZero();
    updateConfigPortalStrictValue();
}

static void toggleStrictMode()
{
    strictMode = !strictMode;
    chgStrict();
}

void enableStrictMode()
{
    strictMode = true;
    chgStrict();
}

void disableStrictMode()
{
    strictMode = false;
    chgStrict();
}

static void chgSASettings()
{
    storeSASettings();
    sachgnow = millisNonZero();
    updateConfigPortalSAValues();
}

static void togglePeaks()
{
    doPeaks = !doPeaks;
    chgSASettings();
}

void enablePeaks()
{
    doPeaks = true;
    chgSASettings();
}

void disablePeaks()
{
    doPeaks = false;
    chgSASettings();
}

static void toggleMirror()
{
    doMirror = !doMirror;
    chgSASettings();
}

void enableMirror()
{
    doMirror = true;
    chgSASettings();
}

void disableMirror()
{
    doMirror = false;
    chgSASettings();
}

static void changeBootMode(uint8_t bM)
{
    storeBootMode(bM);
    bmdchgnow = millisNonZero();
}

/*
 * IR remote input handling
 */

static void startIRfeedback()
{
    digitalWrite(IRFeedBackPin, HIGH);
    irFeedBackDur = IR_FEEDBACK_DUR;
    irErrFeedBack = false;
}

static void endIRfeedback()
{
    digitalWrite(IRFeedBackPin, LOW);
}

static void startIRErrFeedback()
{
    startIRfeedback();
    irErrFeedBack = true;
    irErrFeedBackNow = millis();
    irErrFBState = 0;
    irFeedBack = false;
}

static void backupIR()
{
    for(int i = 0; i < NUM_IR_KEYS; i++) {
        backupIRcodes[i] = remote_codes[i][REM_KEYS_LEARNED];
    }
}

static void restoreIRbackup()
{
    for(int i = 0; i < NUM_IR_KEYS; i++) {
        remote_codes[i][REM_KEYS_LEARNED] = backupIRcodes[i];
    }
}

static void startIRLearn()
{
    IRLearning = true;
    IRLearnIndex = IRLearnCount = 0;
    IRLearnNow = IRFBLearnNow = millis();
    IRLearnBlink = false;
    backupIR();
    sid.specialSig(SID_SS_IRL1);
    showChar(IRLearnKeys[IRLearnIndex]);
    ir_remote.loop();     // Ignore IR received in the meantime
}

static void endIRLearn(bool restore)
{
    IRLearning = false;
    sid.specialSig(SID_SS_STOP);
    endIRfeedback();
    if(restore) {
        restoreIRbackup();
    }
    ir_remote.loop();     // Ignore IR received in the meantime
}

static void handleIRinput()
{
    uint32_t myHash = ir_remote.readHash();
    uint16_t i, j;
    bool done = false;

    #ifdef SID_DBG
    Serial.printf("handleIRinput: Received IR code 0x%x\n", myHash);
    #endif

    if(IRLearning) {
        endIRfeedback();
        if(!IRLearnCount++) {
            remote_codes[IRLearnIndex][REM_KEYS_LEARNED] = myHash;
        } else if(remote_codes[IRLearnIndex][REM_KEYS_LEARNED] == myHash) {
            IRLearnIndex++;
            IRLearnCount = 0;
            if(IRLearnIndex == NUM_IR_KEYS) {
                saveIRKeys();
                fadeOutChar();
                sid.specialSig(SID_SS_STOP);
                showWordSequence("DONE", 2);
                endIRLearn(false);
            }
        } else {
            fadeOutChar();
            sid.specialSig(SID_SS_STOP);
            showWordSequence("ERROR", 2);
            endIRLearn(true);
        }
        if(IRLearning) {
            fadeOutChar();
            sid.specialSig(SID_SS_IRL1+IRLearnCount);
            showChar(IRLearnKeys[IRLearnIndex]);
            IRLearnNow = millis();
        }
        return;
    }

    for(i = 0; i < NUM_IR_KEYS; i++) {
        for(j = 0; j < maxIRctrls; j++) {
            if(remote_codes[i][j] == myHash) {
                #ifdef SID_DBG
                Serial.printf("handleIRinput: key %d\n", i);
                #endif
                handleIRKey(i);
                done = true;
                break;
            }
        }
        if(done) break;
    }
}

static void clearInpBuf()
{
    inputIndex = 0;
    inputBuffer[0] = 0;
    inputRecord = false;
}

static void recordKey(int key)
{
    if(inputIndex < INPUTLEN_MAX) {
        inputBuffer[inputIndex++] = key + '0';
        inputBuffer[inputIndex] = 0;
    }
}

/*
static void doKey1()
{
}
static void doKey2()
{
}
static void doKey3()
{
}
static void doKey4()
{
}
static void doKey5()
{
}
static void doKey6()
{
}
static void doKey7()
{
}
static void doKey8()
{
}
static void doKey9()
{
}
*/

static void handleIRKey(int key)
{
    int doInpReaction = 0;
    bool tempIRShowPosFBDisplay = irShowPosFBDisplay;
    bool tempIRShowCmdFBDisplay = irShowCmdFBDisplay;
    unsigned long now = millisNonZero();

    if(ssActive) {
        if(!irLocked || key == 11) {
            ssEnd();
            return;
        }
    }

    if(!irLocked) {
        ssRestartTimer();

        startIRfeedback();
        irFeedBack = true;
        irFeedBackNow = now;
    }
    lastKeyPressed = now;
    
    // If we are in "recording" mode, just record and bail
    if(inputRecord && key >= 0 && key <= 9) {
        recordKey(key);
        if(!irLocked && tempIRShowCmdFBDisplay) {
            if(!TTrunning && !siActive && !snActive) {
                uint8_t t = strlen(inputBuffer);
                if(t > 10) t = 10;
                sid.specialSig(SID_SS_CMDSTRT+t);
            }
        }
        return;
    } else if(remMode) {
        // Remote mode for TCD keypad: (Must not be started while irlocked - user wouldn't be able to unlock IR)
        if(key == 11) {   // # quits
            remMode = remHoldKey = false;
            clearInpBuf();    // Relevant if initiated by TCD (6096)
            bttfn_send_command(BTTFN_REMCMD_KP_BYE, 0, 0);
            sid.specialSig(SID_SS_REMEND);
            irFeedBackDur = 1000;
        } else if(key == 10) {   // * means the following key is "held" on TCD keypad
            remHoldKey = true;
        } else {
            uint8_t rkey = (key >= 0 && key <= 9) ? key + '0' : ((key == 16) ? 'E' : 0);
            if(rkey) {
                bttfn_send_command(BTTFN_REMCMD_KP_KEY, rkey, remHoldKey ? BTTFN_KP_KS_HOLD : BTTFN_KP_KS_PRESSED);
            }
            remHoldKey = false;
        }
        return;
    }
    
    switch(key) {
    case 0:                           // 0: time travel    si: fall down   sn: -
        if(irLocked) return;
        if(siActive) {
            si_fallDown();
        } else if (snActive) {
            // Nothing
        } else {
            global_timetravel();
        }
        break;
    case 1:                           // 1: si/sn: new game (restart)
        if(irLocked) return;
        if(siActive) {
            si_newGame();
        } else if(snActive) {
            sn_newGame();
        }
        break;
    case 2:                           // 2:
        if(irLocked) return;
        break;
    case 3:                           // 3: 
        if(irLocked) return;
        break;
    case 4:                           // 4:
        if(irLocked) return;
        break;
    case 5:                           // 5: si/sn: pause game (toggle)
        if(irLocked) return;
        if(siActive) {
            si_pause();
        } else if(snActive) {
            sn_pause();
        }
        break;
    case 6:                           // 6:
        if(irLocked) return;
        break;
    case 7:                           // 7: 
        if(irLocked) return;
        break;
    case 8:                           // 8:
        if(irLocked) return;
        break;
    case 9:                           // 9: send REFILL     si/sn: quit
        if(irLocked) return;
        if(siActive) {
            siddly_stop(); 
        } else if(snActive) {
            snake_stop(); 
        } else {
            bttfn_send_command(BTTFN_REMCMD_DGREFILL, 0, 0);
        }
        break;
    case 10:                          // * - start code input
        clearInpBuf();
        inputRecord = true;
        if(!irLocked && tempIRShowCmdFBDisplay) {
            if(!TTrunning && !siActive && !snActive) {
                sid.specialSig(SID_SS_CMDSTRT);
            }
        }
        break;
    case 11:                          // # - abort code input
        clearInpBuf();
        if(!irLocked) {
            if(tempIRShowCmdFBDisplay) {
                sid.specialSig(SID_SS_STOP);
            }
            if(!TTrunning && !siActive && !snActive && !saActive) {
                if((lastIRkey == key) && lastIRnow && (lastKeyPressed - lastIRnow < 3000)) {
                    if(++hashCnt > 2) hashTri = 1;
                } else {
                    hashCnt = 1;
                }
            }
        }
        break;
    case 12:                          // arrow up: inc brightness     si: rotate sn: move up
        if(irLocked) return;
        if(siActive) {
            si_rotate();
        } else if(snActive) {
            sn_moveUp();
        } else if(saActive) {
            // nothing
        } else {
            inc_bri();
            brichgnow = now;
            storeBrightness();
        }
        break;
    case 13:                          // arrow down: dec brightness  si/sn: move down
        if(irLocked) return;
        if(siActive) {
            si_moveDown();
        } else if(snActive) {
            sn_moveDown();
        } else if(saActive) {
            // nothing
        } else {
            dec_bri();
            brichgnow = now;
            storeBrightness();
        }
        break;
    case 14:                          // arrow left:                si/sn: move left
        if(irLocked) return;
        if(siActive) {
            si_moveLeft();
        } else if(snActive) {
            sn_moveLeft();
        } else {
            // NOTHING
        }
        break;
    case 15:                          // arrow right:               si/sn: move right
        if(irLocked) return;
        if(siActive) {
            si_moveRight();
        } else if(snActive) {
            sn_moveRight();
        } else {
            // NOTHING
        }
        break;
    case 16:                          // ENTER: Execute code command
        doInpReaction = execute(true, false);
        clearInpBuf();
        if(!doInpReaction) {
            if(!irLocked && tempIRShowPosFBDisplay) {
                sid.specialSig(SID_SS_STOP);
            }
        }
        break;
    default:
        if(!irLocked) {
            doInpReaction = -1;
        }
    }

    if(!irLocked && !TTrunning && !siActive && !snActive && !saActive) {
        lastIRkey = key;
        lastIRnow = lastKeyPressed;
    }

    if(doInpReaction < 0) {
        if(doInpReaction < -10 || TTrunning || siActive || snActive) {
            startIRErrFeedback();
        } else {
            sid.specialSig(SID_SS_IRBADINP);
        }
    } else if(doInpReaction) {
        irFeedBackDur = 1000;
        if(!TTrunning && !siActive && !snActive) {
            switch(doInpReaction) {
            case 2:
                sid.specialSig(SID_SS_REMSTART);
                break;
            default:
                tempIRShowPosFBDisplay |= irShowPosFBDisplay;
                if(tempIRShowPosFBDisplay) {
                    sid.specialSig(SID_SS_IROK);
                } else if(tempIRShowCmdFBDisplay) {
                    sid.specialSig(SID_SS_STOP);
                }
            }
        }
    }
}

static void handleRemoteCommand()
{
    uint32_t command = commandQueue[oCmdIdx];
    int      doInpReaction = 0;
    bool     injected = false;

    if(!command)
        return;

    commandQueue[oCmdIdx] = 0;
    oCmdIdx++;
    oCmdIdx &= 0x0f;

    if(command & 0x80000000) {
        injected = true;
        command &= ~0x80000000;
        // Allow user to use IR sequence or TCD code
        if(command >= 6000 && command <= 6999) {
            command -= 6000;
        } else if(command >= 6000000 && command <= 6999999) {
            command -= 6000000;
        }
        if(!command) return;
    }

    ssEnd();

    // Some translation
    if(command < 10) {
      
        // <10 are translated to direct-key-actions.
        // Right now, there are no direct-key actions suitable 
        // for BTTFN remote control.
        /*
        switch(command) {
        case 1:
            doKey1();
            break;
        case 2:
            doKey2();
            break;
        case 3:
            doKey3();
            break;
        case 4:
            doKey4();
            break;
        case 5:
            doKey5();
            break;
        case 6:
            doKey6();
            break;
        case 7:
            doKey7();
            break;
        case 8:
            doKey8();
            break;
        case 9:
            doKey9();
            break;
        }
        */

        doInpReaction = -1;
        
    } else {

        // Backup current IR input buffer
        memcpy(inputBackup, inputBuffer, sizeof(inputBuffer));
    
        sprintf(inputBuffer, "%d", command);

        doInpReaction = execute(false, injected);

        // Restore current IR input buffer
        memcpy(inputBuffer, inputBackup, sizeof(inputBuffer));

    }

    // Remote commands do not show generic positive IR feedback
    if(doInpReaction < 0) {
        if(doInpReaction < -10 || TTrunning || siActive || snActive) {
            startIRErrFeedback();
        } else {
            sid.specialSig(SID_SS_IRBADINP);
        }
    } else if(doInpReaction == 2) {
        if(!TTrunning && !siActive && !snActive) {
            sid.specialSig(SID_SS_REMSTART);
        }
    }
}

static int execute(bool isIR, bool injected)
{
    int  inputReaction = 0;
    bool isIRLocked = (isIR && !injected) ? irLocked : false;
    bool oldRestoreToFact = restoreToFact;
    int  cmd = atoi(inputBuffer);
    unsigned long now = millisNonZero();

    switch(strlen(inputBuffer)) {

    case 1:
        if(!isIRLocked) {
            inputReaction = -1;
        }
        break;

    case 2:
        if(cmd >= 10 && cmd <= 19) {            // *10-*15 idle pattern
            if(!isIRLocked) {
                if(cmd <= (10 + SID_MAX_IDLE_MODE)) {
                    setIdleMode(cmd - 10);
                    inputReaction = 1;
                } else {
                    inputReaction = -1;
                }
            }
        } else {
            switch(cmd) {
            case 20:                              // *20 idle mode
                if(!isIRLocked) {
                    if(!TTrunning) {
                        span_stop();
                        siddly_stop();
                        snake_stop();
                        changeBootMode(BOOTM_NORMAL);
                        inputReaction = 1;
                    } else inputReaction = -1;
                }
                break;
            case 21:                              // *21 sa mode
                if(!isIRLocked) {
                    if(!TTrunning) {
                        siddly_stop();
                        snake_stop();
                        span_start();
                        changeBootMode(BOOTM_SA);
                        inputReaction = 1;
                    } else inputReaction = -1;
                }
                break;
            case 22:                              // *22 siddly
                if(!isIRLocked) {
                    if(!TTrunning && !remMode) {
                        span_stop();
                        snake_stop();
                        siddly_start();
                        changeBootMode(BOOTM_NORMAL);
                        inputReaction = 1;
                    } else inputReaction = -1;
                }
                break;
            case 23:                              // *23 snake
                if(!isIRLocked) {
                    if(!TTrunning && !remMode) {
                        siddly_stop();
                        span_stop();
                        snake_start();
                        changeBootMode(BOOTM_NORMAL);
                        inputReaction = 1;
                    } else inputReaction = -1;
                }
                break;
            case 60:                              // *60  enable/disable strict mode
                if(!isIRLocked) {
                    if(!TTrunning) {
                        toggleStrictMode();
                        inputReaction = 1;
                    } else inputReaction = -1;
                }
                break;
            case 61:                              // *61  enable/disable "peaks" in Spectrum Analyzer
                if(!isIRLocked) {
                    if(!TTrunning) {
                        togglePeaks();
                        inputReaction = 1;
                    } else inputReaction = -1;
                }
                break;
            case 62:                              // *62  enable/disable "positive IR feedback" on display
                if(!isIRLocked) {
                    if(!TTrunning) {
                        irShowPosFBDisplay = !irShowPosFBDisplay;
                        savePosIRFB();
                        updateConfigPortalIRFBValues();
                        inputReaction = 1;
                    } else inputReaction = -1;
                }
                break;
            case 63:                              // *63  enable/disable "command entry IR feedback" on display
                if(!isIRLocked) {
                    if(!TTrunning) {
                        irShowCmdFBDisplay = !irShowCmdFBDisplay;
                        saveIRCFB();
                        updateConfigPortalIRFBValues();
                        inputReaction = 1;
                    } else inputReaction = -1;
                }
                break;
            case 64:                              // *64  enable/disable "mirror mode" in Spectrum Analyzer
                if(!isIRLocked) {
                    if(!TTrunning) {
                        toggleMirror();
                        inputReaction = 1;
                    } else inputReaction = -1;
                }
                break;
            case 70:                              // *70 taken by FC IR lock sequence
              // Stay silent
              break;
            case 71:                              // *71 lock/unlock ir
                if(remMode) {
                    // Need to quit remote mode before locking ir
                    // (Use case: Enter 6071 on TCD keypad during remMode)
                    remMode = remHoldKey = false;                    
                    bttfn_send_command(BTTFN_REMCMD_KP_BYE, 0, 0);
                }
                irLocked = !irLocked;
                irlchgnow = now;
                storeIRLock();
                if(!irLocked && isIR) {
                    // Start IR feedback here, since wasn't done above
                    startIRfeedback();
                    irFeedBack = true;
                    irFeedBackNow = now;
                }
                inputReaction = 1;
                break;
            case 77:                              // *77 Restart WiFi after entering Power Save
                if(isIR && !isIRLocked && !TTrunning && !injected) {
                    bool blocked = false;
                    if(wifiOnWillBlock()) {
                        flushDelayedSave();
                        blocked = true;
                    }
                    // Enable WiFi / even if in AP mode / with CP
                    wifiOn(0, true, false);
                    if(!blocked) inputReaction = 1;
                    else ir_remote.loop(); // Flush IR afterwards
                } else {
                    inputReaction = -1;
                }
                break;
            case 90:                              // *90  display IP address
                if(!isIRLocked) {
                    if(!TTrunning) {
                        uint8_t a, b, c, d;
                        char ipbuf[16];
                        wifi_getIP(a, b, c, d);
                        sprintf(ipbuf, "%d.%d.%d.%d", a, b, c, d);
                        span_stop();
                        siddly_stop();
                        snake_stop();
                        flushDelayedSave();
                        showWordSequence(ipbuf, 5);
                        ir_remote.loop(); // Flush IR afterwards
                    } else inputReaction = -1;
                }
                break;
            case 96:                              // *96  enter TCD keypad remote control mode
                if(!irLocked) {                   //      yes, 'irLocked', not 'isIRLocked' - must not be entered while IR is locked
                    if(!TTrunning) {
                        if(bttfn_connected() && remoteAllowed && !tcdIsBusy) {
                            siddly_stop();
                            snake_stop();
                            remMode = true;
                            remHoldKey = false;
                            inputReaction = 2;
                        } else {
                            inputReaction = -1;
                        }
                    } else inputReaction = -1;
                }
                break;
            case 97:                              // 6097 quits TCD keypad remote control mode
                if(!isIR) {                       //      command not possible through IR, naturally
                    if(remMode) {
                        remMode = remHoldKey = false;                    
                        bttfn_send_command(BTTFN_REMCMD_KP_BYE, 0, 0);
                        sid.specialSig(SID_SS_REMEND);
                    }
                } else inputReaction = -1;
                break;
            default:
                if(!isIRLocked) {
                    inputReaction = -1;
                }
            }
        }
        break;

    case 3:
        if(!isIRLocked) {
            if(cmd >= 400 && cmd <= 415) {      // 400-415: Brightness
                if(!TTrunning) {
                    sid.setBrightness(cmd - 400);
                    brichgnow = now;
                    storeBrightness();
                    inputReaction = 1;
                } else inputReaction = -1;
            } else {
                switch(cmd) {
                case 990:                         // 990/991: Disable/enable car mode
                case 991:
                    if(!injected) {
                        if(!TTrunning) {
                            bool ocm = carMode;
                            inputReaction = 1;         
                            if(cmd == 991) {
                                if(*settings.cm_ssid) carMode = true;
                                else inputReaction = -1;
                            } else {
                                carMode = false;
                            }
                            if(ocm != carMode) {
                                saveCarMode();
                                if(isIR && irShowPosFBDisplay) {
                                    sid.specialSig(SID_SS_IROK);
                                    sid.show();
                                    delay(1000);
                                }
                                prepareReboot();
                                delay(1000);
                                esp_restart();
                            }
                        } else inputReaction = -1;
                    }
                    break;
                default:
                    inputReaction = -1;
                }
            }
        }
        break;

    case 4:                                               // 1000 - 9999 MQTT/DB commands

        if(!isIR && !injected) {
                  
            cmd -= 1000;

            switch(cmd) {
            case 0:
                // Trigger stand-alone Time Travel
                timeTravel(false);
                break;
            case 8999:
                global_timetravel();
                break;
            }
        }

        break;
            
    case 5:
        if(!isIRLocked) {

            bool temp = true;

            switch(cmd) {
            case 53280:
                temp = false;
                // fall through
            case 53281:
                showUpdAvail = temp;
                saveUpdAvail();
                inputReaction = 1;
                break;
            case 64738:
                if(!injected) {
                    if(isIR && irShowPosFBDisplay) {
                        sid.specialSig(SID_SS_IROK);
                        sid.show();
                        delay(1000);
                    }
                    prepareReboot();
                    delay(1000);
                    esp_restart();
                }
                // fall through
            default:
                inputReaction = -1;
            }
        }
        break;

    case 6:
        if(!isIRLocked) {
            if(!TTrunning) {
                if(!injected) {
                    if(cmd / 10 == 12345) {
                        bool reb = false;
                        switch(inputBuffer[5]) {
                        case '6':                           // *123456ok deletes SID-AP password (and reboots if applicable)
                            inputReaction = 1;
                            if(settings.appw[0]) {
                                settings.appw[0] = 0;
                                write_settings();
                                if(wifiInAPMode) reb = true;
                            }
                            break;
                        case '7':                           // *123457ok deletes static IP config (and reboots if applicable)
                            inputReaction = 1;
                            reb = deleteIpSettings();
                            break;
                        default:
                            inputReaction = -1;
                        }
                        flushDelayedSave();
                        if(reb) {
                            if(isIR && irShowPosFBDisplay) {
                                sid.specialSig(SID_SS_IROK);
                                sid.show();
                                delay(1000);
                            }
                            prepareReboot();
                            delay(1000);
                            esp_restart();
                        }
                    } else if(cmd == 654321) {
                        deleteIRKeys();                   // *654321ok deletes learned IR remote
                        for(int i = 0; i < NUM_IR_KEYS; i++) {
                            remote_codes[i][REM_KEYS_LEARNED] = 0;
                        }
                        inputReaction = 1;
                    } else if(cmd == 987654) {
                        triggerIRLN = true;               // *987654ok initates IR learning. Timer for showing command feedback a bit.
                        triggerIRLNNow = millis();
                        inputReaction = 1;
                    } else if(cmd == 697159) {
                        if(!restoreToFact) {              // *697159ok restores factory defaults
                            restoreToFact = true;         // (needs to be entered twice)
                            inputReaction = 1;
                        } else {
                            if(isIR && irShowPosFBDisplay) {
                                sid.specialSig(SID_SS_IROK);
                                sid.show();
                                delay(1000);
                            }
                            resettofactorydefault();
                            prepareReboot();
                            delay(1000);
                            esp_restart();
                        }
                    } else {
                        inputReaction = -1;
                    }
                } else {
                    inputReaction = -1;
                }
            } else inputReaction = -1;
        }
        break;
    default:
        if(!isIRLocked) {
            inputReaction = -1;
        }
    }

    if(oldRestoreToFact == restoreToFact)
        restoreToFact = false;
    
    return inputReaction;
}

/*
 * Modes of operation
 */

static void span_start()
{
    sid.clearDisplayDirect();
    sa_activate();
}

static void span_stop()
{
    if(saActive) {
        sa_deactivate();
        LMState = LMIdx = id5idx = 0;
    }
}

static void siddly_start()
{
    sid.clearDisplayDirect();
    si_init();
}

static void siddly_stop()
{
    if(siActive) {
        si_end();
        sid.clearDisplayDirect();
        LMState = LMIdx = id5idx = 0;
    }
}

static void snake_start()
{
    sid.clearDisplayDirect();
    sn_init();
}

static void snake_stop()
{
    if(snActive) {
        sn_end();
        sid.clearDisplayDirect();
        LMState = LMIdx = id5idx = 0;
    }
}

/*
 * Helpers
 */

static void inc_bri()
{
    uint8_t cb = sid.getBrightness();
    if(cb == 15)
        return;
    sid.setBrightness(cb + 1);
}

static void dec_bri()
{
    uint8_t cb = sid.getBrightness();
    if(!cb)
        return;
    sid.setBrightness(cb - 1);
}

void showWaitSequence(bool force)
{
    // Show a "wait" symbol
    ssEnd();
    if(force) sid.on();
    sid.clearDisplayDirect();
    sid.drawLetterAndShow('\x01', 0, 8);
}

void endWaitSequence()
{
    sid.clearDisplayDirect();
    LMState = LMIdx = id5idx = 0;
}

void allOff()
{
    sid.clearDisplayDirect();
}

static void fadeOut()
{
    // blockscan already set by caller
    int a = sid.getBrightness();
    while(a >= 0) {
        sid.setBrightnessDirect(a);
        a--;
        mydelay(10, false);
    }
}

void showWordSequence(const char *text, int speed, bool breakOnNewSeg)
{
    const int speedDelay[6] = { 100, 200, 300, 400, 500, 1000 };
    bool doFade = !(speed & 0x80);

    speed &= 0x7f;

    if(speed < 0) speed = 0;
    else if(speed > 5) speed = 5;

    if(!text || !*text) return;

    blockScan++;
    sidBusy++;
    
    sid.clearDisplayDirect();
    for(int i = 0; i < strlen(text); i++) {
        sid.drawLetterAndShow(text[i], 0, 8);
        sid.setBrightness(255);
        for(int j = 0; j < speedDelay[speed] / 100; j++) {
            mydelay(100, false);
            if(breakOnNewSeg && pdsNow) break;
        }
        if(doFade) {
            fadeOut();
            mydelay(50, false);
        }
        if(breakOnNewSeg && pdsNow) break;
    }
    sid.clearDisplayDirect();
    sid.setBrightness(255);
    LMState = LMIdx = id5idx = 0;
    
    blockScan--;
    sidBusy--;
    
    ir_remote.loop();     // Ignore IR received in the meantime
}

static void showChar(const char text)
{
    sid.clearDisplayDirect();
    sid.drawLetterAndShow(text, 0, 8);
}

#define MAX_WSEQS 3
#define STYP_WORD 0
#define STYP_CHAR 1
static const struct {
    uint8_t    type;
    uint8_t    spd;   // | 0x80 = no fade between chars (for animations)
    const char *msg;
} wseqs[MAX_WSEQS] = {
    { STYP_WORD, 1,  "I AM SID" },    // 0
    { STYP_CHAR, 50, "\x07" },        // 1
    { STYP_WORD, 1,  ""}
};

static void showDialogSegments(int16_t *s)
{
    int numSeg = s[0] & 0x00ff;

    if(!numSeg) return;
    
    blockScan++;
    sidBusy++;
    for(int i = 1; i <= numSeg; i++) {
        if(s[i] < MAX_WSEQS) {
            if(wseqs[s[i]].type == STYP_WORD) {
                showWordSequence(wseqs[s[i]].msg, wseqs[s[i]].spd, true);
            } else {
                showChar(wseqs[s[i]].msg[0]);
                for(int j = 0; j < wseqs[s[i]].spd; j++) {
                    mydelay(100, false);
                    if(pdsNow) break;
                }
                fadeOut();
                sid.clearDisplayDirect();
                sid.setBrightness(255);
                LMState = LMIdx = id5idx = 0;
            }
        }
        if(pdsNow) break;
    }
    blockScan--;
    sidBusy--;
    ir_remote.loop();     // Ignore IR received in the meantime
}

static void fadeOutChar()
{
    // Only used while IRlearning, so wifi scan is already blocked
    fadeOut();
    mydelay(50, false);
    sid.clearDisplayDirect();
    sid.setBrightness(255);
    LMState = LMIdx = id5idx = 0;
    ir_remote.loop();     // Ignore IR received in the meantime
}

void populateIRarray(uint32_t *irkeys, int index)
{
    for(int i = 0; i < NUM_IR_KEYS; i++) {
        remote_codes[i][index] = irkeys[i]; 
    }
}

void copyIRarray(uint32_t *irkeys, int index)
{
    for(int i = 0; i < NUM_IR_KEYS; i++) {
        irkeys[i] = remote_codes[i][index];
    }
}

void prepareReboot()
{
    wifiMDNSGoodBye();
    allOff();
    endIRfeedback();
    setTTOUT(LOW);
    flushDelayedSave();
    delay(500);
    unmount_fs();
    delay(100);
}

// TT button

static void ttkeyScan()
{
    TTKey.scan();  // scan the tt button
}

static void TTKeyPressed()
{
    isTTKeyPressed = true;
}

static void TTKeyHeld()
{
    isTTKeyHeld = true;
}

// "Screen saver"

static void ssDoClock()
{
    const int ssClkx[4] = {0, 1, 1, 0};
    const int ssClky[4] = {1, 1, 2, 2};
    ssClkPos++;
    ssClkPos&=0x03;
    sid.drawClockAndShow(bttfnDateBuf, ssClkx[ssClkPos], ssClky[ssClkPos]);
    memcpy(ssDateBuf, bttfnDateBuf, sizeof(bttfnDateBuf));
    if(sidNM) {
        if(ssClockOffinNM) {
            sid.off();
        } else {
            sid.setBrightnessDirect(0);
        }
    } else {
        sid.setBrightness(255);
    }
    ssNMbuf = sidNM;
}

static void ssStart()
{
    if(ssActive)
        return;

    if(ssClock && (bttfnDateBuf[0] != 0xff)) {
        ssDoClock();
        ssIsClock = true;
    } else {
        // Display off
        sid.off();
        ssIsClock = false;
    }

    ssActive = true;
}

static void ssRestartTimer()
{
    ssLastActivity = millis();
}

static void ssEnd()
{
    if(!FPBUnitIsOn)
        return;
        
    ssRestartTimer();
    
    if(!ssActive)
        return;

    if(ssIsClock) {
        sid.clearDisplayDirect();
    }
    
    sid.on();
    sid.setBrightness(255);

    ssActive = false;
}

static void ssUpdateClock()
{
    unsigned long now = millis();
    
    if(ssIsClock) {
        if(now - bttfnDateNow > 5000) {
            // Lost contact - switch off clock
            ssIsClock = false;
            sid.off();
        } else {
            if(memcmp(ssDateBuf+4, bttfnDateBuf+4, 2) || (ssNMbuf != sidNM)) {
                ssDoClock();
            }
        }
    } else if(now - bttfnDateNow < 2000) {
        // Regained contact, switch clock on again
        ssDoClock();
        ssIsClock = true;
        sid.on();
    }
}

// Prepare TT: Stop games, disable s-s
void prepareTT()
{
    doPrepareTT = false;

    ssEnd();

    siddly_stop();
    snake_stop();
}

// Wakeup: Sent by TCD upon entering dest date,
// return from tt, triggering delayed tt via ETT.
// Also called when GPS/RotEnc/Remote speed is changed
void wakeup()
{
    // Clear here since this is called from two
    // places, no need to execute this twice
    doWakeup = false;
    
    // End screen saver
    ssEnd();
}

static void setTTOUT(uint8_t stat)
{
    digitalWrite(TT_OUT_PIN, stat);
    #ifdef SID_DBG
    Serial.printf("Setting TT_OUT %d\n", stat);
    #endif
}

/*
 *  Do this whenever we are caught in a while() loop
 *  This allows other stuff to proceed
 *  withIR is needed for shorter delays; it allows
 *  filtering out repeated keys. If IR is flushed
 *  after the delay, withIR is not needed.
 */
static void myloop(bool withIR)
{
    wifi_loop();
    bttfn_loop_quick();
    if(withIR) ir_remote.loop();
}

/*
 * MyDelay:
 * Calls myloop() periodically
 */
void mydelay(unsigned long mydel, bool withIR)
{
    unsigned long startNow = millis();
    myloop(withIR);
    while(millis() - startNow < mydel) {
        delay(10);
        myloop(withIR);
    }
}

unsigned long millisNonZero()
{
    unsigned long now = millis();
    if(!now) now--;
    return now;
}

/*
 * Basic Telematics Transmission Framework (BTTFN)
 */

static bool check_packet(uint8_t *buf)
{
    // Basic validity check
    if(memcmp(buf, BTTFUDPHD, 4))
        return false;

    uint8_t a = 0;
    for(int i = 4; i < BTTF_PACKET_SIZE - 1; i++) {
        a += buf[i] ^ 0x55;
    }

    return (buf[BTTF_PACKET_SIZE - 1] == a);
}

bool addCmdQueue(uint32_t command)
{    
    if(!command) return false;

    if(commandQueue[iCmdIdx])
        return false;

    commandQueue[iCmdIdx] = command;
    iCmdIdx++;
    iCmdIdx &= 0x0f;

    return true;
}

static void bttfn_eval_response(uint8_t *buf, bool checkCaps)
{
    if(checkCaps && (buf[5] & 0x40)) {
        bttfnReqStatus &= ~0x40;     // Do no longer poll capabilities
        if(buf[31] & 0x01) {
            bttfnReqStatus &= ~0x02; // Do no longer poll speed, comes over multicast
        }
        TCDSupportsRemKP = !!(buf[31] & 0x08);
        if(buf[31] & 0x10) {
            TCDSupportsNOTData = true;
            TCDSupportsSSID = !!(buf[31] & 0x40);
        }
        if(buf[31] & 0x80) {
            TCDhasTS = ((buf[32] & 0x01) && (buf[33] >= 2));
        }
    }

    if(buf[5] & 0x01) {
        memcpy(bttfnDateBuf, &buf[10], sizeof(bttfnDateBuf));
        bttfnDateNow = millis();
    }

    if(buf[5] & 0x02) {
        tcdSpeed = (int16_t)(buf[18] | (buf[19] << 8));
        if(tcdSpeed > 88) tcdSpeed = 88;
        if(!(spdIsRoR = !!(buf[26] & (0x80|0x20)))) {    // Speed is from RotEnc or Remote
            if((buf[31] & 0x80) && (buf[32] & 0x02)) {
                spdIsGPS = !!(buf[34] & 0x01);
            } else {
                spdIsGPS = true;
            }
        } else {
            spdIsGPS = false;
        }
    }

    if(buf[5] & 0x10) {
        tcdNM  = !!(buf[26] & 0x01);
        tcdFPO = !!(buf[26] & 0x02);   // 1 means fake power off
        remoteAllowed = (buf[26] & 0x08) ? TCDSupportsRemKP : false;
        tcdIsBusy = !!(buf[26] & 0x10);
        if(!remoteAllowed || tcdIsBusy) remMode = remHoldKey = false;
    } else {
        tcdNM = false;
        tcdFPO = false;
        remoteAllowed = remMode = remHoldKey = false;
    }

    if(!bttfnHaveTCDSSID && !checkCaps && TCDSupportsSSID) {
        bttfnHaveTCDSSID = 1;
        memcpy((void *)TCDSSID, (void *)&buf[41], 6);
        TCDSSID[6] = buf[18];
        TCDpwMarker = buf[19] & 0x01;
    }
}

static void handle_tcd_notification(uint8_t *buf)
{
    uint32_t seqCnt;

    // Note: This might be called while we are in a
    // wait-delay-loop. Best to just set flags here
    // that are evaluated synchronously (=later).
    // Do not stuff that messes with display, input,
    // etc.

    if(buf[5] & BTTFN_NOT_DATA) {
        if(TCDSupportsNOTData) {
            bttfnDataNotEnabled = true;
            bttfnLastNotData = millis();
            seqCnt = GET32(buf, 27);
            if(bttfnSessionID && (bttfnSessionID != seqCnt)) {
                lastBTTFNKA = bttfnLastNotData - BTTFN_KA_INTERVAL + (BTTFN_KA_OFFSET*1000);
                bttfnTCDDataSeqCnt = 1;
                bttfnHaveTCDSSID = 0;
            }
            bttfnSessionID = seqCnt;
            seqCnt = GET32(buf, 6);
            if(seqCnt > bttfnTCDDataSeqCnt || seqCnt == 1) {
                #ifdef SID_DBG_NET
                Serial.println("Valid NOT_DATA packet received");
                #endif
                bttfn_eval_response(buf, false);
            } else {
                #ifdef SID_DBG_NET
                Serial.printf("Out-of-sequence NOT_DATA packet received %d %d\n", seqCnt, bttfnTCDDataSeqCnt);
                #endif
            }
            bttfnTCDDataSeqCnt = seqCnt;
        }
        return;
    }
    
    switch(buf[5]) {
    case BTTFN_NOT_SPD:
        seqCnt = GET32(buf, 12);
        if(seqCnt > bttfnTCDSeqCnt || seqCnt == 1 ) {
            spdIsGPS = spdIsRoR =  false;
            switch(buf[8] | (buf[9] << 8)) {
            case BTTFN_SSRC_GPS:
                spdIsGPS = true;
                break;
            case BTTFN_SSRC_ROTENC:
            case BTTFN_SSRC_REM:
                spdIsRoR = true;
                break;
            case BTTFN_SSRC_P1:
                // If packets come out-of-order, we might
                // get this one before TTrunning, and we
                // don't want the loop to switch to
                // usingTCDS only because of P1 speed
                if(!TTrunning) return;
                // fall through
            default:
                 break;
            }
            tcdSpeed = (int16_t)(buf[6] | (buf[7] << 8));
            if(tcdSpeed > 88) tcdSpeed = 88;
        } 
        bttfnTCDSeqCnt = seqCnt;
        break;
    case BTTFN_NOT_PREPARE:
        // Prepare for TT. Comes at some undefined point,
        // an undefined time before the actual tt, and
        // may not come at all.
        // We don't ignore this if TCD is connected by wire,
        // because this signal does not come via wire.
        doPrepareTT = true;
        break;
    case BTTFN_NOT_TT:
        // Trigger Time Travel (if not running already)
        // Ignore command if TCD is connected by wire
        if(!TCDbyWire && !TTrunning && !IRLearning && !sidBusy) {
            networkTimeTravel = true;
            networkReentry = networkAbort = false;
            networkLead = buf[6] | (buf[7] << 8);
            networkP1 = buf[8] | (buf[9] << 8);
        }
        break;
    case BTTFN_NOT_REENTRY:
        // Start re-entry (if TT currently running)
        // Ignore command if TCD is connected by wire
        if(!TCDbyWire) {
            if(TTrunning) networkReentry = true;
            else networkTimeTravel = false;
        }
        break;
    case BTTFN_NOT_ABORT_TT:
        // Abort TT (if TT currently running)
        // Ignore command if TCD is connected by wire
        if(!TCDbyWire && (TTrunning || networkTimeTravel)) {
            networkAbort = true;
        }
        break;
    case BTTFN_NOT_ALARM:
        networkAlarm = true;
        break;
    case BTTFN_NOT_SID_CMD:
        if(!sidBusy) {
            addCmdQueue(GET32(buf, 6));
        }
        break;
    case BTTFN_NOT_WAKEUP:
        doWakeup = true;
        break;
    case BTTFN_NOT_INFO:
        {
            uint16_t tcdi1 = buf[6] | (buf[7] << 8);
            uint16_t tcdi2 = buf[8] | (buf[9] << 8);
            if(tcdi1 & BTTFN_TCDI1_EXT) {
                tcdNM  = !!(tcdi1 & BTTFN_TCDI1_NM);
                tcdFPO = !!(tcdi1 & BTTFN_TCDI1_OFF);
            }
            remoteAllowed = !(tcdi1 & BTTFN_TCDI1_NOREMKP);
            tcdIsBusy = !!(tcdi2 & BTTFN_TCDI2_BUSY);
            if(!remoteAllowed || tcdIsBusy) remMode = remHoldKey = false;

            if(tcdi2 & BTTFN_TCDI2_TIMEINFO) {
                memcpy(bttfnDateBuf, &buf[16], sizeof(bttfnDateBuf));
                bttfnDateNow = millis();
            }
        }
        break;
    case BTTFN_NOT_PDS:
        pdsNow = millisNonZero();
        pdsSeg[0] = (int16_t)((buf[7] << 8) | buf[6]);
        pdsSeg[1] = (int16_t)((buf[9] << 8) | buf[8]);
        pdsSeg[2] = (int16_t)((buf[11] << 8) | buf[10]);
        break;
    }
}

// Check for pending MC packet and parse it
static bool bttfn_checkmc()
{
    int psize = sidMcUDP->parsePacket();

    if(!psize) {
        return false;
    }

    // This returns true as long as a packet was received
    // regardless whether it was for us or not. Point is
    // to clear the receive buffer.
    
    sidMcUDP->read(BTTFMCBuf, BTTF_PACKET_SIZE);

    #ifdef SID_DBG_NET
    Serial.printf("Received multicast packet from %s\n", sidMcUDP->remoteIP().toString());
    #endif

    if(haveTCDIP) {
        if(bttfnTcdIP != sidMcUDP->remoteIP())
            return true;
    } else {
        // Do not use tcdHostNameHash; let DISCOVER do its work
        // and wait for a result.
        return true;
    }

    if(!check_packet(BTTFMCBuf))
        return true;

    if((BTTFMCBuf[4] & 0x4f) == (BTTFN_VERSION | 0x40)) {

        // A notification from the TCD
        handle_tcd_notification(BTTFMCBuf);
    
    }

    return true;
}

// Check for pending packet and parse it
static void BTTFNCheckPacket()
{
    unsigned long mymillis = millisNonZero();
    
    int psize = sidUDP->parsePacket();
    if(!psize) {
        if(!bttfnDataNotEnabled && BTTFNPacketDue) {
            if((mymillis - BTTFNTSRQAge) > BTTFN_RESPONSE_TO) {
                // Packet timed out
                BTTFNPacketDue = false;
                // Immediately trigger new request for
                // the first 10 timeouts, after that
                // the new request is only triggered
                // in greater intervals via bttfn_loop().
                if(haveTCDIP && BTTFNfailCount < 10) {
                    BTTFNfailCount++;
                    BTTFNUpdateNow = 0;
                }
            }
        }
        return;
    }
    
    sidUDP->read(BTTFUDPBuf, BTTF_PACKET_SIZE);

    if(!check_packet(BTTFUDPBuf))
        return;

    if((BTTFUDPBuf[4] & 0x4f) == (BTTFN_VERSION | 0x40)) {

        // A notification from the TCD
        handle_tcd_notification(BTTFUDPBuf);
      
    } else {

        // (Possibly) a response packet

        if(GET32(BTTFUDPBuf, 6) != BTTFUDPID)
                return;

        // Response marker missing or wrong version, bail
        if((BTTFUDPBuf[4] & 0x8f) != (BTTFN_VERSION | 0x80))
            return;

        BTTFNfailCount = 0;
    
        // If it's our expected packet, no other is due for now
        BTTFNPacketDue = false;

        if(BTTFUDPBuf[5] & 0x80) {
            if(!haveTCDIP) {
                bttfnTcdIP = sidUDP->remoteIP();
                haveTCDIP = true;
                #ifdef SID_DBG_NET
                Serial.printf("Discovered TCD IP %d.%d.%d.%d\n", bttfnTcdIP[0], bttfnTcdIP[1], bttfnTcdIP[2], bttfnTcdIP[3]);
                #endif
            } else {
                #ifdef SID_DBG_NET
                Serial.println("Internal error - received unexpected DISCOVER response");
                #endif
            }
        }

        // TCD did register us, so use current millis as
        // baseline for KEEP_ALIVE (lastBTTFNKA)
        lastBTTFNpacket = lastBTTFNKA = mymillis;

        bttfn_eval_response(BTTFUDPBuf, true);
    }
}

static void BTTFNPreparePacketTemplate()
{
    memset(BTTFUDPTBuf, 0, BTTF_PACKET_SIZE);

    // ID
    memcpy(BTTFUDPTBuf, BTTFUDPHD, 4);

    // Tell the TCD about our hostname
    // 13 bytes total. If hostname is longer, last in buf is '.'
    memcpy(BTTFUDPTBuf + 10, settings.hostName, 13);
    if(strlen(settings.hostName) > 13) BTTFUDPTBuf[10+12] = '.';

    BTTFUDPTBuf[10+13] = BTTFN_TYPE_SID;

    // Version, MC-marker, ND-marker
    BTTFUDPTBuf[4] = BTTFN_VERSION | BTTFN_SUP_MC | BTTFN_SUP_ND | BTTFN_SUP_DB;
    BTTFUDPTBuf[39] = BTTFN_DC_VERSION;

    // Remote-ID
    SET32(BTTFUDPTBuf, 35, myRemID);
}

static void BTTFNPreparePacket()
{
    memcpy(BTTFUDPBuf, BTTFUDPTBuf, BTTF_PACKET_SIZE);               
}

static void BTTFNDispatch()
{
    uint8_t a = 0;
    for(int i = 4; i < BTTF_PACKET_SIZE - 1; i++) {
        a += BTTFUDPBuf[i] ^ 0x55;
    }
    BTTFUDPBuf[BTTF_PACKET_SIZE - 1] = a;

    if(haveTCDIP) {
        sidUDP->beginPacket(bttfnTcdIP, BTTF_DEFAULT_LOCAL_PORT);
    } else {
        #ifdef SID_DBG_NET
        Serial.printf("Sending multicast (hostname hash %x)\n", tcdHostNameHash);
        #endif
        sidUDP->beginPacket(bttfnMcIP, BTTF_DEFAULT_LOCAL_PORT + 1);
    }
    sidUDP->write(BTTFUDPBuf, BTTF_PACKET_SIZE);
    sidUDP->endPacket();
}

// Send a new data request
static bool BTTFNSendRequest()
{
    BTTFNPacketDue = false;

    BTTFNUpdateNow = millisNonZero();

    if(WiFi.status() != WL_CONNECTED) {
        BTTFNWiFiUp = false;
        return false;
    }

    BTTFNWiFiUp = true;

    // Send new packet
    BTTFNPreparePacket();
    
    // Serial
    BTTFUDPID = (uint32_t)millis();
    SET32(BTTFUDPBuf, 6, BTTFUDPID);

    // Request flags
    BTTFUDPBuf[5] = bttfnReqStatus;                

    if(!haveTCDIP) {
        BTTFUDPBuf[5] |= 0x80;
        SET32(BTTFUDPBuf, 31, tcdHostNameHash);
    }

    BTTFNDispatch();

    BTTFNTSRQAge = millis();
    
    BTTFNPacketDue = true;
    
    return true;
}

static unsigned long BTTFNCalcPollInterval()
{
    if(!lastBTTFNpacket) {
        // We never received anything. Grow polling interval
        if(!BTTFNstopGrowInt) {
            unsigned long pollingTime = millis() - BTTFNstartPolling;
            if(pollingTime < 5*60*1000) {
                return BTTFN_POLL_INT;
            } else if(pollingTime < 10*60*1000) {
                return BTTFN_POLL_INT * 3;
            } else if(pollingTime < 30*60*1000) {
                return BTTFN_POLL_INT * 6;
            }
            BTTFNstopGrowInt = true;
        }
        return BTTFN_POLL_INT * 30;
    }

    return bttfnSIDPollInt;
}

static bool bttfn_connected()
{
    if(!useBTTFN)
        return false;

    if(!haveTCDIP)
        return false;
    
    if(WiFi.status() != WL_CONNECTED)
        return false;

    if(!lastBTTFNpacket)
        return false;

    return true;
}

static bool bttfn_trigger_tt()
{
    if(!bttfn_connected())
        return false;

    if(TTrunning || IRLearning || tcdIsBusy)
        return false;

    BTTFNPreparePacket();

    // Trigger BTTFN-wide TT
    BTTFUDPBuf[5] = 0x80;           

    BTTFNDispatch();

    return true;
}

static bool bttfn_send_command(uint8_t cmd, uint8_t p1, uint8_t p2, uint8_t p3, uint8_t p4, uint8_t p5)
{
    if(!remoteAllowed && (cmd <= BTTFN_REM_MAX_COMMAND))
        return false;
        
    if(!bttfn_connected())
        return false;

    BTTFNPreparePacket();
    
    //BTTFUDPBuf[5] = 0x00;   // 0 already

    if(cmd <= BTTFN_REM_MAX_COMMAND) {
        SET32(BTTFUDPBuf, 6, bttfnSeqCnt[cmd]);
        bttfnSeqCnt[cmd]++;
        if(!bttfnSeqCnt[cmd]) bttfnSeqCnt[cmd]++;
    }

    BTTFUDPBuf[25] = cmd;
    BTTFUDPBuf[26] = p1;
    BTTFUDPBuf[27] = p2;
    BTTFUDPBuf[28] = p3;
    BTTFUDPBuf[29] = p4;
    BTTFUDPBuf[30] = p5;

    BTTFNDispatch();

    #ifdef SID_DBG_NET
    Serial.printf("Sent command %d\n", cmd);
    #endif

    BTTFNLastCmdSent = millisNonZero();

    return true;
}

static void bttfn_setup()
{
    useBTTFN = false;

    // string empty? Disable BTTFN.
    if(!settings.tcdIP[0])
        return;

    haveTCDIP = isIp(settings.tcdIP);
    
    if(!haveTCDIP) {
        tcdHostNameHash = 0;
        unsigned char *s = (unsigned char *)settings.tcdIP;
        for ( ; *s; ++s) tcdHostNameHash = 37 * tcdHostNameHash + tolower(*s);
    } else {
        bttfnTcdIP.fromString(settings.tcdIP);
    }
    
    sidUDP = &bttfUDP;
    sidUDP->begin(BTTF_DEFAULT_LOCAL_PORT);

    sidMcUDP = &bttfMcUDP;
    sidMcUDP->beginMulticast(bttfnMcIP, BTTF_DEFAULT_LOCAL_PORT + 2);

    BTTFNPreparePacketTemplate();
    
    BTTFNfailCount = 0;
    useBTTFN = true;
}

void bttfn_loop()
{
    if(!useBTTFN)
        return;

    int t = 100;
    
    while(bttfn_checkmc() && t--) {}

    unsigned long now = millisNonZero();
            
    BTTFNCheckPacket();
    
    if(bttfnDataNotEnabled) {
        if(now - lastBTTFNKA > BTTFN_KA_INTERVAL) {
            if(!BTTFNLastCmdSent || (now - BTTFNLastCmdSent > (BTTFN_KA_INTERVAL/2))) {
                bttfn_send_command(BTTFN_REMCMD_KEEPALIVE, 0, 0);
            }
            BTTFNLastCmdSent = 0;
            do {
                lastBTTFNKA += BTTFN_KA_INTERVAL;
            } while(now - lastBTTFNKA >= BTTFN_KA_INTERVAL);
        }
        if(now - bttfnLastNotData > BTTFN_DATA_TO) {
            // Return to polling if no NOT_DATA for too long
            bttfnDataNotEnabled = false;
            bttfnTCDDataSeqCnt = 1;
            // Re-do DISCOVER, TCD might have got new IP address
            if(tcdHostNameHash) haveTCDIP = false;
            // Don't assume TCD comes back with same SSID/pwMarker
            bttfnHaveTCDSSID = 0;
            // Avoid immediate return to stand-alone in main_loop()
            lastBTTFNpacket = now;
            #ifdef SID_DBG_NET
            Serial.println("NOT_DATA timeout, returning to polling");
            #endif
        }
    } else if(!BTTFNPacketDue) {
        // If WiFi status changed, trigger immediately
        if(!BTTFNWiFiUp && (WiFi.status() == WL_CONNECTED)) {
            BTTFNUpdateNow = 0;
        }
        if((!BTTFNUpdateNow) || (now - BTTFNUpdateNow > BTTFNCalcPollInterval())) {
            BTTFNSendRequest();
        }
    }
}

static void bttfn_loop_quick()
{
    if(!useBTTFN)
        return;
    
    int t = 100;
    
    while(bttfn_checkmc() && t--) {}
}
