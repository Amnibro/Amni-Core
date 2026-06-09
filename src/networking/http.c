#include <string.h>
#include "amni_core/http.h"

static const char* method_str(amni_http_method_t m) {
    switch (m) {
        case AMNI_HTTP_GET:    return "GET";
        case AMNI_HTTP_POST:   return "POST";
        case AMNI_HTTP_PUT:    return "PUT";
        case AMNI_HTTP_DELETE: return "DELETE";
        case AMNI_HTTP_HEAD:   return "HEAD";
        default: return "GET";
    }
}

int amni_http_request_init(amni_http_request_t* req, amni_http_method_t method,
                           const char* url, const char* host) {
    if (!req || !url || !host) return 0;
    memset(req, 0, sizeof(*req));
    req->method = method;
    strncpy(req->url, url, AMNI_HTTP_URL_LEN - 1);
    strncpy(req->host, host, AMNI_HTTP_HEADER_LEN - 1);
    return 1;
}

int amni_http_add_header(amni_http_request_t* req, const char* name, const char* value) {
    if (!req || !name || !value) return 0;
    if (req->header_count >= AMNI_HTTP_MAX_HEADERS) return 0;
    amni_http_header_t* h = &req->headers[req->header_count++];
    strncpy(h->name, name, AMNI_HTTP_HEADER_LEN - 1);
    strncpy(h->value, value, AMNI_HTTP_HEADER_LEN - 1);
    return 1;
}

/* Simple itoa for Content-Length */
static int uint_to_str(uint32_t val, char* buf, uint32_t size) {
    char tmp[12];
    int len = 0;
    if (val == 0) { tmp[len++] = '0'; }
    else { while (val > 0) { tmp[len++] = '0' + (char)(val % 10); val /= 10; } }
    if ((uint32_t)len >= size) return 0;
    for (int i = 0; i < len; i++) buf[i] = tmp[len - 1 - i];
    buf[len] = '\0';
    return len;
}

int amni_http_serialize(const amni_http_request_t* req, uint8_t* buf,
                        uint32_t buf_size, uint32_t* out_len) {
    if (!req || !buf || !out_len) return 0;

    uint32_t pos = 0;
    const char* mstr = method_str(req->method);
    uint32_t mlen = (uint32_t)strlen(mstr);

    /* Request line: METHOD URL HTTP/1.1\r\n */
    if (pos + mlen + 1 + strlen(req->url) + 11 > buf_size) return 0;
    memcpy(buf + pos, mstr, mlen); pos += mlen;
    buf[pos++] = ' ';
    uint32_t ulen = (uint32_t)strlen(req->url);
    memcpy(buf + pos, req->url, ulen); pos += ulen;
    memcpy(buf + pos, " HTTP/1.1\r\n", 11); pos += 11;

    /* Host header */
    uint32_t hlen = (uint32_t)strlen(req->host);
    if (pos + 6 + hlen + 2 > buf_size) return 0;
    memcpy(buf + pos, "Host: ", 6); pos += 6;
    memcpy(buf + pos, req->host, hlen); pos += hlen;
    buf[pos++] = '\r'; buf[pos++] = '\n';

    /* Additional headers */
    for (uint32_t i = 0; i < req->header_count; i++) {
        uint32_t nlen = (uint32_t)strlen(req->headers[i].name);
        uint32_t vlen = (uint32_t)strlen(req->headers[i].value);
        if (pos + nlen + 2 + vlen + 2 > buf_size) return 0;
        memcpy(buf + pos, req->headers[i].name, nlen); pos += nlen;
        buf[pos++] = ':'; buf[pos++] = ' ';
        memcpy(buf + pos, req->headers[i].value, vlen); pos += vlen;
        buf[pos++] = '\r'; buf[pos++] = '\n';
    }

    /* Content-Length for body */
    if (req->body_len > 0) {
        char cl_str[12];
        int cl_len = uint_to_str(req->body_len, cl_str, sizeof(cl_str));
        if (pos + 16 + (uint32_t)cl_len + 2 > buf_size) return 0;
        memcpy(buf + pos, "Content-Length: ", 16); pos += 16;
        memcpy(buf + pos, cl_str, (uint32_t)cl_len); pos += (uint32_t)cl_len;
        buf[pos++] = '\r'; buf[pos++] = '\n';
    }

    /* End of headers */
    if (pos + 2 > buf_size) return 0;
    buf[pos++] = '\r'; buf[pos++] = '\n';

    /* Body */
    if (req->body_len > 0) {
        if (pos + req->body_len > buf_size) return 0;
        memcpy(buf + pos, req->body, req->body_len);
        pos += req->body_len;
    }

    *out_len = pos;
    return 1;
}

