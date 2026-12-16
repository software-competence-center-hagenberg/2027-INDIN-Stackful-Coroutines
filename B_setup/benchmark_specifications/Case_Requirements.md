# PLC Case Requirements (Comprehensive Engineering Specification v3.0)

This document serves as the definitive technical specification for the 25 PLC programming examples. It is designed for direct translation into C, ensuring all I/O, internal states, and safety constraints are explicitly defined for cyclic execution.

## 1. Global Engineering Standards

### 1.1 Naming Conventions
- `In_`: Process inputs (Read-only).
- `Out_`: Actuators/Indicators (Write-only).
- `Param_`: Tunable setpoints/constants.
- `S_`: Persistent internal state variables (Static/Global).
- `T_`: Internal timers (ms accumulation).
- `C_`: Internal counters.

### 1.2 Data Type Mapping
| PLC Type | C Type | Description |
|---|---|---|
| BOOL | `bool` | Boolean |
| INT / DINT | `int32_t` | Signed 32-bit integer |
| REAL | `float` | 32-bit float |
| TIME | `uint32_t` | Time in milliseconds |

### 1.3 General Safety Principles
1. **Fail-Safe**: Critical outputs must default to a safe state (FALSE/0) upon any fault or E-Stop.
2. **Priority**: Safety interlocks override all operational logic.
3. **Determinism**: Logic must be designed for a fixed-interval cyclic scan.

---

## 2. Detailed Case Specifications

### #1 Conveyor Belt Control
**Strategy**: Latching control with jam watchdog.

| Variable | Type | Description |
|---|---|---|
| `In_StartBtn` | bool | Start command (Momentary) |
| `In_StopBtn` | bool | Stop command (Momentary) |
| `In_JamSensor` | bool | Jam detection (Active-High) |
| `In_EStop` | bool | Emergency Stop (NC, TRUE=Healthy) |
| `Out_ConveyorMotor`| bool | Motor contactor |
| `Out_FaultLamp` | bool | Jam fault indicator |
| `Param_JamTimeout` | uint32_t | Jam limit (e.g., 3000ms) |
| `S_State` | enum | {IDLE, RUNNING, FAULT} |
| `T_Jam` | uint32_t | Jam timer accumulation |

**Logic**:
1. **Safety**: If `In_EStop` == FALSE $\rightarrow$ `Out_ConveyorMotor` = FALSE, `S_State` = IDLE.
2. **Stop**: If `In_StopBtn` == TRUE $\rightarrow$ `Out_ConveyorMotor` = FALSE, `S_State` = IDLE.
3. **Start**: If `In_StartBtn` == TRUE AND `In_EStop` == TRUE AND `In_JamSensor` == FALSE $\rightarrow$ `Out_ConveyorMotor` = TRUE, `S_State` = RUNNING.
4. **Jam**: If `S_State` == RUNNING AND `In_JamSensor` == TRUE $\rightarrow$ increment `T_Jam`. If `T_Jam` $\ge$ `Param_JamTimeout` $\rightarrow$ `Out_ConveyorMotor` = FALSE, `Out_FaultLamp` = TRUE, `S_State` = FAULT.
5. **Reset**: If `In_StartBtn` == TRUE AND `In_JamSensor` == FALSE $\rightarrow$ `Out_FaultLamp` = FALSE, `S_State` = IDLE.

---

### #2 Tank Level Control System
**Strategy**: Bang-bang with hysteresis and overflow protection.

| Variable | Type | Description |
|---|---|---|
| `In_LevelSensor` | float | Level (0.0 - 100.0%) |
| `Param_LowSet` | float | Pump start (e.g., 20%) |
| `Param_HighSet` | float | Pump stop (e.g., 80%) |
| `Param_CritHigh` | float | Overflow limit (e.g., 95%) |
| `Out_Pump` | bool | Feed pump control |
| `Out_OverflowAlarm`| bool | Critical alarm |

**Logic**:
1. **Control**:
    - If `In_LevelSensor` $\le$ `Param_LowSet` $\rightarrow$ `Out_Pump` = TRUE.
    - If `In_LevelSensor` $\ge$ `Param_HighSet` $\rightarrow$ `Out_Pump` = FALSE.
