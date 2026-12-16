-- -------------
-- Shared Memory
local LEFT_END = -30
local RIGHT_END = 30

local _programFinished = false
local _pos = 0
local _reachedRight = false
local _reachedLeft = false
local _direction = 0

local _isStartCycleRequested = false

-- ------
-- Sensor
local sensorFunc = function()
  print("SENSOR  : checking position --> " .. _pos)
  _reachedLeft = _pos <= LEFT_END
  _reachedRight = RIGHT_END <= _pos
end

-- -----
-- Actor
local conveyorIsInit = false
local conveyorFunc = function()
  if not conveyorIsInit then
    print("CONVEYOR: initializing")
    math.randomseed(os.clock())
    _pos = math.random(LEFT_END + 10, RIGHT_END - 10) -- place somewhere between the end positions
    conveyorIsInit = true
  else
    local speed = _direction * math.floor(5 + 10 * math.random()) -- change speed randomly between 5 and 15
    print("CONVEYOR: moving by         --> " .. speed)
    _pos = _pos + speed
  end
end

local stage = 0
local function moveConveyorCycle()
  if stage == 0 then
    -- wait for start
    -- (_isStartCycleRequested is usually a global variable,
    --  sometimes the stage of the step chain is modified from outside)
    if _isStartCycleRequested then
      stage = 1
      _isStartCycleRequested = false
    end
  elseif stage == 1 then
    print("\n--> Move right\n")
    _direction = 1
    stage = 2
  elseif stage == 2 then
    -- wait to reach right end
    if _reachedRight then
      print("\n--> Reached right end\n")
      stage = 3
    end
  elseif stage == 3 then
    print("\n--> Stop move\n")
    _direction = 0
    stage = 4
  elseif stage == 4 then
    print("\n--> Move left\n")
    _direction = -1
    stage = 5
  elseif stage == 5 then
    -- wait for left end reached
    if _reachedLeft then
      print("\n--> Reached left end\n")
      stage = 6
    end
  elseif stage == 6 then
    print("\n--> Stop move, cycle done\n")
    _direction = 0
    stage = 0
    _programFinished = true
  end
end

-- ------------------------------
-- The Main Sequence Control Loop
local cycleCnt = 1
_isStartCycleRequested = true
while not _programFinished do
  print("----------- Cycle #" .. cycleCnt)
  sensorFunc()
  conveyorFunc()
  moveConveyorCycle()
  cycleCnt = cycleCnt + 1
end

print("Program finished!")

--[[ Output:
----------- Cycle #1
SENSOR  : checking position --> 0
CONVEYOR: initializing
----------- Cycle #2
SENSOR  : checking position --> 16
CONVEYOR: moving by         --> 0

--> Move right

----------- Cycle #3
SENSOR  : checking position --> 16
CONVEYOR: moving by         --> 10
----------- Cycle #4
SENSOR  : checking position --> 26
CONVEYOR: moving by         --> 13
----------- Cycle #5
SENSOR  : checking position --> 39
CONVEYOR: moving by         --> 10

--> Reached right end

----------- Cycle #6
SENSOR  : checking position --> 49
CONVEYOR: moving by         --> 9

--> Stop move

----------- Cycle #7
SENSOR  : checking position --> 58
CONVEYOR: moving by         --> 0

--> Move left

----------- Cycle #8
SENSOR  : checking position --> 58
CONVEYOR: moving by         --> -8
----------- Cycle #9
SENSOR  : checking position --> 50
CONVEYOR: moving by         --> -10
----------- Cycle #10
SENSOR  : checking position --> 40
CONVEYOR: moving by         --> -6
----------- Cycle #11
SENSOR  : checking position --> 34
CONVEYOR: moving by         --> -13
----------- Cycle #12
SENSOR  : checking position --> 21
CONVEYOR: moving by         --> -8
----------- Cycle #13
SENSOR  : checking position --> 13
CONVEYOR: moving by         --> -5
----------- Cycle #14
SENSOR  : checking position --> 8
CONVEYOR: moving by         --> -14
----------- Cycle #15
SENSOR  : checking position --> -6
CONVEYOR: moving by         --> -10
----------- Cycle #16
SENSOR  : checking position --> -16
CONVEYOR: moving by         --> -14
----------- Cycle #17
SENSOR  : checking position --> -30
CONVEYOR: moving by         --> -14

--> Reached left end

----------- Cycle #18
SENSOR  : checking position --> -44
CONVEYOR: moving by         --> -7

--> Stop move, cycle done

Program finished!
]]
