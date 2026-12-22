-- Session-only. Track Shift and Alt without swallowing key events.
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
-- Hyprland reports XKB codes (evdev + 8). Track only these four modifiers.
local modifiers={[50]="precise",[62]="precise",[64]="hyper",[108]="hyper"}
local down,latched,tap={},nil,nil
local precise,hyper=base.."zone-precise",base.."zone-hyper"
local function speed()
    os.remove(precise)
    os.remove(hyper)
    if profile==nil then return end
    local mode=latched
    if down[50] or down[62] then mode="precise"
    elseif down[64] or down[108] then mode="hyper" end
    if mode then
        local f=io.open(mode=="precise" and precise or hyper,"w")
        if f then f:close() end
    end
end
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
    latched,tap=nil,nil
    speed()
end
finish()
local hook=hl.on("input.keyboard.key",function(code,ms,state)
    local mode=modifiers[code]
    if mode then
        if state==1 then
            if down[code] then return end
            -- A short tap after touchdown keeps the speed until lift.
            -- Apps can then scroll vertically with Shift released.
            if profile and not next(down) then
                tap={code=code,ms=ms,prior=latched}
            else tap=nil end
            latched=nil
            down[code]=true
        else
            down[code]=nil
            if tap and tap.code==code and ms>=tap.ms and ms-tap.ms<160 and tap.prior~=mode then
                latched=mode
            end
            tap=nil
        end
        if profile~=nil then speed() end
        return
    end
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
    speed()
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
    if not f then finish() return end
    -- Wayland finger axes bypass libinput. The wheel fallback is a mouse
    -- and therefore already gets the desktop's mouse direction applied.
    local pad=hl.get_config("input.touchpad.natural_scroll")
    local mouse=hl.get_config("input.natural_scroll")
    f:write(pad and "1" or "0", mouse and "1" or "0")
    f:close()
end
thumbpoint_zone={begin=begin,finish=finish,close=function()
    finish()
    hook:remove()
    thumbpoint_zone=nil
end}
