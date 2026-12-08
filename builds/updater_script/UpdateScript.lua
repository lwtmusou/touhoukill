-- QSanguosha update script.
--
--   lua.exe UpdateScript.lua <pid of the instance that is exiting>
--
-- Started by QSanguosha.exe after it has downloaded, verified and written both
-- this script and UpdatePack.7z next to itself. Everything security relevant
-- already happened in the executable: this script only waits, extracts and
-- restarts. It never touches the network and never decides what is trusted.
--
-- Runs in the game directory.

local PACK = "UpdatePack.7z"
local SEVENZIP = "7zr.exe"
local GAME = "QSanguosha.exe"
local WAIT_LIMIT_MS = 120000

local function fail(message)
    print("update failed: " .. message)
    os.exit(1)
end

local function file_exists(name)
    local handle = io.open(name, "rb")
    if handle == nil then
        return false
    end
    handle:close()
    return true
end

local pid = tonumber(arg and arg[1])
if pid == nil or pid <= 0 then
    fail("usage: lua UpdateScript.lua <pid>")
end

if not file_exists(PACK) then
    fail(PACK .. " is missing")
end

if not file_exists(SEVENZIP) then
    fail(SEVENZIP .. " is missing")
end

-- The pack cannot replace a file that is still open, so this has to happen
-- first. A process that is already gone counts as finished.
if os.waitprocess(pid, WAIT_LIMIT_MS) ~= true then
    fail("the previous instance did not exit within two minutes")
end

-- Exit code, not the presence of an error message: 7zr returns non-zero when
-- the archive is damaged, when a file is locked, when the disk is full. Any of
-- those must stop the update instead of starting a half replaced game.
--
-- Neither name is quoted on purpose. system() hands the string to "cmd /c",
-- which strips the first and last quote when the command starts with one, so
-- quoting a relative name here breaks the line. Both files sit in the current
-- directory and the names are fixed, so there is nothing to escape.
local ok, _, code = os.execute(string.format("%s x -y %s", SEVENZIP, PACK))
if ok ~= true then
    fail(string.format("%s returned exit code %s, the game was not started", SEVENZIP, tostring(code)))
end

-- Clean up before starting, so a crash here does not leave the pack behind for
-- the next run to trip over.
os.remove(PACK)
os.remove(arg[0])

-- "start" lets cmd return at once, so this line does not block the cleanup.
os.execute(string.format('start "" %s', GAME))

os.exit(0)