/* Simple helper to find \r\n */
static int find_crlf(const uint8_t* data, uint32_t len, uint32_t start) {
    for (uint32_t i = start; i + 1 < len; i++) {
        if (data[i] == '\r' && data[i + 1] == '\n') return (int)i;
    }
    return -1;
}

/* Simple atoi */
static uint32_t parse_uint(const char* s) {
    uint32_t v = 0;
    while (*s >= '0' && *s <= '9') v = v * 10 + (uint32_t)(*s++ - '0');
    return v;
}

int amni_http_parse_response(const uint8_t* data, uint32_t len, amni_http_response_t* resp) {
    if (!data || !resp || len < 12) return 0;
    memset(resp, 0, sizeof(*resp));

    /* Status line: HTTP/1.1 200 OK\r\n */
    if (memcmp(data, "HTTP/1.", 7) != 0) return 0;

    int line_end = find_crlf(data, len, 0);
    if (line_end < 0) return 0;

    /* Parse status code */
    uint32_t pos = 9; /* skip "HTTP/1.x " */
    resp->status_code = (uint16_t)parse_uint((const char*)data + pos);

    /* Skip past code to status text */
    while (pos < (uint32_t)line_end && data[pos] != ' ') pos++;
    if (pos < (uint32_t)line_end) pos++;
    uint32_t text_len = (uint32_t)line_end - pos;
    if (text_len > 31) text_len = 31;
    memcpy(resp->status_text, data + pos, text_len);

    /* Parse headers */
    pos = (uint32_t)line_end + 2;
    while (pos < len) {
        int next_end = find_crlf(data, len, pos);
        if (next_end < 0 || next_end == (int)pos) { pos += 2; break; } /* empty line = end of headers */

        if (resp->header_count < AMNI_HTTP_MAX_HEADERS) {
            /* Find colon */
            uint32_t colon = pos;
            while (colon < (uint32_t)next_end && data[colon] != ':') colon++;
            if (colon < (uint32_t)next_end) {
                amni_http_header_t* h = &resp->headers[resp->header_count++];
                uint32_t nlen = colon - pos;
                if (nlen > AMNI_HTTP_HEADER_LEN - 1) nlen = AMNI_HTTP_HEADER_LEN - 1;
                memcpy(h->name, data + pos, nlen);
                h->name[nlen] = '\0';

                uint32_t val_start = colon + 1;
                while (val_start < (uint32_t)next_end && data[val_start] == ' ') val_start++;
                uint32_t vlen = (uint32_t)next_end - val_start;
                if (vlen > AMNI_HTTP_HEADER_LEN - 1) vlen = AMNI_HTTP_HEADER_LEN - 1;
                memcpy(h->value, data + val_start, vlen);
                h->value[vlen] = '\0';

                /* Check for Content-Length */
                if (nlen == 14 && memcmp(h->name, "Content-Length", 14) == 0)
                    resp->content_length = parse_uint(h->value);
            }
        }
        pos = (uint32_t)next_end + 2;
    }

    /* Body */
    if (pos < len) {
        resp->body_len = len - pos;
        if (resp->body_len > AMNI_HTTP_BODY_MAX) resp->body_len = AMNI_HTTP_BODY_MAX;
        memcpy(resp->body, data + pos, resp->body_len);
    }

    return 1;
}
