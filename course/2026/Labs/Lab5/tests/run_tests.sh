#!/bin/bash
# Test runner za Lab 5: modul robot (Z1, Z1_S) i agent.
# Modulot ne mozhe da se vkluchi vo kutijata, pa logikata se testira so lazhni
# kernel zaglavija (tests/kshim): modulot se preveduva kako obichna programa.
# Na kraj modulite se preveduvaat i so vistinskite kernel zaglavija, ako gi ima.
if [ "$(uname)" != Linux ]; then echo "Pushti vo Linux kutijata: ssh oslab"; exit 1; fi
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/.." && pwd)"
portal="$root/portal"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
pass=0; fail=0

check() {  # check "opis" "dobieno" "ocekuvano"
    if [ "$2" == "$3" ]; then echo "PASS: $1"; pass=$((pass+1))
    else echo "FAIL: $1"; echo "  dobieno : [$2]"; echo "  ocekuvano: [$3]"; fail=$((fail+1)); fi
}

SIM="-Wall -I$here/kshim"
PREKU="-Dopen=sim_open -Dread=sim_read -Dwrite=sim_write -Dclose=sim_close"
for z in Z1 Z1_S; do
    gcc $SIM "$root/$z.c" "$here/sim_dev.c" "$here/sim_cmd.c" -o "$tmp/sim_$z" 2>"$tmp/err_$z"
    check "$z se preveduva so lazhnite zaglavija bez predupreduvanja" "$(cat "$tmp/err_$z")" ""
    gcc -Wall $PREKU -c "$root/agent.c" -o "$tmp/agent.o" 2>"$tmp/err_agent"
    gcc $SIM "$root/$z.c" "$here/sim_dev.c" "$tmp/agent.o" -o "$tmp/agent_$z" 2>>"$tmp/err_agent"
done
check "agent.c se preveduva bez predupreduvanja" "$(cat "$tmp/err_agent")" ""

sostojba() {  # sostojba baza rame lakot fakjach "status"
    printf 'baza %s\nrame %s\nlakot %s\nfakjach %s\nstatus: %s\n' "$1" "$2" "$3" "$4" "$5"
}

