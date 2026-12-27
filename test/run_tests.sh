#!/bin/sh

STATUS=0
for TEST in test_*.test
do
    echo "* RUNNING ${TEST} ***********"
    ./${TEST} || STATUS=1
done
exit ${STATUS}