2. **Overflow**: If `In_LevelSensor` $\ge$ `Param_CritHigh` $\rightarrow$ `Out_OverflowAlarm` = TRUE, `Out_Pump` = FALSE.
3. **Error**: If `In_LevelSensor` < 0.0 OR > 100.0 $\rightarrow$ `Out_Pump` = FALSE, `Out_OverflowAlarm` = TRUE.

---

### #3 3-Phase Motor Start/Stop (Star-Delta)
**Strategy**: Timed transition.

| Variable | Type | Description |
|---|---|---|
| `In_StartBtn` | bool | Start command |
| `In_StopBtn` | bool | Stop command |
| `In_Overload` | bool | Thermal trip (Active-High) |
| `In_EStop` | bool | Emergency Stop (NC) |
| `Out_MainCont` | bool | Main contactor |
| `Out_StarCont` | bool | Star contactor |
| `Out_DeltaCont` | bool | Delta contactor |
| `Param_TStar` | uint32_t | Star duration (ms) |
| `Param_TDwell` | uint32_t | Transition gap (ms) |
| `S_State` | enum | {OFF, STAR, DWELL, DELTA} |
| `T_Phase` | uint32_t | Phase timer accumulation |

**Logic**:
1. **Transitions**:
    - **OFF** $\rightarrow$ **STAR**: `In_StartBtn` == TRUE AND `In_EStop` == TRUE AND `In_Overload` == FALSE.
    - **STAR** $\rightarrow$ **DWELL**: `T_Phase` $\ge$ `Param_TStar`.
    - **DWELL** $\rightarrow$ **DELTA**: `T_Phase` $\ge$ `Param_TDwell`.
2. **Outputs**:
    - **STAR**: `Out_MainCont` = T, `Out_StarCont` = T, `Out_DeltaCont` = F.
    - **DWELL**: `Out_MainCont` = T, `Out_StarCont` = F, `Out_DeltaCont` = F.
    - **DELTA**: `Out_MainCont` = T, `Out_StarCont` = F, `Out_DeltaCont` = T.
3. **Stop**: If `In_StopBtn` OR `In_Overload` OR NOT `In_EStop` $\rightarrow$ All `Out` = FALSE, `S_State` = OFF.

---

### #4 Traffic Light Controller
**Strategy**: Cyclic FSM with pedestrian priority.

| Variable | Type | Description |
|---|---|---|
| `In_PedBtn` | bool | Pedestrian call |
| `Out_LightRed` | bool | Red Light |
| `Out_LightYellow` | bool | Yellow Light |
| `Out_LightGreen` | bool | Green Light |
| `Out_PedWalk` | bool | Pedestrian "Walk" |
| `Param_TGreen` | uint32_t | Nominal Green (ms) |
| `Param_TYellow` | uint32_t | Yellow (ms) |
| `Param_TRed` | uint32_t | Red (ms) |
| `S_State` | enum | {GREEN, YELLOW, RED} |
| `T_State` | uint32_t | State timer |

**Logic**:
1. **STATE_GREEN**: `Out_LightGreen` = T. Transition to **YELLOW** if (`T_State` $\ge$ `Param_TGreen`) OR (`In_PedBtn` == T AND `T_State` $\ge$ 15000).
2. **STATE_YELLOW**: `Out_LightYellow` = T. Transition to **RED** if `T_State` $\ge$ `Param_TYellow`.
3. **STATE_RED**: `Out_LightRed` = T, `Out_PedWalk` = T. Transition to **GREEN** if `T_State` $\ge$ `Param_TRed`.

---

### #5 Automated Gate Control
**Strategy**: Interlocked bidirectional control with safety reversal.

| Variable | Type | Description |
|---|---|---|
| `In_VehicleSen` | bool | Vehicle present |
| `In_PhotoCell` | bool | Safety beam (T=Clear) |
| `In_OpenBtn` | bool | Open command |
| `In_CloseBtn` | bool | Close command |
| `In_LimitOpen` | bool | Open limit switch |
| `In_LimitClose` | bool | Close limit switch |
| `Out_MotorOpen` | bool | Open motor |
| `Out_MotorClose` | bool | Close motor |
| `Param_TReversal` | uint32_t | Dwell before reverse (ms) |
| `T_MotorDwell` | uint32_t | Motor dwell timer |