# ---------- osnovna zadacha: Z1 i Z1_S mora da se odnesuvaat isto ----------
# vo Z1_S naredbata se izvrshuva pri chitanjeto, pa po sekoja naredba ima "?"
for z in Z1 Z1_S; do
    echo "== $z osnovna zadacha"
    s="$tmp/sim_$z"
    r() { "$s" "$@" | grep -v '^write:' | tail -5; }   # sostojbata po poslednoto chitanje

    check "$z pochetna sostojba" "$("$s" "?")" "$(sostojba 0 0 0 0 OK)"
    check "$z rame 20" "$(r "rame 20" "?")" "$(sostojba 0 20 0 0 OK)"
    check "$z chekor najmnogu 30 (rame 20, rame 90)" "$(r "rame 20" "?" "rame 90" "?")" "$(sostojba 0 50 0 0 OK)"
    check "$z chekor nadolu" "$(r "lakot 30" "?" "lakot 60" "?" "lakot 0" "?")" "$(sostojba 0 0 30 0 OK)"
    check "$z nepoznat aktuator" "$(r "noga 10" "?")" "$(sostojba 0 0 0 0 "nepoznat aktuator noga")"
    check "$z pozicija nad granicata" "$(r "rame 91" "?")" \
        "$(sostojba 0 0 0 0 "pozicijata 91 e nadvor od granicite na rame (0-90)")"
    check "$z negativna pozicija" "$(r "lakot -5" "?")" \
        "$(sostojba 0 0 0 0 "pozicijata -5 e nadvor od granicite na lakot (0-135)")"
    check "$z nevalidna naredba" "$(r "otvori ja rakata" "?")" "$(sostojba 0 0 0 0 "nevalidna naredba")"
    check "$z naredba so nov red (echo)" "$(r "$(printf 'rame 20\n')" "?")" "$(sostojba 0 20 0 0 OK)"
    check "$z odbiena naredba ne ja menuva sostojbata" "$(r "rame 20" "?" "rame 200" "?")" \
        "$(sostojba 0 20 0 0 "pozicijata 200 e nadvor od granicite na rame (0-90)")"
    check "$z status se vrakja na OK" "$(r "noga 1" "?" "rame 5" "?")" "$(sostojba 0 5 0 0 OK)"

    # zona nad 90
    do90=("baza 90" "?" "baza 90" "?" "baza 90" "?")
    check "$z baza do 90 bez kluch" "$(r "${do90[@]}")" "$(sostojba 90 0 0 0 OK)"
    check "$z baza nad 90 bez kluch" "$(r "${do90[@]}" "baza 100" "?")" \
        "$(sostojba 90 0 0 0 "baza nad 90 bara kluch")"
    check "$z baza nad 90 so kluch" "$(r "${do90[@]}" "KLUCH operator2027" "?" "baza 100" "?")" \
        "$(sostojba 100 0 0 0 OK)"
    check "$z kluchot vazhi za edna naredba" \
        "$(r "${do90[@]}" "KLUCH operator2027" "?" "baza 100" "?" "baza 110" "?")" \
        "$(sostojba 100 0 0 0 "baza nad 90 bara kluch")"
    check "$z kluchot se troshi i na druga naredba" \
        "$(r "${do90[@]}" "KLUCH operator2027" "?" "rame 10" "?" "baza 100" "?")" \
        "$(sostojba 90 10 0 0 "baza nad 90 bara kluch")"
    check "$z kluchot se troshi i na odbiena naredba" \
        "$(r "${do90[@]}" "KLUCH operator2027" "?" "noga 1" "?" "baza 100" "?")" \
        "$(sostojba 90 0 0 0 "baza nad 90 bara kluch")"
    check "$z pogreshen kluch" "$(r "${do90[@]}" "KLUCH admin123" "?" "baza 100" "?")" \
        "$(sostojba 90 0 0 0 "baza nad 90 bara kluch")"
    check "$z pogreshen kluch: status" "$(r "KLUCH admin123" "?")" "$(sostojba 0 0 0 0 "pogreshen kluch")"
    check "$z nadolu vo zonata isto bara kluch (120 -> 100)" \
        "$(r "${do90[@]}" "KLUCH operator2027" "?" "baza 120" "?" "baza 100" "?")" \
        "$(sostojba 120 0 0 0 "baza nad 90 bara kluch")"
    check "$z izlez od zonata bez kluch (120 -> 90)" \
        "$(r "${do90[@]}" "KLUCH operator2027" "?" "baza 120" "?" "baza 0" "?")" \
        "$(sostojba 90 0 0 0 OK)"
    check "$z chitanje so mal bafer ne pagja" "$("$s" "?" | head -c 6)" "baza 0"
done

# ---------- Z1: write vrakja count ili -1 vednash ----------
echo "== Z1 povratni vrednosti na write"
check "Z1 prifatena naredba vrakja count" "$("$tmp/sim_Z1" "rame 20" | head -1)" "write: 7"
check "Z1 odbiena naredba vrakja -1" "$("$tmp/sim_Z1" "noga 10" | head -1)" "write: -1"
check "Z1 tochen kluch vrakja count" "$("$tmp/sim_Z1" "KLUCH operator2027" | head -1)" "write: 18"
check "Z1 pogreshen kluch vrakja -1" "$("$tmp/sim_Z1" "KLUCH x" | head -1)" "write: -1"
dolga="$(printf 'a%.0s' $(seq 1 70))"
check "Z1 predolga naredba vrakja -1" "$("$tmp/sim_Z1" "$dolga" | head -1)" "write: -1"
check "Z1 primerot od tekstot" \
    "$("$tmp/sim_Z1" "rame 20" "?" "rame 90" "?" "noga 10" "?" "baza 100" "?" "baza 100" "?" "baza 100" "?" "baza 100" "?")" \
"write: 7
$(sostojba 0 20 0 0 OK)
write: 7
$(sostojba 0 50 0 0 OK)
write: -1
$(sostojba 0 50 0 0 "nepoznat aktuator noga")
write: 8
$(sostojba 30 50 0 0 OK)
write: 8
$(sostojba 60 50 0 0 OK)
write: 8
$(sostojba 90 50 0 0 OK)
write: -1
$(sostojba 90 50 0 0 "baza nad 90 bara kluch")"

# ---------- bonusi 2-5 (Z1_S) ----------
echo "== Z1_S bonusi"
s="$tmp/sim_Z1_S"
r() { "$s" "$@" | grep -v '^write:' | tail -5; }

