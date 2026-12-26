#!/bin/sh
# Keep the original release command available.
exec "$(dirname "$0")/publish.sh" "$@"