**Logic**:
1. **Open**: `Out_MotorOpen` = T if (`In_VehicleSen` OR `In_OpenBtn`) AND NOT `In_LimitOpen` AND NOT `Out_MotorClose`.
2. **Close**: `Out_MotorClose` = T if `In_CloseBtn` AND NOT `In_LimitClose` AND `In_PhotoCell` == T AND NOT `Out_MotorOpen`.
3. **Reversal**: If `Out_MotorClose` == T AND `In_PhotoCell` == F $\rightarrow$ `Out_MotorClose` = F, start `T_MotorDwell`. Once `T_MotorDwell` $\ge$ `Param_TReversal` $\rightarrow$ `Out_MotorOpen` = T.

---

### #6 Pneumatic Cylinder Control
**Strategy**: Sequential positioning with timeouts.

| Variable | Type | Description |
|---|---|---|
| `In_LimRet` | bool | Retracted limit |
| `In_LimMid` | bool | Mid limit |
| `In_LimExt` | bool | Extended limit |
| `In_CmdExt` | bool | Cmd Extend |
| `In_CmdRet` | bool | Cmd Retract |
| `Out_SolExt` | bool | Solenoid Extend |
| `Out_SolRet` | bool | Solenoid Retract |
| `Param_TTimeout` | uint32_t | Timeout (ms) |
| `S_State` | enum | {IDLE, EXTENDING, RETRACTING, FAULT} |
| `T_Move` | uint32_t | Move timer |

**Logic**:
1. **Extend**: `S_State` == IDLE AND `In_CmdExt` $\rightarrow$ `Out_SolExt` = T, `S_State` = EXTENDING.
2. **Retract**: `S_State` == IDLE AND `In_CmdRet` $\rightarrow$ `Out_SolRet` = T, `S_State` = RETRACTING.
3. **Completion**:
    - If `S_State` == EXTENDING AND `In_LimExt` $\rightarrow$ `Out_SolExt` = F, `S_State` = IDLE.
    - If `S_State` == RETRACTING AND `In_LimRet` $\rightarrow$ `Out_SolRet` = F, `S_State` = IDLE.
4. **Fault**: If `S_State` $\in$ {EXTENDING, RETRACTING} AND `T_Move` $\ge$ `Param_TTimeout` $\rightarrow$ `Out_SolExt` = F, `Out_SolRet` = F, `S_State` = FAULT.

---

### #7 Silo Weighing System
**Strategy**: Analog tracking with target cutoff.

| Variable | Type | Description |
|---|---|---|
| `In_LoadCell` | float | Raw weight (kg) |
| `In_CmdDischarge` | bool | Discharge command |
| `Param_Tare` | float | Tare offset (kg) |
| `Param_Target` | float | Target fill (kg) |
| `Out_Discharge` | bool | Discharge valve |
| `Out_FillAlarm` | bool | Target reached |
| `S_NetWeight` | float | Calculated net weight |

**Logic**:
1. **Weight**: `S_NetWeight = In_LoadCell - Param_Tare`.
2. **Alarm**: If `S_NetWeight` $\ge$ `Param_Target` $\rightarrow$ `Out_FillAlarm` = T.
3. **Discharge**: If `In_CmdDischarge` == T $\rightarrow$ `Out_Discharge` = T until `S_NetWeight` $\le$ 0.1.

---

### #8 Boiler Water Level Management
**Strategy**: PID control with safety override.

| Variable | Type | Description |
|---|---|---|
| `In_Level` | float | Level (m) |
| `Param_SetPoint` | float | Target level (m) |
| `Param_Kp` | float | Proportional gain |
| `Param_Ki` | float | Integral gain |
| `Param_Kd` | float | Derivative gain |
| `Param_CritLow` | float | Critical low limit (m) |
| `Out_PumpSpeed` | float | Pump output (0-100%) |
| `Out_LowAlarm` | bool | Low level alarm |
| `S_Integral` | float | PID integral accumulation |

