#!/bin/sh
echo "Running unit tests:"
: > tests/tests.log

failed=0
for i in "$@"
do
    if [ -x "$i" ]
    then
        echo "--- Running $i ---"
        if $VALGRIND "./$i" 2>> tests/tests.log
        then
            echo "$i PASS"
        else
            echo "$i FAIL (see tests/tests.log for stderr/valgrind details)"
            failed=1
        fi
    fi
done

echo ""
exit $failed
