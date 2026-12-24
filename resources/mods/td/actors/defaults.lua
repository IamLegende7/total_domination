function produce_item(instance_id, resource_id)
    player = api.actor.get_owner(instance_id)
    assert(player > 0)
    resource_count = api.player.get_resource(player, resource_id)
    assert(resource_count)
    return api.player.set_resource(player, resource_id, resource_count+1), resource_count+1
end

function spawn_palace(instance_id)
    x, y = api.actor.get_pos(instance_id)
    assert((x >= 0) and (y >= 0))
    owner = api.actor.get_owner(instance_id)
    assert(owner >= 0)
    faction = api.player.get_faction(owner)
    api.actor.delete(instance_id)
    if faction ~= "td:none" then
        api.actor.spawn(faction.."_palace", owner, x, y) -- TODO: mapping through faction config
        return 0, nil
    end
    return 1, nil
end