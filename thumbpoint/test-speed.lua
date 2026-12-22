-- Exercise the real hook using a private runtime directory and a mock compositor.
local key, timers
timers={}
hl={
    on=function(event,callback)
        assert(event=="input.keyboard.key")
        key=callback
        return {remove=function() key=nil end}
    end,
    timer=function(cb,opts) timers[opts.timeout]=cb end,
    device=function() end,
    get_config=function(k)
        if k=="input.touchpad.natural_scroll" then return true end
        if k=="input.natural_scroll" then return false end
        return ""
    end
}
local root=assert(os.getenv("XDG_RUNTIME_DIR"))
assert(arg[1] and root==arg[1] and root~="", "use the isolated build harness")
local function has(name)
    local f=io.open(root.."/thumbpoint-zone-"..name,"r")
    if f then f:close() return true end
    return false
end
dofile("zone.lua")
local function expect(mode)
    local grant=assert(io.open(root.."/thumbpoint-zone-grant"))
    assert(grant:read("*a")=="10")
    grant:close()
    assert(has("precise")==(mode=="precise"))
    assert(has("hyper")==(mode=="hyper"))
end
for code,mode in pairs({[50]="precise",[62]="precise",[64]="hyper",[108]="hyper"}) do
    key(code,100,1)
    thumbpoint_zone.begin(true)
    expect(mode)
    key(code,300,0)
    expect(nil)
    key(code,400,1)
    expect(mode)
    key(code,700,0)
    expect(nil)
    key(code,800,1)
    key(code,865,0)
    expect(mode)
    thumbpoint_zone.finish()
    assert(not has("grant") and not has(mode))
end
thumbpoint_zone.begin(false)
expect(nil)
key(64,100,1)
key(50,150,1)
expect("precise")
key(50,400,0)
expect("hyper")
key(38,450,1)
assert(not has("grant") and not has("hyper"))
key(64,500,0)
thumbpoint_zone.begin(true)
assert(not has("grant"))
timers[200]()
thumbpoint_zone.begin(true)
expect(nil)
timers[350]()
assert(not has("grant"))
thumbpoint_zone.close()
assert(not key)
print("Shift, Alt, quick taps, typing cancellation and watchdog passed")
