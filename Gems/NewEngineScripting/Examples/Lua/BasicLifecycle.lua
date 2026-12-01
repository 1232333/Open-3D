-- NewEngine Lua lifecycle example.
-- The runtime provides these globals:
-- owner_entity_id, delta_time, fixed_delta_time, game_time

function OnCreate()
    print("[NewEngine] Lua script created:", NewEngine_GetEntityName(owner_entity_id))
end

function OnActivate()
    print("[NewEngine] Lua script activated")
end

function OnUpdate()
    -- Shared Core API is reflected through O3DE BehaviorContext.
    if NewEngine_IsEntityActive(owner_entity_id) then
        local dt = NewEngine_GetDeltaTime()
        -- Put per-frame gameplay logic here.
    end
end

function OnFixedUpdate()
    -- Put deterministic fixed-step gameplay logic here.
end

function OnDeactivate()
    print("[NewEngine] Lua script deactivated")
end

function OnDestroy()
    print("[NewEngine] Lua script destroyed")
end
