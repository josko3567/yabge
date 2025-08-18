# How to Lua the engine
Manual marshaling of a structure is annoying as fuck, but
a new method has dropped o_O.
FFI's, didn't even know Lua had them but lo and behold
```lua
-- In Lua (requires LuaJIT or compatible FFI)
local ffi = require("ffi")

ffi.cdef[[
    typedef struct {
        int id;
        float x, y;
        char name[32];
    } Entity;
]]

-- Assuming you have a void pointer from C
local function handle_voidptr(voidptr)
    local entity = ffi.cast("Entity*", voidptr)
    print("Entity ID:", entity.id)
    print("Position:", entity.x, entity.y)
    print("Name:", ffi.string(entity.name))
end
```

I saw this. And well id rather deal with the torture that is
libclang and make a custom binary that collects these data structs
from all files listed in a config file than to make a manual marshall
xmva that will only parse pure c data types (int, char*, that ty sh
no structs allowed!!1)

We will have all data structs have a special suffix and prefix like idk.
ya_ecs_component_data_structure ## _name_ ## _st.
We then find all these special data structs, collect them and
place them in a lua file.

We will then expose some ecs functionality to lua, like querying,
spawning & destroying. I think ill skip registering ECS types with
Lua as that is a whole nother bag of things i dont need to do.

A lua script can then be ran by simply having a custom system
that calls it or we can have some nice macro functionality where
we give a file as a argument and create a lua script running
system from that.
YA_ECS_REGISTER_SYSTEM_AS_LUA_SCRIPT(...)
