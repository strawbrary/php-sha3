--TEST--
Verify sha3() rejects unsupported output lengths safely
--SKIPIF--
<?php if (!extension_loaded("sha3")) print "skip"; ?>
--FILE--
<?php
$sizes = array(~PHP_INT_MAX, -256, 0, 4, 128, 223, 225, 511, 513, 600, 768, 1024, PHP_INT_MAX);
foreach ($sizes as $size) {
    var_dump(sha3('abc', $size));
}
?>
--EXPECTF--
Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)

Warning: Unsupported sha3() output length in %s on line %d
bool(false)
