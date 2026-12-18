/**
 * @file speeduino_main.c
 * @brief Speeduino main application for STM32CubeIDE
 * 
 * This file contains the main loop implementation ported from speeduino.ino
 * for native STM32CubeIDE build.
 */

#include "globals.h"
#include "speeduino.h"
#include "scheduler.h"
#include "comms.h"
#include "comms_legacy.h"
#include "comms_secondary.h"
#include "maths.h"
#include "corrections.h"
#include "timers.h"
#include "decoders.h"
#include "idle.h"
#include "auxiliaries.h"
#include "sensors.h"
#include "storage.h"
#include "crankMaths.h"
#include "init.h"
#include "utilities.h"
#include "engineProtection.h"
#include "scheduledIO.h"
#include "secondaryTables.h"
#include "comms_CAN.h"
#include "SD_logger.h"
#include "schedule_calcs.h"
#include "engine_watchdog.h"

uint16_t req_fuel_uS = 0;
uint16_t inj_opentime_uS = 0;

uint8_t ignitionChannelsOn = 0;
uint8_t ignitionChannelsPending = 0;
uint8_t fuelChannelsOn = 0;
uint32_t rollingCutLastRev = 0;

uint16_t staged_req_fuel_mult_pri = 0;
uint16_t staged_req_fuel_mult_sec = 0;

// Integer square root for fixed-point math
static inline uint16_t isqrt_fixed(uint32_t x)
{
  uint32_t res = 0;
  uint32_t bit = 1UL << 30;
  uint8_t iterations = 0;
  
  while(bit > x) bit >>= 2;
  
  while(bit != 0 && iterations < 32)
  {
    if(x >= res + bit)
    {
      x -= res + bit;
      res = (res >> 1) + bit;
    }
    else
    {
      res >>= 1;
    }
    bit >>= 2;
    iterations++;
  }
  return (uint16_t)res;
}

inline uint16_t applyFuelTrimToPW(trimTable3d *pTrimTable, int16_t fuelLoad, int16_t RPM, uint16_t currentPW)
{
    uint8_t pw1percent = 100U + get3DTableValue(pTrimTable, fuelLoad, RPM) - OFFSET_FUELTRIM;
    return percentage(pw1percent, currentPW);
}

void Speeduino_Init(void)
{
    initBoard();
    initialiseAll();
    engineWatchdog.begin(5000);
}

