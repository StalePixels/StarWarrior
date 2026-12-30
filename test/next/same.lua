-- A probe: gives the program the keys of a trace of test/rules/host, and compares
-- the state at each read of the keys. SW_TRACE is the trace, SW_MAP the link map.
local out = assert(io.open(os.getenv("SW_OUT"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_ = cpu.spaces["program"], cpu.spaces["io"]
local at = {}
for l in io.lines(os.getenv("SW_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local lines = {}
for l in io.lines(os.getenv("SW_TRACE")) do lines[#lines + 1] = l end
local seed, level, lives, easy = lines[1]:match("(%d+) (%d+) (%d+) (%d+)")
seed, easy = tonumber(seed), easy == "1"
local keys, states = {}, {}
for n = 2, #lines do
    local k, h = lines[n]:match("(%d+) (%x+)")
    keys[#keys + 1], states[#states + 1] = tonumber(k), h
end
local size = #states[1] // 2
local n, on, over, ended = 1, false, false, false
local frame0, shown0, missed0, time0
SAME = {}
local function done(text)
    if over then return end
    over = true
    local shown, missed = mem:read_u16(at.shown) - shown0, mem:read_u16(at.missed) - missed0
    out:write(string.format("%d reads in %.2f s, %d frames, %d pictures, %d frames without a new one\n", n - 1, m.time:as_double() - time0, m.screens:at(1):frame_number() - frame0, shown & 0xffff, missed & 0xffff))
    out:write(text, "\nEND\n")
    out:close()
end
-- the state of the start, in the place of what the menu gave
local wrote = {}
SAME.seed = mem:install_write_tap(at.s + 4, at.s + 5, "seed", function(a, v)
    -- .nexload writes here too, from the ROM
    if on or cpu.state["PC"].value < 0x8000 or mem:read_u8(at.front) ~= 0 then return end
    wrote[a] = true
    if wrote[at.s + 4] and wrote[at.s + 5] then
        on = true
        mem:write_u8(at.s + 6, (seed >> 3) & 255)
        mem:write_u8(at.test_level, tonumber(level))
        mem:write_u8(at.test_lives, tonumber(lives))
        time0 = m.time:as_double()
        frame0, shown0, missed0 = m.screens:at(1):frame_number(), mem:read_u16(at.shown), mem:read_u16(at.missed)
    end
    return a == at.s + 5 and (seed >> 8) & 255 or seed & 255
end)
SAME.port = io_:install_read_tap(0, 0xffff, "keys", function(a, v)
    if not on or over or a & 0xff ~= 0xfe then return end
    local k = keys[n]
    if a & 0x1000 == 0 then
        if k & 2 ~= 0 then v = v & ~16 end
        if k & 1 ~= 0 then v = v & ~8 end
    end
    if a & 0x4000 == 0 and k & 8 ~= 0 then v = v & ~4 end
    if a & 0x8000 == 0 and k & 4 ~= 0 then v = v & ~4 end
    if a & 0x2000 == 0 then
        if k & 16 ~= 0 then v = v & ~2 end
        local h = states[n]
        for b = 0, size - 1 do
            local have, want = mem:read_u8(at.s + b), tonumber(h:sub(2 * b + 1, 2 * b + 2), 16)
            if have ~= want then
                done(string.format("FAIL read %d, byte %d of the state: %02X and not %02X", n, b, have, want))
                return v
            end
        end
        if easy and mem:read_u8(at.s + 10) == 0 and mem:read_u8(at.s + 9) > 1 then mem:write_u8(at.s + 9, 1) end
        n = n + 1
        if n > #keys then done("PASS") end
    end
    return v
end)
