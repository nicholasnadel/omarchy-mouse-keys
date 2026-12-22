-- Session-only. Do not remap, inspect, suppress or record any keys.
if thumbpoint_zone then thumbpoint_zone.close() end
local base=os.getenv("XDG_RUNTIME_DIR").."/thumbpoint-"
local grant,beat=base.."zone-grant",base.."zone-beat"
local function exists(path)
    local f=io.open(path,"r")
    if not f then return false end
    f:close()
    return true
end
local name="@DEVICE@"
local profile,method=nil,nil
local generation,keys=0,0
local typing=false
local function finish()
    generation=generation+1
    os.remove(grant)
    os.remove(beat)
    if profile~=nil then
        -- Slash owns the same override while its own helper is ready.
        local slash=exists(base.."held") and exists(base.."ready")
        if not slash or method~=nil then
            local settings={name=name,scroll_method=method}
            if not slash then settings.accel_profile=profile end
            hl.device(settings)
        end
        profile,method=nil,nil
    end
end
finish()
local hook=hl.on("input.keyboard.key",function()
    if profile~=nil then finish() end
    typing=true
    keys=keys+1
    local n=keys
    hl.timer(function() if keys==n then typing=false end end,
             {type="oneshot", timeout=200})
end)
local function begin(fingers)
    if profile~=nil then finish() end
    if typing or exists(base.."held") then return end
    profile=hl.get_config("input.accel_profile") or ""
    local n=generation
    local function check()
        if n~=generation then return end
        if not os.remove(beat) then finish() return end
        hl.timer(check,{type="oneshot", timeout=350})
    end
    -- Recover automatically if the reader exits with a thumb down.
    hl.timer(check,{type="oneshot", timeout=350})
    local settings={name=name,accel_profile="custom 1 0 0"}
    if fingers then
        -- Let libinput handle taps but avoid duplicate, inverted scrolling.
        method=hl.get_config("input.scroll_method") or ""
        settings.scroll_method="no_scroll"
    end
    hl.device(settings)
    local f=io.open(grant,"w")
    if not f then finish() else f:close() end
end
thumbpoint_zone={begin=begin,finish=finish,close=function()
    finish()
    hook:remove()
    thumbpoint_zone=nil
end}