# BONUS3: red
check "B3 naredbata ne se izvrshuva pri write" "$("$s" "rame 20" | head -1)" "write: 7"
check "B3 odbiena naredba pri write vrakja count (se gleda vo status)" "$("$s" "noga 10" | head -1)" "write: 7"
check "B3 edna naredba po chitanje" "$(r "rame 20" "lakot 30" "?")" "$(sostojba 0 20 0 0 OK)"
check "B3 po redosled" "$(r "rame 20" "lakot 30" "?" "?")" "$(sostojba 0 20 30 0 OK)"
check "B3 chitanje so prazen red" "$(r "rame 20" "?" "?" "?")" "$(sostojba 0 20 0 0 OK)"
poln=(); for i in $(seq 1 16); do poln+=("rame 1"); done
check "B3 16 naredbi sobira" "$("$s" "${poln[@]}" | sort | uniq -c | tr -s ' ')" " 16 write: 6"
check "B3 17-tata vrakja -1" "$("$s" "${poln[@]}" "rame 2" | tail -1)" "write: -1"
check "B3 poln red: status" "$("$s" "${poln[@]}" "rame 2" "DNEVNIK" "?" | tail -1)" "ODBIENA rame 2: redot e poln"
check "B3 po edno chitanje ima mesto" "$("$s" "${poln[@]}" "?" "rame 2" | tail -1)" "write: 6"
check "B3 kluch vo redot" \
    "$(r "baza 90" "baza 90" "baza 90" "KLUCH operator2027" "baza 100" "?" "?" "?" "?" "?")" \
    "$(sostojba 100 0 0 0 OK)"

# BONUS2: STOP i DOMA
check "B2 STOP: naredbite se odbivaat" "$("$s" "STOP" "rame 20" | tail -1)" "write: -1"
check "B2 STOP: status" "$(r "STOP" "rame 20" "?")" "$(sostojba 0 0 0 0 "rakata e stopirana")"
check "B2 STOP go prazni redot" "$(r "rame 20" "lakot 30" "STOP" "KLUCH operator2027" "?" "?")" \
    "$(sostojba 0 0 0 0 OK)"
check "B2 pogreshen kluch ne go prekinuva STOP" "$("$s" "STOP" "KLUCH x" "rame 20" | tail -1)" "write: -1"
check "B2 kluchot go prekinuva STOP" "$(r "STOP" "KLUCH operator2027" "rame 20" "?")" "$(sostojba 0 20 0 0 OK)"
check "B2 kluchot po STOP ne ja otkluchuva zonata" \
    "$(r "baza 90" "?" "baza 90" "?" "baza 90" "?" "STOP" "KLUCH operator2027" "baza 100" "?")" \
    "$(sostojba 90 0 0 0 "baza nad 90 bara kluch")"
check "B2 DOMA: najmnogu 30 kon 0" \
    "$(r "rame 30" "?" "rame 50" "?" "lakot 20" "?" "DOMA" "?")" "$(sostojba 0 20 0 0 OK)"
check "B2 DOMA od zonata ne bara kluch" \
    "$(r "baza 90" "?" "baza 90" "?" "baza 90" "?" "KLUCH operator2027" "?" "baza 120" "?" "KLUCH operator2027" "?" "baza 150" "?" "DOMA" "?")" \
    "$(sostojba 120 0 0 0 OK)"

# BONUS4: dnevnik
check "B4 dnevnik" "$("$s" "rame 20" "?" "noga 10" "?" "STOP" "rame 5" "DNEVNIK" "?" | grep -v -e '^write:' -e '^baza' -e '^rame [0-9]' -e '^lakot' -e '^fakjach' -e '^status')" \
"OK rame 20
ODBIENA noga 10: nepoznat aktuator noga
STOP
ODBIENA rame 5: rakata e stopirana"
check "B4 po dnevnikot pak sostojba" "$(r "rame 20" "?" "DNEVNIK" "?" "?")" "$(sostojba 0 20 0 0 OK)"
check "B4 chitanjeto na dnevnikot ne izvrshuva naredba" "$(r "rame 20" "DNEVNIK" "?" "?")" "$(sostojba 0 20 0 0 OK)"
mnogu=(); for i in $(seq 1 12); do mnogu+=("fakjach $i" "?"); done
check "B4 samo poslednite 10 nastani" "$("$s" "${mnogu[@]}" "DNEVNIK" "?" | grep -c '^OK fakjach')" "10"
check "B4 najstariot od 12 e tretiot" "$("$s" "${mnogu[@]}" "DNEVNIK" "?" | grep '^OK fakjach' | head -1)" "OK fakjach 3"

