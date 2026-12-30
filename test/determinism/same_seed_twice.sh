#!/bin/sh
# Runs each seed twice with scattered memory addresses. The logs must be equal.
# Usage: make same-seed

SIM=${1:-bin/sim_shaken}
WORLD="-p 40 -g 12 -m 4 -r 12 -d 12 -j"
LOGS=$(mktemp -d)
trap 'rm -rf "${LOGS}"' EXIT
STATUS=0

compare_runs() {
    for RUN in first second
    do
        if ! ./${SIM} ${WORLD} "$@" > "${LOGS}/${RUN}"
        then
            echo "FAILED: ${SIM} ${WORLD} $*"
            STATUS=1
            return
        fi
    done
    if ! cmp "${LOGS}/first" "${LOGS}/second"
    then
        echo "DIFFERENT: ${SIM} ${WORLD} $*"
        STATUS=1
    fi
}

for OPTIONS in "" "--enable-trade" \
    "--init_prices equilibrium_prices --public_sector_expansion_period 2"
do
    for SEED in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20
    do
        compare_runs -n 6 -e ${SEED} ${OPTIONS}
    done
    compare_runs -n 200 -e 1 ${OPTIONS}
done
[ ${STATUS} -eq 0 ] && echo "Same seed, same run: 63 worlds, each run twice"
exit ${STATUS}
