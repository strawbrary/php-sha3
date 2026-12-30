#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "php.h"
#include "ext/standard/info.h"
#include "KeccakHash.h"
#include "php_sha3.h"

#define PHP_SHA3_NAME "sha3"
#define PHP_SHA3_VERSION "0.2.0"
#define PHP_SHA3_STANDARD_VERSION "FIPS 202"
#define PHP_SHA3_MAX_HASH_BYTES (512 / 8)

#if defined(PHP_VERSION_ID) && PHP_VERSION_ID >= 80000
ZEND_BEGIN_ARG_WITH_RETURN_TYPE_MASK_EX(arginfo_sha3, 0, 1, MAY_BE_STRING|MAY_BE_FALSE)
    ZEND_ARG_TYPE_INFO(0, str, IS_STRING, 0)
    ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, outputSize, IS_LONG, 0, "512")
    ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, rawOutput, _IS_BOOL, 0, "false")
ZEND_END_ARG_INFO()
#else
ZEND_BEGIN_ARG_INFO_EX(arginfo_sha3, 0, 0, 1)
    ZEND_ARG_INFO(0, str)
    ZEND_ARG_INFO(0, outputSize)
    ZEND_ARG_INFO(0, rawOutput)
ZEND_END_ARG_INFO()
#endif

static const zend_function_entry sha3_functions[] = {
    PHP_FE(sha3, arginfo_sha3)
    PHP_FE_END
};

static void php_sha3_bin2hex(char *out, const unsigned char *in, size_t in_len)
{
    static const char hexits[17] = "0123456789abcdef";
    size_t i;

    for (i = 0; i < in_len; i++) {
        out[2 * i]     = hexits[in[i] >> 4];
        out[2 * i + 1] = hexits[in[i] & 0x0f];
    }
    out[2 * in_len] = '\0';
}

#if defined(ZTS) && defined(COMPILE_DL_SHA3) && defined(ZEND_ENABLE_STATIC_TSRMLS_CACHE) && defined(ZEND_MODULE_API_NO) && ZEND_MODULE_API_NO >= 20151012
PHP_RINIT_FUNCTION(sha3)
{
    (void)type;
    (void)module_number;
    ZEND_TSRMLS_CACHE_UPDATE();
    return SUCCESS;
}
#endif

PHP_MINFO_FUNCTION(sha3)
{
    (void)zend_module;
    php_info_print_table_start();
    php_info_print_table_row(2, "sha3 support", "enabled");
    php_info_print_table_row(2, "extension version",  PHP_SHA3_VERSION);
    php_info_print_table_row(2, "standard version", PHP_SHA3_STANDARD_VERSION);
    php_info_print_table_end();
}

zend_module_entry sha3_module_entry = {
#if ZEND_MODULE_API_NO >= 20010901
    STANDARD_MODULE_HEADER,
#endif
    PHP_SHA3_NAME,
    sha3_functions,
    NULL,
    NULL,
#if defined(ZTS) && defined(COMPILE_DL_SHA3) && defined(ZEND_ENABLE_STATIC_TSRMLS_CACHE) && defined(ZEND_MODULE_API_NO) && ZEND_MODULE_API_NO >= 20151012
    PHP_RINIT(sha3),
#else
    NULL,
#endif
    NULL,
    PHP_MINFO(sha3),
#if ZEND_MODULE_API_NO >= 20010901
     PHP_SHA3_VERSION,
#endif
    STANDARD_MODULE_PROPERTIES
};

#ifdef COMPILE_DL_SHA3
#if defined(ZTS) && defined(ZEND_ENABLE_STATIC_TSRMLS_CACHE) && defined(ZEND_MODULE_API_NO) && ZEND_MODULE_API_NO >= 20151012
ZEND_TSRMLS_CACHE_DEFINE()
#endif
ZEND_GET_MODULE(sha3)
#endif