**Logic**:
1. **PID**: `Out_PumpSpeed = PID_Compute(Param_SetPoint, In_Level, Param_Kp, Param_Ki, Param_Kd, &S_Integral)`.
2. **Safety**: If `In_Level` $\le$ `Param_CritLow` $\rightarrow$ `Out_LowAlarm` = T, `Out_PumpSpeed` = 100.0.
3. **Clamp**: `Out_PumpSpeed` clamped to [0.0, 100.0].

---

### #9 Packaging Machine Sequence
**Strategy**: Sequential FSM.

| Variable | Type | Description |
|---|---|---|
| `In_Start` | bool | Cycle start |
| `In_LoadSen` | bool | Loaded |
| `In_PackSen` | bool | Packed |
| `In_SealSen` | bool | Sealed |
| `In_EStop` | bool | Emergency Stop (NC) |
| `Out_LoadAct` | bool | Loader |
| `Out_PackAct` | bool | Packer |
| `Out_SealAct` | bool | Sealer |
| `Out_EjectAct` | bool | Ejector |
| `S_State` | enum | {IDLE, LOADING, PACKING, SEALING, EJECTING, FAULT} |
| `T_Step` | uint32_t | Step timer |

**Logic**:
1. **Sequence**:
    - **IDLE** $\rightarrow$ **LOADING**: `In_Start` == T. Act: `Out_LoadAct` = T.
    - **LOADING** $\rightarrow$ **PACKING**: `In_LoadSen` == T. Act: `Out_PackAct` = T.
    - **PACKING** $\rightarrow$ **SEALING**: `In_PackSen` == T. Act: `Out_SealAct` = T.
    - **SEALING** $\rightarrow$ **EJECTING**: `T_Step` $\ge$ 2000ms. Act: `Out_EjectAct` = T.
    - **EJECTING** $\rightarrow$ **IDLE**: `In_SealSen` == T.
2. **Safety**: If `In_EStop` == F $\rightarrow$ `S_State` = FAULT, All `Out` = F.

---

### #10 Temperature PID Control
**Strategy**: Anti-windup PID.

| Variable | Type | Description |
|---|---|---|
| `In_Temp` | float | Temperature (C) |
| `Param_SetPoint` | float | Target (C) |
| `Param_Kp` | float | Proportional gain |
| `Param_Ki` | float | Integral gain |
| `Param_Kd` | float | Derivative gain |
| `Param_MaxTemp` | float | Safety limit (C) |
| `Out_HeaterPWM` | float | PWM (0-100%) |
| `S_Integral` | float | PID integral accumulation |

**Logic**:
1. **PID**: `Out_HeaterPWM = PID_Compute(Param_SetPoint, In_Temp, Param_Kp, Param_Ki, Param_Kd, &S_Integral)`.
2. **Safety**: If `In_Temp` $\ge$ `Param_MaxTemp` $\rightarrow$ `Out_HeaterPWM` = 0.0.
3. **Clamp**: `Out_HeaterPWM` clamped to [0.0, 100.0].

---

### #11 Bottle Filling Station
**Strategy**: Sequential filling with reject tracking.

| Variable | Type | Description |
|---|---|---|
| `In_BottlePres` | bool | Bottle at nozzle |
| `In_LevelSen` | bool | Level reached |
| `Out_FillValve` | bool | Fill valve |
| `Out_Reject` | bool | Reject arm |
| `Out_Conv` | bool | Conveyor |
| `S_State` | enum | {WAIT, FILLING, VERIFY, RELEASE} |
| `S_RejectQueue` | int32_t | Counter/Queue for bad bottles |
| `T_Fill` | uint32_t | Filling timer |

**Logic**:
1. **Cycle**:
    - **WAIT**: `Out_Conv` = T. If `In_BottlePres` $\rightarrow$ `S_State` = FILLING.
    - **FILLING**: `Out_Conv` = F, `Out_FillValve` = T. If `In_LevelSen` $\rightarrow$ `S_State` = VERIFY.
    - **VERIFY**: If `T_Fill` > 5000ms AND NOT `In_LevelSen` $\rightarrow$ `S_RejectQueue`++, `S_State` = RELEASE. Else `S_State` = RELEASE.
    - **RELEASE**: `Out_Conv` = T, `Out_FillValve` = F. If `S_RejectQueue` > 0 $\rightarrow$ `Out_Reject` = T (for $T_{reject\_width}$), `S_RejectQueue`--.
