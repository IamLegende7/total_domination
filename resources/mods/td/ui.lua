function change_selected_x(widget_id, step_size)
    -- in-bounds-checks are done by the c++ code
    x, y = api.widget.map_view_get_selected(widget_id)
    api.widget.map_view_set_selected(widget_id, x+step_size, y)
    return 0, nil
end

function change_selected_y(widget_id, step_size)
    x, y = api.widget.map_view_get_selected(widget_id)
    api.widget.map_view_set_selected(widget_id, x, y+step_size)
    return 0, nil
end


-- dev
function dev_spawn_lumberjack(widget_id)
    x, y = api.widget.map_view_get_selected(widget_id)
    status = api.actor.spawn("td:industrial_lumberjack", 0, x, y, false)
    return status, nil
end

function dev_next_round(widget_id)
    api.next_round()
    return 0, nil
end