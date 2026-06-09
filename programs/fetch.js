import * as std from "std";
export function fetch(url, opts) {
    opts = opts || {};
    var u = url.indexOf("https://") === 0 ? (opts.requireTrust ? "amnisv://" : "amnis://") + url.substring(8) : url.indexOf("http://") === 0 ? "amni://" + url.substring(7) : url;
    var method = (opts.method || "GET").toUpperCase();
    if (method !== "GET" && opts.body != null) {
        var bodystr = typeof opts.body === "string" ? opts.body : JSON.stringify(opts.body);
        var hdrlines = "";
        if (opts.headers) { for (var k in opts.headers) hdrlines += (hdrlines ? "\r\n" : "") + k + ": " + opts.headers[k]; }
        u = u + "#" + (hdrlines ? hdrlines + "\r\n\r\n" : "") + bodystr;
    }
    var tries = opts.retries != null ? opts.retries : 3;
    var f = null;
    for (var attempt = 0; attempt < tries && !f; attempt++) f = std.open(u, "r");
    if (!f) return null;
    var raw = f.readAsString();
    f.close();
    var sep = raw.indexOf("\r\n\r\n");
    var hp = sep >= 0 ? raw.substring(0, sep) : raw;
    var body = sep >= 0 ? raw.substring(sep + 4) : "";
    var lines = hp.split(/\r?\n/);
    var sm = (lines[0] || "").match(/\s(\d{3})(\s|$)/);
    var status = sm ? parseInt(sm[1], 10) : 0;
    var headers = {};
    for (var i = 1; i < lines.length; i++) {
        var c = lines[i].indexOf(":");
        if (c > 0) headers[lines[i].substring(0, c).trim().toLowerCase()] = lines[i].substring(c + 1).trim();
    }
    return {
        status: status,
        statusLine: lines[0] || "",
        headers: headers,
        body: body,
        json: function () { return JSON.parse(body); }
    };
}
export function apiPost(url, token, obj) {
    var headers = { "Content-Type": "application/json" };
    if (token) headers["Authorization"] = "Bearer " + token;
    var r = fetch(url, { method: "POST", body: obj, headers: headers, requireTrust: true });
    return r ? { status: r.status, headers: r.headers, body: r.body, json: function () { return JSON.parse(r.body); } } : null;
}
export function claudeReq(model, messages, key, maxTokens) {
    var headers = { "x-api-key": key || "", "anthropic-version": "2023-06-01", "content-type": "application/json" };
    var body = { model: model || "claude-opus-4-8", max_tokens: maxTokens || 64, messages: messages };
    var r = fetch("https://api.anthropic.com/v1/messages", { method: "POST", body: body, headers: headers, requireTrust: true, retries: 1 });
    return r ? { status: r.status, headers: r.headers, body: r.body, json: function () { return JSON.parse(r.body); } } : null;
}
export function parseSSE(body) {
    var out = [];
    var blocks = (body || "").split(/\n\n/);
    for (var i = 0; i < blocks.length; i++) {
        var lines = blocks[i].split(/\n/);
        var data = "";
        for (var j = 0; j < lines.length; j++) { if (lines[j].indexOf("data:") === 0) data += lines[j].substring(5).replace(/^\s/, ""); }
        if (data) { try { out.push(JSON.parse(data)); } catch (e) { out.push({ raw: data }); } }
    }
    return out;
}
export function claudeStream(model, messages, key, maxTokens) {
    var headers = { "x-api-key": key || "", "anthropic-version": "2023-06-01", "content-type": "application/json" };
    var body = { model: model || "claude-opus-4-8", max_tokens: maxTokens || 64, stream: true, messages: messages };
    var r = fetch("https://api.anthropic.com/v1/messages", { method: "POST", body: body, headers: headers, requireTrust: true, retries: 1 });
    return r ? { status: r.status, body: r.body, events: parseSSE(r.body) } : null;
}