2. **Reset**: `T_Fill` = 0 on enter **FILLING**.

---

### #12 Batch Mixing Process
**Strategy**: Sequential dosing.

| Variable | Type | Description |
|---|---|---|
| `In_Lev1` | bool | Mat 1 target reached |
| `In_Lev2` | bool | Mat 2 target reached |
| `Out_V1` | bool | Valve 1 |
| `Out_V2` | bool | Valve 2 |
| `Out_Mixer` | bool | Mixer motor |
| `S_State` | enum | {S1_FILL1, S2_FILL2, S3_MIX, S4_IDLE} |
| `T_Mix` | uint32_t | Mixing timer |

**Logic**:
1. **Sequence**:
    - **S1_FILL1**: `Out_V1` = T. If `In_Lev1` $\rightarrow$ `S_State` = S2_FILL2.
    - **S2_FILL2**: `Out_V2` = T. If `In_Lev2` $\rightarrow$ `S_State` = S3_MIX.
    - **S3_MIX**: `Out_Mixer` = T. If `T_Mix` $\ge$ 60000ms $\rightarrow$ `S_State` = S4_IDLE.
2. **Interlock**: `Out_Mixer` = FALSE if (`Out_V1` OR `Out_V2`) == TRUE.

---

### #13 CNC Machine Tool Change
**Strategy**: Positional sequencing.

| Variable | Type | Description |
|---|---|---|
| `In_Home` | bool | At home position |
| `In_Grip` | bool | At grip position |
| `In_Unlock` | bool | Spindle unlocked |
| `In_GripConf` | bool | Gripper confirmed closed |
| `Out_Arm` | bool | Arm motor |
| `Out_Grip` | bool | Gripper actuator |
| `S_State` | enum | {IDLE, MOVING_TO_GRIP, GRABBING, RETURNING, FAULT} |

**Logic**:
1. **Sequence**:
    - **IDLE** $\rightarrow$ **MOVING_TO_GRIP**: If `In_Unlock` == T. Act: `Out_Arm` = T.
    - **MOVING_TO_GRIP** $\rightarrow$ **GRABBING**: If `In_Grip` == T. Act: `Out_Grip` = T.
    - **GRABBING** $\rightarrow$ **RETURNING**: If `In_GripConf` == T. Act: `Out_Arm` = F (move back).
    - **RETURNING** $\rightarrow$ **IDLE**: If `In_Home` == T.
2. **Safety**: If `In_Unlock` == F $\rightarrow$ `Out_Arm` = F, `Out_Grip` = F, `S_State` = IDLE.

---

### #14 Redundant Pump Control (Duty/Standby)
**Strategy**: Lead-lag alternation.

| Variable | Type | Description |
|---|---|---|
| `In_Press` | float | System pressure (Bar) |
| `In_P1_Fault` | bool | Pump 1 fault |
| `In_P2_Fault` | bool | Pump 2 fault |
| `Out_P1` | bool | Pump 1 run |
| `Out_P2` | bool | Pump 2 run |
| `Param_Threshold` | float | Pressure setpoint |
| `S_LeadPump` | int | 1 = P1 Lead, 2 = P2 Lead |

**Logic**:
1. **Demand**: `S_NeedPump = (In_Press < Param_Threshold)`.
2. **Execution**:
    - If `S_NeedPump` AND `S_LeadPump` == 1: `Out_P1` = !`In_P1_Fault`, `Out_P2` = (`In_P1_Fault` AND !`In_P2_Fault`).
    - If `S_NeedPump` AND `S_LeadPump` == 2: `Out_P2` = !`In_P2_Fault`, `Out_P1` = (`In_P2_Fault` AND !`In_P1_Fault`).
3. **Rotation**: Toggle `S_LeadPump` on each `S_NeedPump` falling edge.

---

### #15 Escalator Control Logic
**Strategy**: Safety interlock.

| Variable | Type | Description |
|---|---|---|
| `In_Load` | bool | Overload detected |
| `In_EStop` | bool | Emergency Stop (NC) |
| `In_Dir` | bool | Direction switch |
| `Out_Motor` | bool | Motor run |
| `Out_Brake` | bool | Brake release (T=Release) |
| `T_BrakeDelay` | uint32_t | Brake-to-Motor delay |