PHP_FUNCTION(sha3)
{
#if ZEND_MODULE_API_NO >= 20151012
    zend_long hashBitLength = 512;
    size_t hashByteLength;
    size_t dataByteLength;
#else
    long hashBitLength = 512;
    int hashByteLength;
    int dataByteLength;
#endif
    char *data;
#if defined(PHP_VERSION_ID) && PHP_VERSION_ID >= 80000
    bool rawOutput = false;
#else
    zend_bool rawOutput = 0;
#endif
    BitSequence hashVal[PHP_SHA3_MAX_HASH_BYTES];
    Keccak_HashInstance hashInstance;
    HashReturn ret;
    const unsigned char *cursor;
    size_t remaining;
    const size_t maxChunkBytes = ((size_t)-1 / 8) & ~(size_t)7;

#if ZEND_MODULE_API_NO >= 20151012
    if (zend_parse_parameters(ZEND_NUM_ARGS(), "s|lb", &data, &dataByteLength, &hashBitLength, &rawOutput) == FAILURE) {
        return;
    }
#else
    if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "s|lb", &data, &dataByteLength, &hashBitLength, &rawOutput) == FAILURE) {
        return;
    }
    if (dataByteLength < 0) {
        zend_error(E_WARNING, "Invalid sha3() input length");
        RETURN_FALSE;
    }
#endif

    switch (hashBitLength) {
        case 224:
            ret = Keccak_HashInitialize_SHA3_224(&hashInstance);
            break;
        case 256:
            ret = Keccak_HashInitialize_SHA3_256(&hashInstance);
            break;
        case 384:
            ret = Keccak_HashInitialize_SHA3_384(&hashInstance);
            break;
        case 512:
            ret = Keccak_HashInitialize_SHA3_512(&hashInstance);
            break;
        default:
            zend_error(E_WARNING, "Unsupported sha3() output length");
            RETURN_FALSE;
    }

    if (ret != SHA3_SUCCESS) {
        zend_error(E_WARNING, "Failed to initialize sha3() hash instance");
        RETURN_FALSE;
    }

#if ZEND_MODULE_API_NO >= 20151012
    hashByteLength = (size_t)(hashBitLength / 8);
#else
    hashByteLength = (int)(hashBitLength / 8);
#endif
#ifdef ZEND_ASSERT
    ZEND_ASSERT((size_t)hashByteLength <= sizeof(hashVal));
#endif
    if ((size_t)hashByteLength > sizeof(hashVal)) {
        zend_error(E_WARNING, "Unsupported sha3() output length");
        RETURN_FALSE;
    }

    cursor = (const unsigned char *)data;
    remaining = (size_t)dataByteLength;
    while (remaining > 0) {
        size_t chunk = remaining > maxChunkBytes ? maxChunkBytes : remaining;
        ret = Keccak_HashUpdate(&hashInstance, cursor, chunk * 8);
        if (ret != SHA3_SUCCESS) {
            zend_error(E_WARNING, "Failed to update sha3() hash instance");
            RETURN_FALSE;
        }
        cursor += chunk;
        remaining -= chunk;
    }

    ret = Keccak_HashFinal(&hashInstance, hashVal);
    if (ret != SHA3_SUCCESS) {
        zend_error(E_WARNING, "Failed to finalize sha3() hash instance");
        RETURN_FALSE;
    }

    if (rawOutput) {
#if ZEND_MODULE_API_NO >= 20151012
        RETURN_STRINGL((char *)hashVal, hashByteLength);
#else
        RETURN_STRINGL((char *)hashVal, hashByteLength, 1);
#endif
    } else {
#if ZEND_MODULE_API_NO >= 20151012
        zend_string *hexDigest = zend_string_alloc(hashByteLength * 2, 0);

        php_sha3_bin2hex(ZSTR_VAL(hexDigest), hashVal, hashByteLength);
        RETURN_NEW_STR(hexDigest);
#else
        char *hexDigest = safe_emalloc((size_t)hashByteLength, 2, 1);

        php_sha3_bin2hex(hexDigest, hashVal, (size_t)hashByteLength);
        RETURN_STRINGL(hexDigest, hashByteLength * 2, 0);
#endif
    }
}