void Speeduino_Loop(void)
{
    if(mainLoopCount < UINT16_MAX) { mainLoopCount++; }
    LOOP_TIMER = TIMER_mask;
    
    engineWatchdog.kick();

    // SERIAL Comms
    if (serialTransmitInProgress())
    {
        serialTransmit();
    }

    if (SerialClass_available(&Speeduino_Serial1) > 0 || serialRecieveInProgress())
    {
        serialReceive();
    }
    
    #if defined(secondarySerial_AVAILABLE)
    if (configPage9.enable_secondarySerial == 1)
    {
        if ( ((mainLoopCount & 31) == 1) || (SerialClass_available(&Speeduino_Serial2) > SERIAL_BUFFER_THRESHOLD) )
        {
            if (SerialClass_available(&Speeduino_Serial2) > 0)  { secondserial_Command(); }
        } 
    }
    #endif
    
    #if defined (NATIVE_CAN_AVAILABLE)
    if (configPage9.enable_intcan == 1)
    {            
        while (CAN_read()) 
        {
            can_Command();
            readAuxCanBus();
            if (configPage2.canWBO > 0) { receiveCANwbo(); }
        }
    }   
    #endif
        
    if(currentLoopTime > micros_safe())
    {
        deferEEPROMWritesUntil = 0;
    }

    currentLoopTime = micros_safe();
    if ( engineIsRunning(currentLoopTime) )
    {
        currentStatus.longRPM = getRPM();
        currentStatus.RPM = currentStatus.longRPM;
        currentStatus.RPMdiv100 = div100(currentStatus.RPM);
        if(currentStatus.RPM > 0)
        {
            FUEL_PUMP_ON();
            currentStatus.fuelPumpOn = true;
        }
    }
    else
    {
        currentStatus.RPM = 0;
        currentStatus.RPMdiv100 = 0;
        currentStatus.PW1 = 0;
        currentStatus.VE = 0;
        currentStatus.VE2 = 0;
        resetDecoder();
        currentStatus.hasSync = false;
        BIT_CLEAR(currentStatus.status3, BIT_STATUS3_HALFSYNC);
        currentStatus.runSecs = 0;
        currentStatus.startRevolutions = 0;
        resetMAPcycleAndEvent();
        currentStatus.rpmDOT = 0;
        AFRnextCycle = 0;
        ignitionCount = 0;
        ignitionChannelsOn = 0;
        fuelChannelsOn = 0;
        if (currentStatus.fpPrimed == true) { FUEL_PUMP_OFF(); currentStatus.fuelPumpOn = false; }
        if (configPage6.iacPWMrun == false) { disableIdle(); }
        BIT_CLEAR(currentStatus.engine, BIT_ENGINE_CRANK);
        BIT_CLEAR(currentStatus.engine, BIT_ENGINE_WARMUP);
        BIT_CLEAR(currentStatus.engine, BIT_ENGINE_RUN);
        BIT_CLEAR(currentStatus.engine, BIT_ENGINE_ASE);
        BIT_CLEAR(currentStatus.engine, BIT_ENGINE_ACC);
        BIT_CLEAR(currentStatus.engine, BIT_ENGINE_DCC);
        if( (currentStatus.toothLogEnabled == false) && (currentStatus.compositeTriggerUsed == 0) ) { initialiseTriggers(); }

        VVT1_PIN_LOW();
        VVT2_PIN_LOW();
        DISABLE_VVT_TIMER();
        boostDisable();
        if(configPage4.ignBypassEnabled > 0) { digitalWrite(pinIgnBypass, LOW); }
    }
    
    // Sensor reads
    if (BIT_CHECK(LOOP_TIMER, BIT_TIMER_1KHZ))
    {
        BIT_CLEAR(TIMER_mask, BIT_TIMER_1KHZ);
        readMAP();
    }
    if(BIT_CHECK(LOOP_TIMER, BIT_TIMER_200HZ))
    {
        BIT_CLEAR(TIMER_mask, BIT_TIMER_200HZ);
    }
    if(BIT_CHECK(LOOP_TIMER, BIT_TIMER_50HZ))
    {
        BIT_CLEAR(TIMER_mask, BIT_TIMER_50HZ);
        #if defined(NATIVE_CAN_AVAILABLE)
        sendCANBroadcast(50);
        #endif
    }
    if(BIT_CHECK(LOOP_TIMER, BIT_TIMER_30HZ))
    {
        BIT_CLEAR(TIMER_mask, BIT_TIMER_30HZ);
        boostControl();
        vvtControl();
        wmiControl();
        #if TPS_READ_FREQUENCY == 30
        readTPS();
        #endif
        if (configPage2.canWBO == 0)
        {
            readO2();
            readO2_2();
        }
        
        #if defined(NATIVE_CAN_AVAILABLE)
        sendCANBroadcast(30);
        #endif

        #ifdef SD_LOGGING
        if(configPage13.onboard_log_file_rate == LOGGER_RATE_30HZ) { writeSDLogEntry(); }
        #endif

        if( (isEepromWritePending() == true) && (serialStatusFlag == SERIAL_INACTIVE) && (micros() > deferEEPROMWritesUntil)) { writeAllConfig(); } 
    }
    if (BIT_CHECK(LOOP_TIMER, BIT_TIMER_15HZ))
    {
        BIT_CLEAR(TIMER_mask, BIT_TIMER_15HZ);
        #if TPS_READ_FREQUENCY == 15
        readTPS();
        #endif
        checkLaunchAndFlatShift();

        #if defined(NATIVE_CAN_AVAILABLE)
        sendCANBroadcast(15);
        #endif

        if(toothHistoryIndex > TOOTH_LOG_SIZE) { BIT_SET(currentStatus.status1, BIT_STATUS1_TOOTHLOG1READY); }
    }
    if(BIT_CHECK(LOOP_TIMER, BIT_TIMER_10HZ))
    {
        BIT_CLEAR(TIMER_mask, BIT_TIMER_10HZ);
        checkProgrammableIO();
        idleControl();
        airConControl();

        currentStatus.vss = getSpeed();
        currentStatus.gear = getGear();

        #if defined(NATIVE_CAN_AVAILABLE)
        sendCANBroadcast(10);
        #endif

        #ifdef SD_LOGGING
        if(configPage13.onboard_log_file_rate == LOGGER_RATE_10HZ) { writeSDLogEntry(); }
        #endif
    }
    if (BIT_CHECK(LOOP_TIMER, BIT_TIMER_4HZ))
    {
        BIT_CLEAR(TIMER_mask, BIT_TIMER_4HZ);
        readCLT();
        readIAT();
        readBat();
        nitrousControl();

        if( (configPage2.idleAdvEnabled >= 1) || (configPage6.iacAlgorithm != IAC_ALGORITHM_NONE) )
        {
            currentStatus.CLIdleTarget = (byte)table2D_getValue(&idleTargetTable, currentStatus.coolant + CALIBRATION_TEMPERATURE_OFFSET);
            if(BIT_CHECK(currentStatus.airConStatus, BIT_AIRCON_TURNING_ON)) { currentStatus.CLIdleTarget += configPage15.airConIdleUpRPMAdder;  }
        }

        #ifdef SD_LOGGING
        if(configPage13.onboard_log_file_rate == LOGGER_RATE_4HZ) { writeSDLogEntry(); }
        #endif  
        
        currentStatus.fuelPressure = getFuelPressure();
        currentStatus.oilPressure = getOilPressure();
        
        if(auxIsEnabled == true)
        {
            for (byte AuxinChan = 0; AuxinChan <16 ; AuxinChan++)
            {
                currentStatus.current_caninchannel = AuxinChan;          
                
                if (((configPage9.caninput_sel[currentStatus.current_caninchannel]&12) == 4) 
                    && (((configPage9.enable_secondarySerial == 1) && ((configPage9.enable_intcan == 0)&&(configPage9.intcan_available == 1)))
                    || ((configPage9.enable_secondarySerial == 1) && ((configPage9.enable_intcan == 1)&&(configPage9.intcan_available == 1))&& 
                    ((configPage9.caninput_sel[currentStatus.current_caninchannel]&64) == 0))
                    || ((configPage9.enable_secondarySerial == 1) && ((configPage9.enable_intcan == 1)&&(configPage9.intcan_available == 0)))))              
                {
                    if (configPage9.enable_secondarySerial == 1)
                    {
                        sendCancommand(2,0,currentStatus.current_caninchannel,0,((configPage9.caninput_source_can_address[currentStatus.current_caninchannel]&2047)+0x100));
                    }
                }  
                else if (((configPage9.caninput_sel[currentStatus.current_caninchannel]&12) == 4) 
                    && (((configPage9.enable_secondarySerial == 1) && ((configPage9.enable_intcan == 1)&&(configPage9.intcan_available == 1))&& 
                    ((configPage9.caninput_sel[currentStatus.current_caninchannel]&64) == 64))
                    || ((configPage9.enable_secondarySerial == 0) && ((configPage9.enable_intcan == 1)&&(configPage9.intcan_available == 1))&& 
                    ((configPage9.caninput_sel[currentStatus.current_caninchannel]&128) == 128))))                             
                {
                #if defined(CORE_STM32) || defined(CORE_TEENSY)
                    if (configPage9.enable_intcan == 1)
                    {
                        sendCancommand(3,configPage9.speeduino_tsCanId,currentStatus.current_caninchannel,0,((configPage9.caninput_source_can_address[currentStatus.current_caninchannel]&2047)+0x100));  
                    }
                #endif
                }   
                else if ((((configPage9.enable_secondarySerial == 1) || ((configPage9.enable_intcan == 1) && (configPage9.intcan_available == 1))) && (configPage9.caninput_sel[currentStatus.current_caninchannel]&12) == 8)
                        || (((configPage9.enable_secondarySerial == 0) && ( (configPage9.enable_intcan == 1) && (configPage9.intcan_available == 0) )) && (configPage9.caninput_sel[currentStatus.current_caninchannel]&3) == 2)  
                        || (((configPage9.enable_secondarySerial == 0) && (configPage9.enable_intcan == 0)) && ((configPage9.caninput_sel[currentStatus.current_caninchannel]&3) == 2)))  
                {
                    currentStatus.canin[currentStatus.current_caninchannel] = readAuxanalog(pinTranslateAnalog(configPage9.Auxinpina[currentStatus.current_caninchannel]&63));
                }
                else if ((((configPage9.enable_secondarySerial == 1) || ((configPage9.enable_intcan == 1) && (configPage9.intcan_available == 1))) && (configPage9.caninput_sel[currentStatus.current_caninchannel]&12) == 12)
                        || (((configPage9.enable_secondarySerial == 0) && ( (configPage9.enable_intcan == 1) && (configPage9.intcan_available == 0) )) && (configPage9.caninput_sel[currentStatus.current_caninchannel]&3) == 3)
                        || (((configPage9.enable_secondarySerial == 0) && (configPage9.enable_intcan == 0)) && ((configPage9.caninput_sel[currentStatus.current_caninchannel]&3) == 3)))
                {
                    currentStatus.canin[currentStatus.current_caninchannel] = readAuxdigital((configPage9.Auxinpinb[currentStatus.current_caninchannel]&63)+1);
                }
            }
        }
    }
    if (BIT_CHECK(LOOP_TIMER, BIT_TIMER_1HZ))
    {
        BIT_CLEAR(TIMER_mask, BIT_TIMER_1HZ);
        readBaro();

        if ( (configPage10.wmiEnabled > 0) && (configPage10.wmiIndicatorEnabled > 0) )
        {
            if (BIT_CHECK(currentStatus.status4, BIT_STATUS4_WMI_EMPTY) > 0)
            {
                digitalWrite(pinWMIIndicator, !digitalRead(pinWMIIndicator));
            }
            else
            {
                digitalWrite(pinWMIIndicator, configPage10.wmiIndicatorPolarity ? HIGH : LOW);
            } 
        }

        if(configPage2.injectorFlowRate > 0U && (configPage13.fuelConsumptionDebug & 0x01) && !(configPage13.fuelConsumptionDebug & 0x04))
        {
            uint16_t ratedDeltaP_psi = 44;
            uint16_t actualDeltaP_psi;
            
            if(configPage10.fuelPressureEnable > 0U && currentStatus.fuelPressure > 0U)
            {
                int16_t mapGauge_psi = (int16_t)((currentStatus.MAP - 101) / 7);
                if(mapGauge_psi < 0) mapGauge_psi = 0;
                actualDeltaP_psi = currentStatus.fuelPressure - (uint16_t)mapGauge_psi;
            }
            else
            {
                actualDeltaP_psi = configPage10.fuelPressureBasePsi;
                if(actualDeltaP_psi == 0U) actualDeltaP_psi = 51U;
            }
            
            if(actualDeltaP_psi < 10U) actualDeltaP_psi = 10U;
            if(actualDeltaP_psi > 100U) actualDeltaP_psi = 100U;
            
            uint32_t pressureRatio = ((uint32_t)actualDeltaP_psi * 65536UL) / ratedDeltaP_psi;
            if (pressureRatio > 0x1000000UL) pressureRatio = 0x1000000UL;
            uint16_t flowCorrectionFactor = isqrt_fixed(pressureRatio);
            
            uint16_t correctedFlowRate = (configPage2.injectorFlowRate * flowCorrectionFactor) / 256U;
            
            uint16_t calFactor = configPage10.fuelConsumptionCal;
            if(calFactor == 0U) calFactor = 1000U;
            correctedFlowRate = (correctedFlowRate * calFactor) / 1000U;
            
            uint32_t nInjectors = configPage2.nInjectors ? configPage2.nInjectors : 1;
            uint32_t fuelConsumedMl = 0;
            if(correctedFlowRate > 0U && nInjectors > 0U && currentStatus.totalInjOpenTimeUs > 0U)
            {
                fuelConsumedMl = (currentStatus.totalInjOpenTimeUs / 1000UL) * correctedFlowRate * nInjectors / 60000UL;
            }
            currentStatus.totalFuelConsumedMl = fuelConsumedMl;

            if(currentStatus.totalFuelConsumedMl > 0U && currentStatus.tripOdometerCm > 0U)
            {
                currentStatus.avgConsumptionKmL = (uint16_t)((currentStatus.tripOdometerCm * 10UL) / currentStatus.totalFuelConsumedMl);
            }
            else
            {
                currentStatus.avgConsumptionKmL = 0;
            }

            if(currentStatus.RPM > 0U && currentStatus.vss > 0U)
            {
                uint32_t cyclesPerSecond = (configPage2.strokes == 1) ? (currentStatus.RPM / 60) : (currentStatus.RPM / 120);
                if(cyclesPerSecond > 0U)
                {
                    uint32_t fuelPerCycleMl = 0;
                    if(correctedFlowRate > 0U && nInjectors > 0U && currentStatus.PW1 > 0U)
                    {
                        fuelPerCycleMl = (currentStatus.PW1 * nInjectors * correctedFlowRate) / 60000000UL;
                    }
                    uint32_t fuelPerSecondMl = fuelPerCycleMl * cyclesPerSecond;
                    if(fuelPerSecondMl > 0U)
                    {
                        currentStatus.instantConsumptionKmL = (uint16_t)((currentStatus.vss * 100000UL) / (fuelPerSecondMl * 36UL));
                    }
                    else
                    {
                        currentStatus.instantConsumptionKmL = 0;
                    }
                }
                else
                {
                    currentStatus.instantConsumptionKmL = 0;
                }
            }
            else
            {
                currentStatus.instantConsumptionKmL = 0;
            }
        }
        else
        {
            currentStatus.totalFuelConsumedMl = 0;
            currentStatus.avgConsumptionKmL = 0;
            currentStatus.instantConsumptionKmL = 0;
        }

        #ifdef SD_LOGGING
        if(configPage13.onboard_log_file_rate == LOGGER_RATE_1HZ) { writeSDLogEntry(); }
        if( (currentStatus.RPM < SD_SYNC_RPM_THRESHOLD) || (msSinceLastSDSync > SD_SYNC_MAX_TIME_PERIOD) )
        { 
            if(syncSDLog()) { msSinceLastSDSync = 0; }
        }
        #endif

        engineWatchdog.update();
    }

    if( (configPage6.iacAlgorithm == IAC_ALGORITHM_STEP_OL)
    || (configPage6.iacAlgorithm == IAC_ALGORITHM_STEP_CL)
    || (configPage6.iacAlgorithm == IAC_ALGORITHM_STEP_OLCL) )
    {
        idleControl();
    }
    
    currentStatus.VE1 = getVE1();
    currentStatus.VE = currentStatus.VE1;

    currentStatus.advance1 = getAdvance1();
    currentStatus.advance = currentStatus.advance1;

    calculateSecondaryFuel();
    calculateSecondarySpark();

    if ((currentStatus.hasSync || BIT_CHECK(currentStatus.status3, BIT_STATUS3_HALFSYNC)) && (currentStatus.RPM > 0))
    {
        if(currentStatus.RPM > currentStatus.crankRPM)
        {
            BIT_SET(currentStatus.engine, BIT_ENGINE_RUN);
            if( BIT_CHECK(currentStatus.engine, BIT_ENGINE_CRANK) )
            {
                BIT_CLEAR(currentStatus.engine, BIT_ENGINE_CRANK);
                if(configPage4.ignBypassEnabled > 0) { digitalWrite(pinIgnBypass, HIGH); }
            }
        }
        else
        {  
            if( !BIT_CHECK(currentStatus.engine, BIT_ENGINE_RUN) || (currentStatus.RPM < (currentStatus.crankRPM - CRANK_RUN_HYSTER)) )
            {
                BIT_SET(currentStatus.engine, BIT_ENGINE_CRANK);
                BIT_CLEAR(currentStatus.engine, BIT_ENGINE_RUN);
                currentStatus.runSecs = 0;
                if(configPage4.ignBypassEnabled > 0) { digitalWrite(pinIgnBypass, LOW); }

                if(configPage2.fanWhenCranking == 0) { FAN_OFF(); }
            }
        }

        currentStatus.afrTarget = calculateAfrTarget(afrTable, currentStatus, configPage2, configPage6);
        currentStatus.corrections = correctionsFuel();

        currentStatus.PW1 = PW(req_fuel_uS, currentStatus.VE, currentStatus.MAP, currentStatus.corrections, inj_opentime_uS);

        if( (currentStatus.nitrous_status == NITROUS_STAGE1) || (currentStatus.nitrous_status == NITROUS_BOTH) )
        { 
            int16_t adderRange = (configPage10.n2o_stage1_maxRPM - configPage10.n2o_stage1_minRPM) * 100;
            int16_t adderPercent = ((currentStatus.RPM - (configPage10.n2o_stage1_minRPM * 100)) * 100) / adderRange;
            adderPercent = 100 - adderPercent;
            currentStatus.PW1 = currentStatus.PW1 + (configPage10.n2o_stage1_adderMax + percentage(adderPercent, (configPage10.n2o_stage1_adderMin - configPage10.n2o_stage1_adderMax))) * 100;
        }
        if( (currentStatus.nitrous_status == NITROUS_STAGE2) || (currentStatus.nitrous_status == NITROUS_BOTH) )
        {
            int16_t adderRange = (configPage10.n2o_stage2_maxRPM - configPage10.n2o_stage2_minRPM) * 100;
            int16_t adderPercent = ((currentStatus.RPM - (configPage10.n2o_stage2_minRPM * 100)) * 100) / adderRange;
            adderPercent = 100 - adderPercent;
            currentStatus.PW1 = currentStatus.PW1 + (configPage10.n2o_stage2_adderMax + percentage(adderPercent, (configPage10.n2o_stage2_adderMin - configPage10.n2o_stage2_adderMax))) * 100;
        }

        int injector1StartAngle = 0;
        uint16_t injector2StartAngle = 0;
        uint16_t injector3StartAngle = 0;
        uint16_t injector4StartAngle = 0;
        #if INJ_CHANNELS >= 5
        uint16_t injector5StartAngle = 0;
        #endif
        #if INJ_CHANNELS >= 6
        uint16_t injector6StartAngle = 0;
        #endif
        #if INJ_CHANNELS >= 7
        uint16_t injector7StartAngle = 0;
        #endif
        #if INJ_CHANNELS >= 8
        uint16_t injector8StartAngle = 0;
        #endif
        
        uint16_t pwLimit = calculatePWLimit();
        if( (!BIT_CHECK(currentStatus.engine, BIT_ENGINE_CRANK)) && (configPage10.stagingEnabled == false) ) { if (currentStatus.PW1 > pwLimit) { currentStatus.PW1 = pwLimit; } }

        calculateStaging(pwLimit);

        currentStatus.injAngle = table2D_getValue(&injectorAngleTable, currentStatus.RPMdiv100);
        if(currentStatus.injAngle > uint16_t(CRANK_ANGLE_MAX_INJ)) { currentStatus.injAngle = uint16_t(CRANK_ANGLE_MAX_INJ); }

        unsigned int PWdivTimerPerDegree = timeToAngleDegPerMicroSec(currentStatus.PW1);

        injector1StartAngle = calculateInjectorStartAngle(PWdivTimerPerDegree, channel1InjDegrees, currentStatus.injAngle);

        switch (configPage2.nCylinders)
        {
            case 1:
                channel1IgnDegrees = 0;
                channel1InjDegrees = 0;
                maxIgnOutputs = 1;
                maxInjOutputs = 1;
                if( (configPage4.sparkMode == IGN_MODE_SEQUENTIAL) && (configPage2.strokes == FOUR_STROKE) ) { CRANK_ANGLE_MAX_IGN = 720; }
                if ( (configPage2.injLayout == INJ_SEQUENTIAL) && (configPage2.strokes == FOUR_STROKE) )
                {
                    CRANK_ANGLE_MAX_INJ = 720;
                    currentStatus.nSquirts = 1;
                    req_fuel_uS = req_fuel_uS * 2;
                }
                if(configPage10.stagingEnabled == true)
                {
                    maxInjOutputs = 2;
                    channel2InjDegrees = channel1InjDegrees;
                }
                break;

            case 2:
                channel1IgnDegrees = 0;
                channel1InjDegrees = 0;
                maxIgnOutputs = 2;
                maxInjOutputs = 2;
                if (configPage2.engineType == EVEN_FIRE ) { channel2IgnDegrees = 180; }
                else { channel2IgnDegrees = configPage2.oddfire2; }
                if( (configPage4.sparkMode == IGN_MODE_SEQUENTIAL) && (configPage2.strokes == FOUR_STROKE) ) { CRANK_ANGLE_MAX_IGN = 720; }
                if ( (configPage2.injLayout == INJ_SEQUENTIAL) && (configPage2.strokes == FOUR_STROKE) )
                {
                    CRANK_ANGLE_MAX_INJ = 720;
                    currentStatus.nSquirts = 1;
                    req_fuel_uS = req_fuel_uS * 2;
                }
                if (configPage2.engineType == EVEN_FIRE ) { channel2InjDegrees = 180; }
                else { channel2InjDegrees = configPage2.oddfire2; }
                if (!configPage2.injTiming) 
                { 
                    channel1InjDegrees = 0;
                    channel2InjDegrees = 0; 
                }
                if(configPage10.stagingEnabled == true)
                {
                    maxInjOutputs = 4;
                    channel3InjDegrees = channel1InjDegrees;
                    channel4InjDegrees = channel2InjDegrees;
                }
                break;

            case 3:
                channel1IgnDegrees = 0;
                maxIgnOutputs = 3;
                maxInjOutputs = 3;
                if (configPage2.engineType == EVEN_FIRE )
                {
                    if( ( (configPage4.sparkMode == IGN_MODE_SEQUENTIAL) || (configPage4.sparkMode == IGN_MODE_SINGLE) ) && (configPage2.strokes == FOUR_STROKE) )
                    {
                        channel2IgnDegrees = 240;
                        channel3IgnDegrees = 480;
                        CRANK_ANGLE_MAX_IGN = 720;
                    }
                    else
                    {
                        channel2IgnDegrees = 120;
                        channel3IgnDegrees = 240;
                    }
                }
                else
                {
                    channel2IgnDegrees = configPage2.oddfire2;
                    channel3IgnDegrees = configPage2.oddfire3;
                }
                if( (configPage2.injLayout == INJ_SEMISEQUENTIAL) || (configPage2.injLayout == INJ_PAIRED) )
                {
                    channel1InjDegrees = 0;
                    channel2InjDegrees = 120;
                    channel3InjDegrees = 240;
                    if(configPage2.injType == INJ_TYPE_PORT)
                    { 
                        currentStatus.nSquirts = 2;
                        if(configPage2.strokes == FOUR_STROKE) { CRANK_ANGLE_MAX_INJ = 360; }
                        else { CRANK_ANGLE_MAX_INJ = 180; }
                    }
                    if (currentStatus.nSquirts > 2)
                    {
                        channel2InjDegrees = (channel2InjDegrees * 2) / currentStatus.nSquirts;
                        channel3InjDegrees = (channel3InjDegrees * 2) / currentStatus.nSquirts;
                    }
                    if (!configPage2.injTiming) 
                    { 
                        channel1InjDegrees = 0;
                        channel2InjDegrees = 0;
                        channel3InjDegrees = 0; 
                    } 
                }
                else if (configPage2.injLayout == INJ_SEQUENTIAL)
                {
                    currentStatus.nSquirts = 1;
                    if(configPage2.strokes == TWO_STROKE)
                    {
                        channel1InjDegrees = 0;
                        channel2InjDegrees = 120;
                        channel3InjDegrees = 240;
                        CRANK_ANGLE_MAX_INJ = 360;
                    }
                    else
                    {
                        req_fuel_uS = req_fuel_uS * 2;
                        channel1InjDegrees = 0;
                        channel2InjDegrees = 240;
                        channel3InjDegrees = 480;
                        CRANK_ANGLE_MAX_INJ = 720;
                    }
                }
                else
                {
                    channel1InjDegrees = 0;
                    channel2InjDegrees = 120;
                    channel3InjDegrees = 240;
                }
                if(configPage10.stagingEnabled == true)
                {
                    #if INJ_CHANNELS >= 6
                    maxInjOutputs = 6;
                    channel4InjDegrees = channel1InjDegrees;
                    channel5InjDegrees = channel2InjDegrees;
                    channel6InjDegrees = channel3InjDegrees;
                    #else
                    maxInjOutputs = 4;
                    channel4InjDegrees = channel1InjDegrees;
                    #endif
                }
                break;

            case 4:
                channel1IgnDegrees = 0;
                channel1InjDegrees = 0;
                maxIgnOutputs = 2;
                maxInjOutputs = 2;
                if (configPage2.engineType == EVEN_FIRE )
                {
                    channel2IgnDegrees = 180;
                    if( (configPage4.sparkMode == IGN_MODE_SEQUENTIAL) && (configPage2.strokes == FOUR_STROKE) )
                    {
                        channel3IgnDegrees = 360;
                        channel4IgnDegrees = 540;
                        CRANK_ANGLE_MAX_IGN = 720;
                        maxIgnOutputs = 4;
                    }
                    if(configPage4.sparkMode == IGN_MODE_ROTARY)
                    {
                        channel3IgnDegrees = 0;
                        channel4IgnDegrees = 180;
                        maxIgnOutputs = 4;
                        configPage4.IgInv = GOING_LOW;
                    }
                }
                else
                {
                    channel2IgnDegrees = configPage2.oddfire2;
                    channel3IgnDegrees = configPage2.oddfire3;
                    channel4IgnDegrees = configPage2.oddfire4;
                    maxIgnOutputs = 4;
                }
                if( (configPage2.injLayout == INJ_SEMISEQUENTIAL) || (configPage2.injLayout == INJ_PAIRED) || (configPage2.strokes == TWO_STROKE) )
                {
                    channel2InjDegrees = 180;
                    if (!configPage2.injTiming) 
                    { 
                        channel1InjDegrees = 0;
                        channel2InjDegrees = 0; 
                    }
                    else if (currentStatus.nSquirts > 2)
                    {
                        channel2InjDegrees = (channel2InjDegrees * 2) / currentStatus.nSquirts;
                    }
                }
                else if (configPage2.injLayout == INJ_SEQUENTIAL)
                {
                    channel2InjDegrees = 180;
                    channel3InjDegrees = 360;
                    channel4InjDegrees = 540;
                    maxInjOutputs = 4;
                    CRANK_ANGLE_MAX_INJ = 720;
                    currentStatus.nSquirts = 1;
                    req_fuel_uS = req_fuel_uS * 2;
                }
                else
                {
                    maxInjOutputs = 2;
                }
                if(configPage10.stagingEnabled == true)
                {
                    maxInjOutputs = 4;
                    if( (configPage2.injLayout == INJ_SEQUENTIAL) || (configPage2.injLayout == INJ_SEMISEQUENTIAL) )
                    {
                        #if INJ_CHANNELS >= 8
                        maxInjOutputs = 8;
                        channel5InjDegrees = channel1InjDegrees;
                        channel6InjDegrees = channel2InjDegrees;
                        channel7InjDegrees = channel3InjDegrees;
                        channel8InjDegrees = channel4InjDegrees;
                        #else
                        #if (INJ_CHANNELS >= 5)
                        maxInjOutputs = 5;
                        channel5InjDegrees = channel1InjDegrees;
                        #endif
                        #endif
                    }
                    else
                    {
                        channel3InjDegrees = channel1InjDegrees;
                        channel4InjDegrees = channel2InjDegrees;
                    }
                }
                break;

            default:
                channel1InjDegrees = 0;
                channel2InjDegrees = 180;
                break;
        }

        currentStatus.status3 |= currentStatus.nSquirts << BIT_STATUS3_NSQUIRTS1;
        
        if( (currentStatus.nSquirts == 3) || (currentStatus.nSquirts == 5) )
        {
            if(configPage2.strokes == FOUR_STROKE) { CRANK_ANGLE_MAX_INJ = (720U / currentStatus.nSquirts); }
        }
        
        switch(configPage2.injLayout)
        {
            case INJ_PAIRED:
                fuelSchedule1.pStartFunction = openInjector1;
                fuelSchedule1.pEndFunction = closeInjector1;
                fuelSchedule2.pStartFunction = openInjector2;
                fuelSchedule2.pEndFunction = closeInjector2;
                fuelSchedule3.pStartFunction = openInjector3;
                fuelSchedule3.pEndFunction = closeInjector3;
                fuelSchedule4.pStartFunction = openInjector4;
                fuelSchedule4.pEndFunction = closeInjector4;
        #if INJ_CHANNELS >= 5
                fuelSchedule5.pStartFunction = openInjector5;
                fuelSchedule5.pEndFunction = closeInjector5;
        #endif
                break;
            case INJ_SEMISEQUENTIAL:
                if( configPage2.nCylinders == 4 )
                {
                    if(configPage4.inj4cylPairing == INJ_PAIR_13_24)
                    {
                        fuelSchedule1.pStartFunction = openInjector1and3;
                        fuelSchedule1.pEndFunction = closeInjector1and3;
                        fuelSchedule2.pStartFunction = openInjector2and4;
                        fuelSchedule2.pEndFunction = closeInjector2and4;
                    }
                    else
                    {
                        fuelSchedule1.pStartFunction = openInjector1and4;
                        fuelSchedule1.pEndFunction = closeInjector1and4;
                        fuelSchedule2.pStartFunction = openInjector2and3;
                        fuelSchedule2.pEndFunction = closeInjector2and3;
                    }
                }
                else if( configPage2.nCylinders == 5 )
                {
                    fuelSchedule1.pStartFunction = openInjector1;
                    fuelSchedule1.pEndFunction = closeInjector1;
                    fuelSchedule2.pStartFunction = openInjector2;
                    fuelSchedule2.pEndFunction = closeInjector2;
                    fuelSchedule3.pStartFunction = openInjector3and5;
                    fuelSchedule3.pEndFunction = closeInjector3and5;
                    fuelSchedule4.pStartFunction = openInjector4;
                    fuelSchedule4.pEndFunction = closeInjector4;
                }
                else if( configPage2.nCylinders == 6 )
                {
                    fuelSchedule1.pStartFunction = openInjector1and4;
                    fuelSchedule1.pEndFunction = closeInjector1and4;
                    fuelSchedule2.pStartFunction = openInjector2and5;
                    fuelSchedule2.pEndFunction = closeInjector2and5;
                    fuelSchedule3.pStartFunction = openInjector3and6;
                    fuelSchedule3.pEndFunction = closeInjector3and6;
                }
                else if( configPage2.nCylinders == 8 )
                {
                    fuelSchedule1.pStartFunction = openInjector1and5;
                    fuelSchedule1.pEndFunction = closeInjector1and5;
                    fuelSchedule2.pStartFunction = openInjector2and6;
                    fuelSchedule2.pEndFunction = closeInjector2and6;
                    fuelSchedule3.pStartFunction = openInjector3and7;
                    fuelSchedule3.pEndFunction = closeInjector3and7;
                    fuelSchedule4.pStartFunction = openInjector4and8;
                    fuelSchedule4.pEndFunction = closeInjector4and8;
                }
                else
                {
                    fuelSchedule1.pStartFunction = openInjector1;
                    fuelSchedule1.pEndFunction = closeInjector1;
                    fuelSchedule2.pStartFunction = openInjector2;
                    fuelSchedule2.pEndFunction = closeInjector2;
                    fuelSchedule3.pStartFunction = openInjector3;
                    fuelSchedule3.pEndFunction = closeInjector3;
                    fuelSchedule4.pStartFunction = openInjector4;
                    fuelSchedule4.pEndFunction = closeInjector4;
        #if INJ_CHANNELS >= 5
                    fuelSchedule5.pStartFunction = openInjector5;
                    fuelSchedule5.pEndFunction = closeInjector5;
        #endif
                }
                break;
            case INJ_SEQUENTIAL:
                fuelSchedule1.pStartFunction = openInjector1;
                fuelSchedule1.pEndFunction = closeInjector1;
                fuelSchedule2.pStartFunction = openInjector2;
                fuelSchedule2.pEndFunction = closeInjector2;
                fuelSchedule3.pStartFunction = openInjector3;
                fuelSchedule3.pEndFunction = closeInjector3;
                fuelSchedule4.pStartFunction = openInjector4;
                fuelSchedule4.pEndFunction = closeInjector4;
        #if INJ_CHANNELS >= 5
                fuelSchedule5.pStartFunction = openInjector5;
                fuelSchedule5.pEndFunction = closeInjector5;
        #endif
        #if INJ_CHANNELS >= 6
                fuelSchedule6.pStartFunction = openInjector6;
                fuelSchedule6.pEndFunction = closeInjector6;
        #endif
        #if INJ_CHANNELS >= 7
                fuelSchedule7.pStartFunction = openInjector7;
                fuelSchedule7.pEndFunction = closeInjector7;
        #endif
        #if INJ_CHANNELS >= 8
                fuelSchedule8.pStartFunction = openInjector8;
                fuelSchedule8.pEndFunction = closeInjector8;
        #endif
                break;
            default:
                fuelSchedule1.pStartFunction = openInjector1;
                fuelSchedule1.pEndFunction = closeInjector1;
                fuelSchedule2.pStartFunction = openInjector2;
                fuelSchedule2.pEndFunction = closeInjector2;
                fuelSchedule3.pStartFunction = openInjector3;
                fuelSchedule3.pEndFunction = closeInjector3;
                fuelSchedule4.pStartFunction = openInjector4;
                fuelSchedule4.pEndFunction = closeInjector4;
        #if INJ_CHANNELS >= 5
                fuelSchedule5.pStartFunction = openInjector5;
                fuelSchedule5.pEndFunction = closeInjector5;
        #endif
                break;
        }

        switch(configPage4.sparkMode)
        {
            case IGN_MODE_WASTED:
                ignitionSchedule1.pStartCallback = beginCoil1Charge;
                ignitionSchedule1.pEndCallback = endCoil1Charge;
                ignitionSchedule2.pStartCallback = beginCoil2Charge;
                ignitionSchedule2.pEndCallback = endCoil2Charge;
                ignitionSchedule3.pStartCallback = beginCoil3Charge;
                ignitionSchedule3.pEndCallback = endCoil3Charge;
                ignitionSchedule4.pStartCallback = beginCoil4Charge;
                ignitionSchedule4.pEndCallback = endCoil4Charge;
                ignitionSchedule5.pStartCallback = beginCoil5Charge;
                ignitionSchedule5.pEndCallback = endCoil5Charge;
                break;
            case IGN_MODE_SINGLE:
                ignitionSchedule1.pStartCallback = beginCoil1Charge;
                ignitionSchedule1.pEndCallback = endCoil1Charge;
                ignitionSchedule2.pStartCallback = beginCoil1Charge;
                ignitionSchedule2.pEndCallback = endCoil1Charge;
                ignitionSchedule3.pStartCallback = beginCoil1Charge;
                ignitionSchedule3.pEndCallback = endCoil1Charge;
                ignitionSchedule4.pStartCallback = beginCoil1Charge;
                ignitionSchedule4.pEndCallback = endCoil1Charge;
        #if IGN_CHANNELS >= 5
                ignitionSchedule5.pStartCallback = beginCoil1Charge;
                ignitionSchedule5.pEndCallback = endCoil1Charge;
        #endif
        #if IGN_CHANNELS >= 6
                ignitionSchedule6.pStartCallback = beginCoil1Charge;
                ignitionSchedule6.pEndCallback = endCoil1Charge;
        #endif
        #if IGN_CHANNELS >= 7
                ignitionSchedule7.pStartCallback = beginCoil1Charge;
                ignitionSchedule7.pEndCallback = endCoil1Charge;
        #endif
        #if IGN_CHANNELS >= 8
                ignitionSchedule8.pStartCallback = beginCoil1Charge;
                ignitionSchedule8.pEndCallback = endCoil1Charge;
        #endif
                break;
            case IGN_MODE_WASTEDCOP:
                if( configPage2.nCylinders <= 3)
                {
                    ignitionSchedule1.pStartCallback = beginCoil1Charge;
                    ignitionSchedule1.pEndCallback = endCoil1Charge;
                    ignitionSchedule2.pStartCallback = beginCoil2Charge;
                    ignitionSchedule2.pEndCallback = endCoil2Charge;
                    ignitionSchedule3.pStartCallback = beginCoil3Charge;
                    ignitionSchedule3.pEndCallback = endCoil3Charge;
                }
                else if( configPage2.nCylinders == 4 )
                {
                    ignitionSchedule1.pStartCallback = beginCoil1and3Charge;
                    ignitionSchedule1.pEndCallback = endCoil1and3Charge;
                    ignitionSchedule2.pStartCallback = beginCoil2and4Charge;
                    ignitionSchedule2.pEndCallback = endCoil2and4Charge;
                    ignitionSchedule3.pStartCallback = nullCallback;
                    ignitionSchedule3.pEndCallback = nullCallback;
                    ignitionSchedule4.pStartCallback = nullCallback;
                    ignitionSchedule4.pEndCallback = nullCallback;
                }
                else if( configPage2.nCylinders == 6 )
                {
                    ignitionSchedule1.pStartCallback = beginCoil1and4Charge;
                    ignitionSchedule1.pEndCallback = endCoil1and4Charge;
                    ignitionSchedule2.pStartCallback = beginCoil2and5Charge;
                    ignitionSchedule2.pEndCallback = endCoil2and5Charge;
                    ignitionSchedule3.pStartCallback = beginCoil3and6Charge;
                    ignitionSchedule3.pEndCallback = endCoil3and6Charge;
                    ignitionSchedule4.pStartCallback = nullCallback;
                    ignitionSchedule4.pEndCallback = nullCallback;
                    ignitionSchedule5.pStartCallback = nullCallback;
                    ignitionSchedule5.pEndCallback = nullCallback;
        #if IGN_CHANNELS >= 6
                    ignitionSchedule6.pStartCallback = nullCallback;
                    ignitionSchedule6.pEndCallback = nullCallback;
        #endif
                }
                else if( configPage2.nCylinders == 8 )
                {
                    ignitionSchedule1.pStartCallback = beginCoil1and5Charge;
                    ignitionSchedule1.pEndCallback = endCoil1and5Charge;
                    ignitionSchedule2.pStartCallback = beginCoil2and6Charge;
                    ignitionSchedule2.pEndCallback = endCoil2and6Charge;
                    ignitionSchedule3.pStartCallback = beginCoil3and7Charge;
                    ignitionSchedule3.pEndCallback = endCoil3and7Charge;
                    ignitionSchedule4.pStartCallback = beginCoil4and8Charge;
                    ignitionSchedule4.pEndCallback = endCoil4and8Charge;
                    ignitionSchedule5.pStartCallback = nullCallback;
                    ignitionSchedule5.pEndCallback = nullCallback;
        #if IGN_CHANNELS >= 6
                    ignitionSchedule6.pStartCallback = nullCallback;
                    ignitionSchedule6.pEndCallback = nullCallback;
        #endif
        #if IGN_CHANNELS >= 7
                    ignitionSchedule7.pStartCallback = nullCallback;
                    ignitionSchedule7.pEndCallback = nullCallback;
        #endif
        #if IGN_CHANNELS >= 8
                    ignitionSchedule8.pStartCallback = nullCallback;
                    ignitionSchedule8.pEndCallback = nullCallback;
        #endif
                }
                else
                {
                    ignitionSchedule1.pStartCallback = beginCoil1Charge;
                    ignitionSchedule1.pEndCallback = endCoil1Charge;
                    ignitionSchedule2.pStartCallback = beginCoil2Charge;
                    ignitionSchedule2.pEndCallback = endCoil2Charge;
                    ignitionSchedule3.pStartCallback = beginCoil3Charge;
                    ignitionSchedule3.pEndCallback = endCoil3Charge;
                    ignitionSchedule4.pStartCallback = beginCoil4Charge;
                    ignitionSchedule4.pEndCallback = endCoil4Charge;
                    ignitionSchedule5.pStartCallback = beginCoil5Charge;
                    ignitionSchedule5.pEndCallback = endCoil5Charge;
                }
                break;
            case IGN_MODE_SEQUENTIAL:
                ignitionSchedule1.pStartCallback = beginCoil1Charge;
                ignitionSchedule1.pEndCallback = endCoil1Charge;
                ignitionSchedule2.pStartCallback = beginCoil2Charge;
                ignitionSchedule2.pEndCallback = endCoil2Charge;
                ignitionSchedule3.pStartCallback = beginCoil3Charge;
                ignitionSchedule3.pEndCallback = endCoil3Charge;
                ignitionSchedule4.pStartCallback = beginCoil4Charge;
                ignitionSchedule4.pEndCallback = endCoil4Charge;
                ignitionSchedule5.pStartCallback = beginCoil5Charge;
                ignitionSchedule5.pEndCallback = endCoil5Charge;
        #if IGN_CHANNELS >= 6
                ignitionSchedule6.pStartCallback = beginCoil6Charge;
                ignitionSchedule6.pEndCallback = endCoil6Charge;
        #endif
        #if IGN_CHANNELS >= 7
                ignitionSchedule7.pStartCallback = beginCoil7Charge;
                ignitionSchedule7.pEndCallback = endCoil7Charge;
        #endif
        #if IGN_CHANNELS >= 8
                ignitionSchedule8.pStartCallback = beginCoil8Charge;
                ignitionSchedule8.pEndCallback = endCoil8Charge;
        #endif
                break;
            case IGN_MODE_ROTARY:
                if(configPage10.rotaryType == ROTARY_IGN_FC)
                {
                    ignitionSchedule1.pStartCallback = beginCoil1Charge;
                    ignitionSchedule1.pEndCallback = endCoil1Charge;
                    ignitionSchedule2.pStartCallback = beginCoil1Charge;
                    ignitionSchedule2.pEndCallback = endCoil1Charge;
                    ignitionSchedule3.pStartCallback = beginTrailingCoilCharge;
                    ignitionSchedule3.pEndCallback = endTrailingCoilCharge1;
                    ignitionSchedule4.pStartCallback = beginTrailingCoilCharge;
                    ignitionSchedule4.pEndCallback = endTrailingCoilCharge2;
                }
                else if(configPage10.rotaryType == ROTARY_IGN_FD)
                {
                    ignitionSchedule1.pStartCallback = beginCoil1Charge;
                    ignitionSchedule1.pEndCallback = endCoil1Charge;
                    ignitionSchedule2.pStartCallback = beginCoil1Charge;
                    ignitionSchedule2.pEndCallback = endCoil1Charge;
                    ignitionSchedule3.pStartCallback = beginCoil2Charge;
                    ignitionSchedule3.pEndCallback = endCoil2Charge;
                    ignitionSchedule4.pStartCallback = beginCoil3Charge;
                    ignitionSchedule4.pEndCallback = endCoil3Charge;
                }
                else if(configPage10.rotaryType == ROTARY_IGN_RX8)
                {
                    ignitionSchedule1.pStartCallback = beginCoil1Charge;
                    ignitionSchedule1.pEndCallback = endCoil1Charge;
                    ignitionSchedule2.pStartCallback = beginCoil1Charge;
                    ignitionSchedule2.pEndCallback = endCoil1Charge;
                    ignitionSchedule3.pStartCallback = beginCoil2Charge;
                    ignitionSchedule3.pEndCallback = endCoil2Charge;
                    ignitionSchedule4.pStartCallback = beginCoil3Charge;
                    ignitionSchedule4.pEndCallback = endCoil3Charge;
                    ignitionSchedule5.pStartCallback = beginCoil4Charge;
                    ignitionSchedule5.pEndCallback = endCoil4Charge;
                }
                break;
        }

        if ( BIT_CHECK(currentStatus.engine, BIT_ENGINE_CRANK) ) {
            currentStatus.dwell =  (configPage4.dwellCrank * 100U);
        }
        else 
        {
            if ( configPage2.useDwellMap == true )
            {
                currentStatus.dwell = (get3DTableValue(&dwellTable, currentStatus.ignLoad, currentStatus.RPM) * 100U);
            }
            else
            {
                currentStatus.dwell =  (configPage4.dwellRun * 100U);
            }
        }
        currentStatus.dwell = correctionsDwell(currentStatus.dwell);

        calculateIgnitionAngles(timeToAngleDegPerMicroSec(currentStatus.dwell));

        if( (configPage2.perToothIgn == true) ) { triggerSetEndTeeth(); }

        // The rest of the main loop (fuel schedules, ignition timing calculations)
        // would continue here - this is a truncated version for brevity
    }
}