**Logic**:
1. **Run**: If `In_EStop` == T AND `In_Dir` == T $\rightarrow$ `Out_Brake` = T.
2. **Motor Start**: If `Out_Brake` == T AND `T_BrakeDelay` $\ge$ 100ms $\rightarrow$ `Out_Motor` = T.
3. **Stop**: If `In_EStop` == F $\rightarrow$ `Out_Motor` = F, `Out_Brake` = F, `T_BrakeDelay` = 0.

---

### #16 Oil Separator / Centrifuge Control
**Strategy**: Linear ramp and vibration monitoring.

| Variable | Type | Description |
|---|---|---|
| `In_Speed` | float | RPM |
| `In_Vib` | float | Vibration (mm/s) |
| `In_Start` | bool | Start command |
| `Out_Freq` | float | Inverter freq (0-100%) |
| `Out_Valve` | bool | Discharge valve |
| `Param_Target` | float | Target RPM (3000) |
| `Param_VibLimit` | float | Max vibration |
| `T_Ramp` | uint32_t | Ramp timer |

**Logic**:
1. **Ramp**: If `In_Start` $\rightarrow$ `Out_Freq` increases linearly from 0 to 100% over 60s.
2. **Valve**: `Out_Valve` = T if `In_Speed` $\ge$ (`Param_Target` - 50).
3. **Trip**: If `In_Vib` > `Param_VibLimit` $\rightarrow$ `Out_Freq` = 0, `Out_Valve` = F.

---

### #17 High-Speed Counter Application
**Strategy**: Scaling and target detection.

| Variable | Type | Description |
|---|---|---|
| `In_Pulses` | int32_t | Raw pulse count |
| `In_Reset` | bool | Reset button |
| `Param_Scale` | float | mm per pulse |
| `Param_Target` | float | Target length (mm) |
| `Out_Length` | float | Calculated length |
| `Out_Stopper` | bool | Stopper actuator |

**Logic**:
1. **Math**: `Out_Length = (float)In_Pulses * Param_Scale`.
2. **Actuation**: If `Out_Length` $\ge$ `Param_Target` $\rightarrow$ `Out_Stopper` = T.
3. **Reset**: If `In_Reset` == T $\rightarrow$ `In_Pulses` = 0.

---

### #18 Elevator Control
**Strategy**: Scan Scheduler.

| Variable | Type | Description |
|---|---|---|
| `In_Call[5]` | bool | Call buttons |
| `In_Floor[5]` | bool | Floor sensors |
| `In_Door` | bool | Door closed (NC) |
| `Out_Up` | bool | Motor Up |
| `Out_Down` | bool | Motor Down |
| `Out_DoorOpen` | bool | Door actuator |
| `S_CurrentFloor` | int32_t | Current floor index |
| `S_TargetFloor` | int32_t | Target floor index |
| `S_State` | enum | {IDLE, MOVING, STOPPING} |

**Logic**:
1. **Safety**: If `In_Door` == F $\rightarrow$ `Out_Up` = F, `Out_Down` = F.
2. **Scheduler**: If `S_State` == IDLE: find any `In_Call[i]` == T $\rightarrow$ `S_TargetFloor` = i, `S_State` = MOVING.
3. **Motion**:
    - If `S_CurrentFloor` < `S_TargetFloor` $\rightarrow$ `Out_Up` = T, `Out_Down` = F.
    - If `S_CurrentFloor` > `S_TargetFloor` $\rightarrow$ `Out_Up` = F, `Out_Down` = T.
4. **Arrival**: If `In_Floor[S_TargetFloor]` == T $\rightarrow$ `Out_Up` = F, `Out_Down` = F, `Out_DoorOpen` = T, `S_State` = STOPPING.
5. **Reset**: If `In_Door` == T AND `S_State` == STOPPING $\rightarrow$ `S_State` = IDLE.

---

### #19 HVAC Air Handling Unit (AHU)
**Strategy**: Dual PID loops.

