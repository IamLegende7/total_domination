function test_status()
    return 0, nil
end

function test_logger()
    api.log(api.LogLevel.Debug,    "Testing logger from mod \"td\"")
    api.log(api.LogLevel.Info,     "Testing logger from mod \"td\"")
    api.log(api.LogLevel.Warning,  "Testing logger from mod \"td\"")
    api.log(api.LogLevel.Error,    "Testing logger from mod \"td\"")
    api.log(api.LogLevel.Critical, "Testing logger from mod \"td\"")
    return 0, nil
end