#!/bin/sh
set -eu
./scratch-plan fixtures/steady.plan | diff - fixtures/steady.expected
./scratch-plan - --stats < fixtures/steady.plan | diff - fixtures/steady.expected
./scratch-plan fixtures/edge.plan | diff - fixtures/edge.expected
./scratch-plan - --stats < fixtures/edge.plan | diff - fixtures/edge.expected

# Semantic failures stay receipts; malformed input exits 2 with prior receipts kept.
printf 'batches 1\nplan 7 4 5\nnew 1 2 1\nnew 1 2 1\nview 2 1 1 2\nuse 9\nend 3\n' \
  | ./scratch-plan - > /tmp/scratch-smoke.out
cat > /tmp/scratch-smoke.expect <<'EOF'
plan 7
place 1 0 2
invalid 1
invalid 2
invalid 9
invalid 3
EOF
diff - /tmp/scratch-smoke.expect < /tmp/scratch-smoke.out

printf 'batches 1\nplan 7 4 1\nnew 1 2 1\nbroken token\n' \
  | if ./scratch-plan - > /tmp/scratch-malformed.out 2>/dev/null; then
    echo "malformed input unexpectedly accepted" >&2
    exit 1
  fi
printf 'plan 7\nplace 1 0 2\n' > /tmp/scratch-malformed.expect
diff - /tmp/scratch-malformed.expect < /tmp/scratch-malformed.out