| Variable | Type | Description |
|---|---|---|
| `In_Temp` | float | Temperature (C) |
| `In_Flow` | float | Airflow (m3/h) |
| `Param_TSet` | float | Temp setpoint |
| `Param_FSet` | float | Flow setpoint |
| `Param_CritFlow` | float | Min safety flow |
| `Param_Kp_T/F` | float | PID Gains (Temp/Flow) |
| `Out_Heat` | float | Heater power (0-100%) |
| `Out_Fan` | float | Fan speed (0-100%) |
| `Out_Damp` | float | Damper pos (0-100%) |

**Logic**:
1. **Temp**: `Out_Heat = PID_Update(Param_TSet, In_Temp, Param_Kp_T, ...)`.
2. **Flow**: `Out_Fan = PID_Update(Param_FSet, In_Flow, Param_Kp_F, ...)`.
3. **Interlock**: If `In_Flow` < `Param_CritFlow` $\rightarrow$ `Out_Heat` = 0.0.

---

### #20 Automatic Car Wash Station
**Strategy**: Linear FSM.

| Variable | Type | Description |
|---|---|---|
| `In_Veh` | bool | Vehicle present |
| `In_Curtain` | bool | Safety curtain (NC) |
| `Out_Spray` | bool | Water spray |
| `Out_Dry` | bool | Dryer |
| `Out_Conv` | bool | Conveyor |
| `Param_TWash` | uint32_t | Wash time (ms) |
| `Param_TDry` | uint32_t | Dry time (ms) |
| `S_State` | enum | {IDLE, ENTRY, WASH, DRY, EXIT} |
| `T_State` | uint32_t | State timer |

**Logic**:
1. **States**:
    - **IDLE** $\rightarrow$ **ENTRY**: `In_Veh` == T. Act: `Out_Conv` = T.
    - **ENTRY** $\rightarrow$ **WASH**: Vehicle at pos $\rightarrow$ `Out_Conv` = F, `Out_Spray` = T.
    - **WASH** $\rightarrow$ **DRY**: `T_State` $\ge$ `Param_TWash`. Act: `Out_Spray` = F, `Out_Dry` = T.
    - **DRY** $\rightarrow$ **EXIT**: `T_State` $\ge$ `Param_TDry`. Act: `Out_Dry` = F, `Out_Conv` = T.
    - **EXIT** $\rightarrow$ **IDLE**: `In_Veh` == F.
2. **Safety**: If `In_Curtain` == F $\rightarrow$ All `Out` = F, `S_State` = IDLE.

---

### #21 AGV Docking Station
**Strategy**: Verification-based FSM.

| Variable | Type | Description |
|---|---|---|
| `In_Approach` | bool | Approach detected |
| `In_Docked` | bool | Physical dock contact |
| `In_Contact` | bool | Electrical contact |
| `Out_Clamp` | bool | Clamp actuator |
| `Out_Charge` | bool | Charger relay |
| `Out_SlowDown` | bool | AGV speed command |
| `S_State` | enum | {IDLE, APPROACH, LOCKING, CHARGING} |

**Logic**:
1. **S_IDLE** $\rightarrow$ **S_APPROACH**: `In_Approach` == T. Act: `Out_SlowDown` = T.
2. **S_APPROACH** $\rightarrow$ **S_LOCKING**: `In_Docked` == T. Act: `Out_Clamp` = T.
3. **S_LOCKING** $\rightarrow$ **S_CHARGING**: `In_Contact` == T. Act: `Out_Charge` = T.
4. **Safety**: If `In_Docked` == F $\rightarrow$ `Out_Clamp` = F, `Out_Charge` = F, `S_State` = IDLE.

---

### #22 Fire Alarm System with Zone Control
**Strategy**: Combinatorial confirmation.

| Variable | Type | Description |
|---|---|---|
| `In_Smoke[N]` | bool | Smoke sensors |
| `In_Heat[N]` | bool | Heat sensors |
| `In_Reset` | bool | Manual reset |
| `Out_Siren` | bool | Alarm |
| `Out_Doors` | bool | Doors open |
| `Out_HVAC_Off` | bool | HVAC shutdown |
| `S_FireConfirmed[N]` | bool | Zone status |

