-- -------------
-- Shared Memory
local LEFT_END = -30
local RIGHT_END = 30

local _programFinished = false
local _pos = 0
local _reachedRight = false
local _reachedLeft = false
local _direction = 0

-- ------
-- Sensor
---@async
local _sensorCor = coroutine.create(function()
  while true do
    print("SENSOR  : checking position --> " .. _pos)
    _reachedLeft = _pos <= LEFT_END
    _reachedRight = RIGHT_END <= _pos
    coroutine.yield()
  end
end)


-- -----
-- Actor
---@async
local _conveyorCor = coroutine.create(function()
  print("CONVEYOR: initializing")
  math.randomseed(os.clock())
  _pos = math.random(LEFT_END + 10, RIGHT_END - 10) -- place somewhere between the end positions

  while true do
    local speed = _direction * math.floor(5 + 10 * math.random()) -- change speed randomly between 5 and 15
    print("CONVEYOR: moving by         --> " .. speed)
    _pos = _pos + speed
    coroutine.yield()
  end
end)

-- -----------
-- The Program

---@async
local function waitFor(goal)
  while not goal() do
    coroutine.yield()
  end
end

local function reachedLeft()
  return _reachedLeft
end

local function reachedRight()
  return _reachedRight
end

---@async
local function moveConveyorJob()
  print("\n--> Move right\n")
  _direction = 1

  waitFor(reachedRight)
  print("\n--> Reached right end\n")

  print("\n--> Stop move\n")
  _direction = 0
  coroutine.yield()

  print("\n--> Move left\n")
  _direction = -1

  waitFor(reachedLeft)
  print("\n--> Reached left end\n")

  print("\n--> Stop move, cycle done\n")
  _direction = 0

  _programFinished = true
end

local _appCor = coroutine.create(moveConveyorJob)


-- ------------------------------
-- The Main Sequence Control Loop
local cycleCnt = 1
while not _programFinished do
  print("----------- Cycle #" .. cycleCnt)
  coroutine.resume(_sensorCor)
  coroutine.resume(_conveyorCor)
  coroutine.resume(_appCor)
  cycleCnt = cycleCnt + 1
end

print("Program finished!")

--[[ Output:
----------- Cycle #1
SENSOR  : checking position --> 0
CONVEYOR: initializing
CONVEYOR: moving by         --> 0

--> Move right

----------- Cycle #2
SENSOR  : checking position --> -11
CONVEYOR: moving by         --> 7
----------- Cycle #3
SENSOR  : checking position --> -4
CONVEYOR: moving by         --> 7
----------- Cycle #4
SENSOR  : checking position --> 3
CONVEYOR: moving by         --> 12
----------- Cycle #5
SENSOR  : checking position --> 15
CONVEYOR: moving by         --> 10
----------- Cycle #6
SENSOR  : checking position --> 25
CONVEYOR: moving by         --> 12
----------- Cycle #7
SENSOR  : checking position --> 37
CONVEYOR: moving by         --> 13

--> Reached right end


--> Stop move

----------- Cycle #8
SENSOR  : checking position --> 50
CONVEYOR: moving by         --> 0

--> Move left

----------- Cycle #9
SENSOR  : checking position --> 50
CONVEYOR: moving by         --> -6
----------- Cycle #10
SENSOR  : checking position --> 44
CONVEYOR: moving by         --> -13
----------- Cycle #11
SENSOR  : checking position --> 31
CONVEYOR: moving by         --> -5
----------- Cycle #12
SENSOR  : checking position --> 26
CONVEYOR: moving by         --> -10
----------- Cycle #13
SENSOR  : checking position --> 16
CONVEYOR: moving by         --> -11
----------- Cycle #14
SENSOR  : checking position --> 5
CONVEYOR: moving by         --> -5
----------- Cycle #15
SENSOR  : checking position --> 0
CONVEYOR: moving by         --> -12
----------- Cycle #16
SENSOR  : checking position --> -12
CONVEYOR: moving by         --> -9
----------- Cycle #17
SENSOR  : checking position --> -21
CONVEYOR: moving by         --> -7
----------- Cycle #18
SENSOR  : checking position --> -28
CONVEYOR: moving by         --> -11
----------- Cycle #19
SENSOR  : checking position --> -39
CONVEYOR: moving by         --> -11

--> Reached left end


--> Stop move, cycle done

Program finished!
]]