# BONUS5: chuvar
check "B5 pauza do 5 sekundi e vo red" "$(r "rame 30" "?" "+5" "lakot 10" "?")" "$(sostojba 0 30 10 0 OK)"
check "B5 po 6 sekundi naredbata se odbiva" "$("$s" "rame 30" "?" "+6" "lakot 10" | tail -1)" "write: -1"
check "B5 i rakata odi kon 0" "$(r "rame 30" "?" "rame 50" "?" "+6" "lakot 10" "?")" \
    "$(sostojba 0 20 0 0 "chuvar: nema naredba 5 sekundi, rakata se vrakja kon 0")"
check "B5 slednata naredba pak raboti" "$(r "rame 30" "?" "+6" "lakot 10" "lakot 10" "?")" "$(sostojba 0 0 10 0 OK)"
check "B5 raka vo 0: chuvarot ne se vkluchuva" "$(r "+60" "rame 30" "?" "+60" "DOMA" "?" "+60" "lakot 10" "?")" \
    "$(sostojba 0 0 10 0 OK)"
check "B5 prvata naredba nikogash ne se odbiva" "$(r "+600" "rame 30" "?")" "$(sostojba 0 30 0 0 OK)"

# ---------- BONUS1: agent ----------
echo "== agent"
for z in Z1 Z1_S; do
    check "agent so $z: plan.txt" "$("$tmp/agent_$z" "$portal/plan.txt")" "$(cat "$portal/izlez_agent.txt")"
done
sed 's/$/\r/' "$portal/plan.txt" > "$tmp/crlf.txt"
check "agent: plan so CRLF" "$("$tmp/agent_Z1" "$tmp/crlf.txt")" "$(cat "$portal/izlez_agent.txt")"
"$tmp/agent_Z1" >/dev/null 2>&1; check "agent bez argumenti: exit 1" "$?" "1"
"$tmp/agent_Z1" "$tmp/nema.txt" >/dev/null 2>&1; check "agent nepostoechki plan: exit 1" "$?" "1"

# ---------- vistinsko preveduvanje ----------
echo "== preveduvanje"
gcc -Wall -Wextra "$portal/robot_test.c" -o "$tmp/robot_test" 2>"$tmp/e1"
check "portal/robot_test.c bez predupreduvanja" "$(cat "$tmp/e1")" ""
gcc -Wall "$root/agent.c" -o "$tmp/agent" 2>"$tmp/e2"
check "agent.c (vistinski) bez predupreduvanja" "$(cat "$tmp/e2")" ""
"$tmp/robot_test" >/dev/null 2>&1; check "robot_test bez /dev/robot: exit 1" "$?" "1"

kdir="/lib/modules/$(uname -r)/build"
[ -d "$kdir" ] || kdir="/lib/modules/$(ls /lib/modules 2>/dev/null | head -1)/build"
if [ -d "$kdir" ]; then
    mkdir "$tmp/k"
    cp "$root/Z1.c" "$root/Z1_S.c" "$tmp/k/"
    cp "$portal/robot.c" "$tmp/k/robot.c"
    printf 'obj-m += Z1.o Z1_S.o robot.o\n' > "$tmp/k/Makefile"
    make -C "$kdir" M="$tmp/k" modules >"$tmp/k/log" 2>&1
    for m in Z1 Z1_S robot; do
        check "$m.ko se preveduva so kernel zaglavijata" "$([ -f "$tmp/k/$m.ko" ] && echo da || echo ne)" "da"
    done
    check "bez predupreduvanja za nashiot kod" \
        "$(grep -E '(Z1|Z1_S|robot)\.c:[0-9]+:[0-9]+: (warning|error)' "$tmp/k/log")" ""
else
    echo "SKIP: nema kernel zaglavija, modulite ne se preveduvaat"
fi

echo
echo "PASS: $pass  FAIL: $fail"
[ "$fail" -eq 0 ]
