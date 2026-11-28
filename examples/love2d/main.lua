local ffi = require("ffi")

ffi.cdef [[
  int memfd_create(const char *name, unsigned int flags);
  ssize_t write(int fd, const void *buf, size_t count);
  int close(int fd);
]]
ffi.cdef((assert(love.filesystem.read("chip8_ffi.h"))))

local lib_data = assert(love.filesystem.read("libchip8.so"))
local fd = ffi.C.memfd_create("libchip8", 0)
assert(fd >= 0, "Error: memfd_create failed")
ffi.C.write(fd, lib_data, #lib_data)
local c8 = ffi.load("/proc/self/fd/" .. fd)
ffi.C.close(fd)

local SCALE = 15
local STEP = 1 / 60
local TICKS_PER_FRAME = 10

local acc = 0
local chip8
local beep_sound
local keys = ffi.new("uint8_t[16]")
local KEYMAP = {
  "x", "1", "2", "3", "q", "w", "e", "a",
  "s", "d", "z", "c", "4", "r", "f", "v", }

function love.load()
  local rom_path = arg[2]
  if not rom_path then error("No ROM path") end

  local f, err = io.open(rom_path, "rb")
  if not f then error("Failed to open ROM: " .. tostring(err)) end
  local rom_buffer = f:read("*a")
  f:close()

  chip8 = c8.chip8_create()
  local load_err = c8.chip8_load_rom(chip8, rom_buffer, #rom_buffer)
  if load_err ~= c8.CHIP8_ERR_NONE then
    c8.chip8_destroy(chip8)
    error(ffi.string(c8.chip8_get_error_message(err)))
  end

  beep_sound = love.audio.newSource("assets/beep.wav", "static")

  love.window.setTitle("chip8")
  love.window.setMode(c8.CHIP8_WIDTH * SCALE, c8.CHIP8_HEIGHT * SCALE)
end

function love.update(dt)
  acc = acc + math.min(dt, 0.1)
  while acc >= STEP do
    acc = acc - STEP

    if c8.chip8_should_terminate(chip8) then
      love.event.quit(); return
    end

    for i = 0, c8.CHIP8_KEYS - 1 do
      keys[i] = love.keyboard.isScancodeDown(KEYMAP[i + 1]) and 1 or 0
    end
    c8.chip8_send_keyboard(chip8, keys)

    c8.chip8_timers_tick(chip8)
    for i = 1, TICKS_PER_FRAME do c8.chip8_tick(chip8) end

    if not beep_sound:isPlaying() and c8.chip8_is_beep(chip8) then
      beep_sound:play()
    end
  end
end

function love.keypressed(key)
  if key == "escape" then love.event.quit() end
end

function love.draw()
  local fb = c8.chip8_update_framebuffer(chip8)
  love.graphics.clear(0, 0, 0)
  love.graphics.setColor(1, 1, 1)
  for y = 0, c8.CHIP8_HEIGHT - 1 do
    for x = 0, c8.CHIP8_WIDTH - 1 do
      if fb[0][y][x] == c8.CHIP8_PIXEL_ON then
        love.graphics.rectangle("fill", x * SCALE, y * SCALE, SCALE, SCALE)
      end
    end
  end
end

function love.quit()
  local exit_code = 0

  if c8.chip8_get_status(chip8) == c8.CHIP8_STATE_FATAL then
    local msg = ffi.string(c8.chip8_get_current_error_message(chip8))
    io.stderr:write("Fatal error: " .. msg .. "\n")
    io.stderr:flush()
    exit_code = 1
  end

  c8.chip8_destroy(chip8)
  if exit_code ~= 0 then
    os.exit(exit_code)
  end
end
