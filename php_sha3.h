#ifndef PHP_SHA3_H
#define PHP_SHA3_H

PHP_FUNCTION(sha3);

extern zend_module_entry sha3_module_entry;
#define phpext_sha3_ptr &sha3_module_entry

#if defined(ZTS) && defined(COMPILE_DL_SHA3) && defined(ZEND_ENABLE_STATIC_TSRMLS_CACHE) && defined(ZEND_MODULE_API_NO) && ZEND_MODULE_API_NO >= 20151012
ZEND_TSRMLS_CACHE_EXTERN()
#endif

#endif

/* https://github.com/strawbrary/php-sha3 */
