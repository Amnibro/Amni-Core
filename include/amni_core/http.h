#ifndef AMNI_CORE_HTTP_H
#define AMNI_CORE_HTTP_H
#include <stdint.h>

#define AMNI_HTTP_MAX_HEADERS  16u
#define AMNI_HTTP_HEADER_LEN   64u
#define AMNI_HTTP_URL_LEN      128u
#define AMNI_HTTP_BODY_MAX     4096u

/* HTTP methods */
typedef enum {
    AMNI_HTTP_GET = 0,
    AMNI_HTTP_POST,
    AMNI_HTTP_PUT,
    AMNI_HTTP_DELETE,
    AMNI_HTTP_HEAD
} amni_http_method_t;

/* HTTP header */
typedef struct {
    char name[AMNI_HTTP_HEADER_LEN];
    char value[AMNI_HTTP_HEADER_LEN];
} amni_http_header_t;

/* HTTP request */
typedef struct {
    amni_http_method_t method;
    char url[AMNI_HTTP_URL_LEN];
    char host[AMNI_HTTP_HEADER_LEN];
    amni_http_header_t headers[AMNI_HTTP_MAX_HEADERS];
    uint32_t header_count;
    uint8_t body[AMNI_HTTP_BODY_MAX];
    uint32_t body_len;
} amni_http_request_t;

/* HTTP response */
typedef struct {
    uint16_t status_code;
    char status_text[32];
    amni_http_header_t headers[AMNI_HTTP_MAX_HEADERS];
    uint32_t header_count;
    uint8_t body[AMNI_HTTP_BODY_MAX];
    uint32_t body_len;
    uint32_t content_length;
} amni_http_response_t;

int amni_http_request_init(amni_http_request_t* req, amni_http_method_t method,
                           const char* url, const char* host);
int amni_http_add_header(amni_http_request_t* req, const char* name, const char* value);
int amni_http_serialize(const amni_http_request_t* req, uint8_t* buf,
                        uint32_t buf_size, uint32_t* out_len);
int amni_http_parse_response(const uint8_t* data, uint32_t len, amni_http_response_t* resp);

#endif
