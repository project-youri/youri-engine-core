#!/usr/bin/env bash
# Prints changed=true|false and sha=<upstream HEAD> (for $GITHUB_OUTPUT).
set -euo pipefail
url=$(cat UPSTREAM_URL); known=$(cat UPSTREAM_SHA)
head=$(git ls-remote "$url" HEAD | cut -f1)
[ -n "$head" ] || { echo "cannot read upstream" >&2; exit 1; }
echo "sha=$head"
if [ "$head" = "$known" ]; then echo "changed=false"; else echo "changed=true"; fi
