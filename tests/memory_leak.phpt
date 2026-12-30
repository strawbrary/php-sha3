--TEST--
Verify sha3() does not leak memory on repeated calls
--SKIPIF--
<?php
if (!extension_loaded("sha3")) die("skip sha3 extension not loaded");
if (getenv("USE_ZEND_ALLOC") === "0") die("skip Zend MM disabled");
?>
--FILE--
<?php
$i = 0;
$before = 0;
$after = 0;
$r = null;

for ($i = 0; $i < 200; $i++) {
    $r = sha3('test', 256);
    sha3('test', 512);
    sha3('test', 256, true);
}

$before = memory_get_usage();
for ($i = 0; $i < 20000; $i++) {
    $r = sha3('test', 256);
    sha3('test', 512);
    sha3('test', 256, true);
}
$after = memory_get_usage();

if (($after - $before) > 4096) {
    echo "Memory grew by " . ($after - $before) . " bytes\n";
} else {
    echo "OK\n";
}
?>
--EXPECT--
OK
