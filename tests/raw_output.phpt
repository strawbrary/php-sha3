--TEST--
Verify sha3() raw binary output and binary-safe input handling
--SKIPIF--
<?php if (!extension_loaded("sha3")) print "skip"; ?>
--FILE--
<?php
$inputs = array('', 'abc', "\x00abc\x00\xff", 'The quick brown fox jumps over the lazy dog');
$sizes = array(224, 256, 384, 512);

foreach ($inputs as $input) {
    if (sha3($input) !== sha3($input, 512, false)) {
        echo "DEFAULT ARG MISMATCH\n";
    }
}

foreach ($sizes as $bits) {
    foreach ($inputs as $input) {
        $raw = sha3($input, $bits, true);
        $hex = sha3($input, $bits, false);
        if (strlen($raw) !== ($bits / 8) || bin2hex($raw) !== $hex) {
            echo "MISMATCH for bits=$bits\n";
        }
    }
}
echo "OK\n";
?>
--EXPECT--
OK
