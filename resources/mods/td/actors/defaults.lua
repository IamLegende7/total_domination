function produce_item(instance_id, resource_id)
    player = api.actor.get_owner(instance_id)
    assert(player >= 0)
    resource_count = api.player.get_resource(player, resource_id)
    assert(resource_count >= 0)
    return api.player.set_resource(player, resource_id, resource_count+1), resource_count+1
end

function spawn_actor(actor_id, owner, x, y, ignore_occupied)
    return api.actor.construct(actor_id, owner, x, y, ignore_occupied), nil
end

function spawn_palace(actor_id, owner, x, y, ignore_occupied)
    faction = api.player.get_faction(owner)
    if faction ~= "td:none" then
        result = api.actor.spawn(faction.."_palace", owner, x, y, ignore_occupied) -- TODO: mapping through faction config
        return result, nil
    end
    return 1, nil
end