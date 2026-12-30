PHP SHA-3 (Keccak) Extension
============================

[![CI](https://github.com/strawbrary/php-sha3/actions/workflows/ci.yml/badge.svg)](https://github.com/strawbrary/php-sha3/actions/workflows/ci.yml)

This PHP extension is a wrapper for the reference implementation of the SHA-3 (Keccak) hash function. SHA-3 is intended to replace older general use hash functions such as SHA-2 and MD5. The algorithm was designed by Guido Bertoni, Joan Daemen, Michaël Peeters and Gilles Van Assche.

This extension uses the final FIPS 202 standard published on August 5, 2015.

> **Note:** PHP 7.1 and newer include native `sha3-224`, `sha3-256`, `sha3-384`, and `sha3-512` support in core `hash()` and `hash_hmac()`. You only need this extension on PHP < 7.1 or when maintaining code that calls `sha3()` directly.

Installation
------------

### Linux / macOS
1. `git clone https://github.com/strawbrary/php-sha3`
1. `cd php-sha3`
1. `phpize`
1. `./configure --enable-sha3`
1. `make`
1. `make test` *(optional)*
1. `make install` *(use `sudo make install` if installing into a system PHP directory)*
1. Add the following line to your `php.ini` file:

```ini
extension=sha3.so
```

You may need to restart your httpd/FPM to load the extension. You can verify it is loaded by running `php -m` or looking for `sha3` in `phpinfo()`.

### Windows

#### Prebuilt DLLs
Tagged releases attach prebuilt `php_sha3.dll` archives for PHP 8.1–8.5 (`x64`/`x86`, `ts`/`nts`) on the [GitHub Releases](https://github.com/strawbrary/php-sha3/releases) page. Download the archive that matches your PHP installation's **PHP major.minor version**, **thread safety** (`ts` vs `nts`), **Visual C++ toolset** (`vs16` / `vs17`), and **architecture** (`x64` vs `x86`), copy `php_sha3.dll` into PHP's `ext\` directory, and enable it in `php.ini`.

#### Building from Source (PHP SDK)
1. Check your installed PHP build parameters with `php -i` and note:
   * **PHP Version** (e.g., `8.3`)
   * **Architecture** (`x64` or `x86`)
   * **Thread Safety** (`enabled` = `ts`, `disabled` = `nts`)
   * **Compiler** (e.g., `Visual C++ 2019` = `vs16` for PHP 8.0–8.3, `Visual C++ 2022` = `vs17` for PHP 8.4–8.5, `Visual C++ 2026` = `vs18` for PHP 8.6+)
1. Install **Visual Studio** (or **Build Tools for Visual Studio**) with the **Desktop development with C++** workload matching your PHP compiler toolset.
1. Download [php-sdk-binary-tools](https://github.com/php/php-sdk-binary-tools) and the matching **PHP Development Pack** (`php-devel-pack-<version>[-nts]-Win32-<vs16|vs17|vs18>-<x64|x86>.zip`, omitting `-nts` for Thread Safe builds) from [windows.php.net/download](https://windows.php.net/download/).
1. Open the PHP SDK shell matching your compiler and architecture (for example `phpsdk-vs16-x64.bat` or `phpsdk-vs17-x64.bat`), add the extracted `php-devel-pack` directory (and your PHP binary directory) to `PATH`, and run (replace `C:\path\to\php` with your PHP installation directory; `--with-prefix` may be omitted only if PHP is installed in `C:\php`):

```bat
git clone https://github.com/strawbrary/php-sha3
cd php-sha3
phpize
configure --enable-sha3 --with-prefix=C:\path\to\php
nmake
set NO_INTERACTION=1
nmake test TESTS=tests
```

1. Copy the compiled `php_sha3.dll` (from `x64\Release_TS\` for x64 TS, `x64\Release\` for x64 NTS, or `Release_TS\` / `Release\` for x86) into your PHP `ext\` directory.
1. In your `php.ini`, ensure `extension_dir = "ext"` is uncommented and enable the extension:

```ini
extension_dir = "ext"

; PHP 7.2+
extension=sha3

; PHP 7.1 and earlier
; extension=php_sha3.dll
```

Restart your web server / PHP FastCGI service and verify with `php -m` or `phpinfo()`.

Usage
----
```php
string|false sha3 ( string $str [, int $outputSize = 512, bool $rawOutput = false ] )
```

* `$str`: The string to hash
* `$outputSize`: The FIPS 202 bit length of the output hash (`224`, `256`, `384`, or `512`; defaults to `512`)
* `$rawOutput`: If set to `true`, then the hash is returned in raw binary format
* Return value: A hex (or raw binary) string containing the SHA-3 hash of the input string, or `false` (with an `E_WARNING`) if `$outputSize` is unsupported

Examples
--------
```php
echo sha3('');
```

a69f73cca23a9ac5c8b567dc185a756e97c982164fe25859e0d1dcc1475c80a615b2123af1f5f94c11e3e9402c3ac558f500199d95b6d3e301758586281dcd26

```php
echo sha3('', 256);
```

a7ffc6f8bf1ed76651c14756a061d662f580ff4de43b49fa82d80a4b80f8434a

```php
echo sha3('foobar', 384);
```

0fa8abfbdaf924ad307b74dd2ed183b9a4a398891a2f6bac8fd2db7041b77f068580f9c6c66f699b496c2da1cbcc7ed8


License
--------
[MIT](LICENSE)
