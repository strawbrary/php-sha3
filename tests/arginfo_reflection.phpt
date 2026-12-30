--TEST--
Verify sha3() arginfo and reflection metadata
--SKIPIF--
<?php if (!extension_loaded("sha3")) print "skip"; ?>
--FILE--
<?php
$rf = new ReflectionFunction('sha3');
var_dump($rf->getNumberOfParameters());
var_dump($rf->getNumberOfRequiredParameters());

$params = $rf->getParameters();
$names = array();
foreach ($params as $p) {
    $names[] = $p->getName();
}
echo implode(',', $names) . "\n";

if ($params[0]->isOptional() || !$params[1]->isOptional() || !$params[2]->isOptional()) {
    echo "BAD OPTIONAL FLAGS\n";
}

if (PHP_VERSION_ID >= 80000) {
    $retType = $rf->getReturnType();
    $retNames = array();
    if ($retType instanceof ReflectionUnionType) {
        foreach ($retType->getTypes() as $t) {
            $retNames[] = $t->getName();
        }
    }
    sort($retNames);
    if ($retNames !== array('false', 'string')) {
        echo "BAD RETURN TYPE: " . implode('|', $retNames) . "\n";
    }

    $expectedTypes = array('string', 'int', 'bool');
    foreach ($expectedTypes as $idx => $expectedType) {
        $paramType = $params[$idx]->getType();
        if (!($paramType instanceof ReflectionNamedType)
            || $paramType->getName() !== $expectedType
            || $paramType->allowsNull()) {
            echo "BAD PARAM TYPE AT $idx\n";
        }
    }

    if (!$params[1]->isDefaultValueAvailable() || $params[1]->getDefaultValue() !== 512
        || !$params[2]->isDefaultValueAvailable() || $params[2]->getDefaultValue() !== false) {
        echo "BAD PARAM DEFAULTS\n";
    }
}
echo "OK\n";
?>
--EXPECT--
int(3)
int(1)
str,outputSize,rawOutput
OK
