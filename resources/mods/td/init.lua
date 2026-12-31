api.log(api.LogLevel.Info, "Loading "..api.mod_id.."..")

api.registry.load_file("textures", "$resource_dir$/registry/textures.jsonc")
api.registry.load_file("actors", "$resource_dir$/registry/actors.jsonc")
api.registry.load_file("resources", "$resource_dir$/registry/resources.jsonc")
api.registry.load_file("cards", "$resource_dir$/registry/cards.jsonc")

api.include("tests.lua")
api.include("ui.lua")
api.include("actors/defaults.lua")

function nothing()
    return 0
end