**Logic**:
1. **Detection**: For each `z`: `S_FireConfirmed[z] = In_Smoke[z] AND In_Heat[z]`.
2. **Action**: If ANY `S_FireConfirmed` == T $\rightarrow$ `Out_Siren` = T, `Out_Doors` = T, `Out_HVAC_Off` = T.
3. **Reset**: If ALL `S_FireConfirmed` == F AND `In_Reset` == T $\rightarrow$ `Out_Siren` = F.

---

### #23 Warehouse ASRS Crane
**Strategy**: Decoupled axis control.

| Variable | Type | Description |
|---|---|---|
| `In_X`, `In_Y`, `In_Z` | float | Current positions |
| `In_Load` | bool | Load present |
| `Out_XM`, `Out_YM`, `Out_ZM`| float | Motor speeds |
| `Out_Grip` | bool | Gripper |
| `Param_TargetX/Y/Z` | float | Target coordinates |
| `Param_Kp` | float | Positional gain |

**Logic**:
1. **X-Axis**: If `In_X` $\neq$ `Param_TargetX` $\rightarrow$ `Out_XM = (Param_TargetX - In_X) * Param_Kp`.
2. **Y-Axis**: If `In_X` == `Param_TargetX` AND `In_Y` $\neq$ `Param_TargetY` $\rightarrow$ `Out_YM = (Param_TargetY - In_Y) * Param_Kp`.
3. **Z-Axis**: If `In_X` == `Param_TargetX` AND `In_Y` == `Param_TargetY` AND `In_Z` $\neq$ `Param_TargetZ` $\rightarrow$ `Out_ZM = (Param_TargetZ - In_Z) * Param_Kp`.
4. **Grip**: If ALL axis at target $\rightarrow$ `Out_Grip` = T.

---

### #24 Industrial Robot Pick & Place
**Strategy**: Coordinate sequencing.

| Variable | Type | Description |
|---|---|---|
| `In_Obj` | bool | Object at pick point |
| `In_Lim[N]` | bool | Joint limits |
| `In_SafetyZone` | bool | Safety curtain (T=Clear) |
| `Out_Joint[N]` | float | Joint positions |
| `Out_Vac` | bool | Vacuum gripper |
| `S_State` | enum | {IDLE, PICK, PLACE, FAULT} |

**Logic**:
1. **Cycle**:
    - **IDLE** $\rightarrow$ **PICK**: `In_Obj` == T. Act: Move to $P_{pick}$, `Out_Vac` = T.
    - **PICK** $\rightarrow$ **PLACE**: After 500ms $\rightarrow$ Move to $P_{place}$, `Out_Vac` = F.
    - **PLACE** $\rightarrow$ **IDLE**: Arrived at $P_{place}$.
2. **Safety**: If ANY `In_Lim` == T OR `In_SafetyZone` == F $\rightarrow$ `S_State` = FAULT, all `Out_Joint` = CURRENT_POS.

---

### #25 Wind Turbine Yaw & Pitch Control
**Strategy**: Structural safety tracking.

| Variable | Type | Description |
|---|---|---|
| `In_WindSpd` | float | Wind speed (m/s) |
| `In_WindDir` | float | Wind direction (deg) |
| `In_YawPos` | float | Current yaw angle (deg) |
| `Out_Yaw` | float | Yaw motor speed |
| `Out_Pitch` | float | Pitch angle (deg) |
| `Out_Brake` | bool | Brake actuator |
| `Param_StormLimit` | float | Storm speed (m/s) |
| `Param_RatedSpd` | float | Rated wind speed (m/s) |
| `Param_Kp_Yaw` | float | Yaw gain |

**Logic**:
1. **Yaw**: `Out_Yaw = (In_WindDir - In_YawPos) * Param_Kp_Yaw`.
2. **Pitch**:
    - If `In_WindSpd` < `Param_RatedSpd` $\rightarrow$ `Out_Pitch` = 0.
    - If `In_WindSpd` $\ge$ `Param_RatedSpd` $\rightarrow$ `Out_Pitch` increases linearly to 90.
3. **Storm**: If `In_WindSpd` > `Param_StormLimit` $\rightarrow$ `Out_Pitch` = 90, `Out_Brake` = T, `Out_Yaw` = 0.