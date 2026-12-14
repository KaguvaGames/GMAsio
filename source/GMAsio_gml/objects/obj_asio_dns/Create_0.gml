/// DNS demo: asio_resolve calls its callback exactly once per lookup, with every address found.
st = { hosts: ["localhost", "gamemaker.io", "example.com", "no-such-host.invalid"], results: {} };
st.lookup = method(st, function()
{
    results = {};
    var _st = self;
    for (var _i = 0; _i < array_length(hosts); _i++)
    {
        results[$ hosts[_i]] = "...";
        asio_resolve(hosts[_i], method({ s: _st }, function(_r)
        {
            s.results[$ _r.host] = _r.success ? string_join_ext(", ", _r.addresses) : "failed: " + _r.message;
        }));
    }
});
st.lookup();
